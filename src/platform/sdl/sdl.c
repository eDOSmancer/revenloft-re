/* @host */
/* sdl.c - the SDL3 front end of the machine (lane 5.F): the window that shows what the VGA scans out, the keyboard
   and the mouse as the PC's, the PIT's timer in real time; the sound is audio.c's.  Everything SDL of the program is
   in this directory.  Runs on the process's main thread (SDL's event and video thread); the game runs on its own thread
   (src/app/sdl/main.c) and gets interrupts from here (machine.c).
   - video: about 70 times a second the picture (machine.h pfm_scanout - the machine build: the VGA model's scan-out,
     its CRTC start address, line compare, planes and DAC; the direct build: its display, src/platform/native/display.c,
     lane 5.T) as an ARGB texture, drawn into the view rectangle (map.c pfm_view_for_window: integer scaling;
     --aspect 4:3 the 4:3 picture of the monitor); nearest-neighbour scaling, the rest of the window black;
   - keyboard: each key event as the bytes of scan code set 1 (map.c pfm_scancode_bytes, with E0 / E1 prefixes, make
     and break; SDL's key repeat as the keyboard's typematic repeat of the make code), each byte one IRQ 1;
   - mouse: the pointer's place in the picture as the driver's position in the range the program set (map.c), its
     movement as mickeys
     (8 per 8 units horizontally, 16 per 8 vertically: the driver's default ratios), the left and right buttons; the
     system's pointer is hidden over the picture (the game draws its own);
   - time (real time only): one IRQ 0 every 65536 / 1193182 s, the BIOS rate the game's timer handler sees;
   - closing the window: Alt+Q as the keyboard sends it (the game asks "Quit (Y/N)?"); closing again ends the process;
   - Alt+Enter (lane 6.B): the window to full screen and back; the Enter of it does not reach the game.
   - game pad (lane 6.H, FIX_B1131 only): the first connected pad of the XInput layout (SDL's gamepad API: any pad SDL
     maps), hot-plugged - another one takes over when it is unplugged; its axes and buttons posted to the backend
     (machine.h pfm_pad_post) at every pass of the loop; the game reads them once per world step.  In lock step only
     a virtual pad counts (the tests attach one: pfsdl_pad_command), so that a pad on the test machine cannot steer a
     test;
   Lock step (the tests): no timer here; the script (script.c) pushes its input as SDL events and waits until this
   loop has handed them to the machine (a user event closes each batch). */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "machine.h"
#include "fixes.h"

static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex;
static int aspect43, quit_requests, buttons, alt_enter;
static float mick_fx, mick_fy;
static struct pfm_view view;
static volatile int game_done;
static SDL_Mutex *sync_lock; static SDL_Condition *sync_cond; static Uint32 sync_event; static volatile int synced;

#if FIX_B1131
/* ------------------------------------------------------------------ the game pad (lane 6.H, FIX_B1131) */
void pfsdl_push_and_wait(SDL_Event *ev, int n);
static SDL_Gamepad *pad;                    /* the pad the game reads (the first connected one), or 0 */
static SDL_JoystickID pad_id;
static int pad_ok;                          /* the gamepad subsystem started */
static Uint32 pad_event;                    /* the script's pad commands (lock step) */
static Uint32 wshot_event;                  /* lane 6.S: the script's window shots (lock step) */
static SDL_Joystick *vpad;                  /* the script's virtual pad */
static SDL_JoystickID vpad_id;
static void pad_post(void)
{
    int axis[6] = { 0, 0, 0, 0, 0, 0 }, k; unsigned bits = 0;
    if (!pad) { pfm_pad_post(0, axis, 0); return; }
    for (k = 0; k < 6; k++) axis[k] = SDL_GetGamepadAxis(pad, (SDL_GamepadAxis)k);   /* SDL's order is include/pf_pad.h's */
    for (k = 0; k < SDL_GAMEPAD_BUTTON_COUNT && k < 30; k++)
        if (SDL_GetGamepadButton(pad, (SDL_GamepadButton)k)) bits |= 1u << (k < 16 ? k : k + 2);   /* 16, 17: the triggers */
    pfm_pad_post(1, axis, bits);
}
/* a pad plugged into the machine is not read in a lockstep run, nor with RAVENLOFT_PAD=0 in the environment (the tests'
   real-time runs: a pad lying on the desk skipped the intro of one - the gate of 2026-12-23) */
static int pad_acceptable(SDL_JoystickID id)
{
    const char *e = getenv("RAVENLOFT_PAD");
    return (pfm_mode() != PFM_LOCKSTEP && !(e && !strcmp(e, "0"))) || SDL_IsJoystickVirtual(id);
}
static void pad_open_first(void)
{
    int n = 0, k; SDL_JoystickID *ids;
    if (pad || !pad_ok) return;
    ids = SDL_GetGamepads(&n);
    for (k = 0; ids && k < n && !pad; k++)
        if (pad_acceptable(ids[k]) && (pad = SDL_OpenGamepad(ids[k])) != 0) {
            pad_id = ids[k];
            if (pfm_mode() != PFM_LOCKSTEP) fprintf(stderr, "ravenloft: game pad: %s\n", SDL_GetGamepadName(pad) ? SDL_GetGamepadName(pad) : "(no name)");
        }
    SDL_free(ids);
}
static void pad_init(void)
{
    pad_event = SDL_RegisterEvents(1);
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) { fprintf(stderr, "ravenloft: no game pad support: %s\n", SDL_GetError()); return; }
    pad_ok = 1;
    pad_open_first();
    pad_post();
}
static void pad_removed(SDL_JoystickID id)
{
    if (!pad || id != pad_id) return;
    SDL_CloseGamepad(pad); pad = 0;
    pad_open_first();                       /* another pad takes over */
    pad_post();
}
/* a script command on the SDL thread: 0 attach the virtual pad, 1 axis a to b, 2 button a down (b 1) / up, 3 detach */
static void pad_command(int what, int a, int b)
{
    if (!pad_ok) return;
    if (what == 0 && !vpad) {
        SDL_VirtualJoystickDesc d; SDL_INIT_INTERFACE(&d);
        d.type = SDL_JOYSTICK_TYPE_GAMEPAD; d.naxes = SDL_GAMEPAD_AXIS_COUNT; d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT; d.name = "ravenloft test pad";
        if ((vpad_id = SDL_AttachVirtualJoystick(&d)) != 0) vpad = SDL_OpenJoystick(vpad_id);
    } else if (what == 1 && vpad) SDL_SetJoystickVirtualAxis(vpad, a, (Sint16)b);
    else if (what == 2 && vpad) SDL_SetJoystickVirtualButton(vpad, a, b != 0);
    else if (what == 3 && vpad) { SDL_CloseJoystick(vpad); vpad = 0; SDL_DetachVirtualJoystick(vpad_id); pad_removed(vpad_id); }
    SDL_UpdateJoysticks();
    pad_open_first();
    pad_post();
}
/* the script (lock step, the game's thread): a pad command, done by the SDL thread before this returns */
void pfsdl_pad_command(int what, int a, int b)
{
    SDL_Event e; memset(&e, 0, sizeof e);
    e.type = pad_event; e.user.code = what; e.user.data1 = (void *)(long)a; e.user.data2 = (void *)(long)b;
    pfsdl_push_and_wait(&e, 1);
}
#endif

int pfsdl_init(const char *title, int scale, int aspect, int fullscreen)
{
    int w, h;
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");     /* SIGINT / SIGTERM end the process as for any program */
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) { fprintf(stderr, "SDL_Init: %s\n", SDL_GetError()); return 0; }
    aspect43 = aspect;
    if (scale < 1) scale = 2;                    /* the window: scale times the view's unit (640 x 400, 4:3: 640 x 480) */
    w = 640 * scale; h = (aspect ? 480 : 400) * scale;
    if (!SDL_CreateWindowAndRenderer(title, w, h, SDL_WINDOW_RESIZABLE | (fullscreen ? SDL_WINDOW_FULLSCREEN : 0), &win, &ren)) {
        fprintf(stderr, "SDL_CreateWindowAndRenderer: %s\n", SDL_GetError()); return 0;
    }
    tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 320, 400);
    if (!tex) { fprintf(stderr, "SDL_CreateTexture: %s\n", SDL_GetError()); return 0; }
    SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);
    SDL_HideCursor();
    sync_lock = SDL_CreateMutex(); sync_cond = SDL_CreateCondition();
    sync_event = SDL_RegisterEvents(1);
#if FIX_B1131
    pad_init();
    wshot_event = SDL_RegisterEvents(1);    /* lane 6.S */
#endif
    return 1;
}

static void update_view(void)
{
    int ww = 0, wh = 0;
    SDL_GetRenderOutputSize(ren, &ww, &wh);
    pfm_view_for_window(ww, wh, aspect43, &view);
}
void pfsdl_view_cached(struct pfm_view *v) { *v = view; }        /* the game's thread: as the loop last saw it */

/* RAVENLOFT_SHOT=FILE.bmp [RAVENLOFT_SHOT_AT=seconds]: the picture as the VGA scans it out, once (a check without a
   window on the desktop) */
static char shot_file[256]; static volatile int shot_req;
void pfsdl_request_shot(const char *file) { snprintf(shot_file, sizeof shot_file, "%s", file); shot_req = 1; }
static void shot(const unsigned *argb, int rows)
{
    static int done; const char *f = getenv("RAVENLOFT_SHOT"), *at = getenv("RAVENLOFT_SHOT_AT");
    SDL_Surface *s;
    if (shot_req && rows > 0) { shot_req = 0; f = shot_file; }
    else if (done || !f || rows <= 0 || SDL_GetTicks() < (Uint64)(at ? atof(at) * 1000 : 0)) return;
    else done = 1;
    if ((s = SDL_CreateSurfaceFrom(320, rows, SDL_PIXELFORMAT_ARGB8888, (void *)argb, 320 * 4)) != 0) { SDL_SaveBMP(s, f); SDL_DestroySurface(s); }
}

#if FIX_B1131
/* ------------------------------------------------------------------ the overlay (lane 6.J, include/pf_overlay.h) */
#include "pf_overlay.h"
static const Uint8 ovl_rgb[PF_OVL_COLOURS][3] = { { 255, 208, 64 }, { 255, 255, 255 }, { 128, 128, 128 } };
/* the digits 0 .. 9 in 3 x 5 cells (bit 2 the left column, rows top down) */
static const Uint8 ovl_digit[10][5] = { { 7, 5, 5, 5, 7 }, { 2, 6, 2, 2, 7 }, { 7, 1, 7, 4, 7 }, { 7, 1, 3, 1, 7 }, { 5, 5, 7, 1, 1 },
    { 7, 4, 7, 1, 7 }, { 7, 4, 7, 5, 7 }, { 7, 1, 1, 1, 1 }, { 7, 5, 7, 5, 7 }, { 7, 5, 7, 1, 7 } };
/* lane 6.K: picture slot k as a texture in the picture's palette (pal: 768 bytes, 8 bits a component, as the scan-out
   gives them - pfm_frame_argb's; the key transparent), converted again when the picture, its shade or the palette changed */
static SDL_Texture *ovl_tex[PF_OVERLAY_IMAGES]; static unsigned ovl_ver[PF_OVERLAY_IMAGES], ovl_pal[PF_OVERLAY_IMAGES]; static int ovl_dim[PF_OVERLAY_IMAGES], ovl_w[PF_OVERLAY_IMAGES], ovl_h[PF_OVERLAY_IMAGES];
static SDL_Texture *ovl_image(int k, const unsigned char *pal, int dim)
{
    static unsigned char pix[PF_OVL_IMAGE_MAX * PF_OVL_IMAGE_MAX]; static Uint32 argb[PF_OVL_IMAGE_MAX * PF_OVL_IMAGE_MAX];
    int w, h, key, i; unsigned v = pfm_overlay_image_get(k, &w, &h, &key, 0), ph = 0;
    for (i = 0; i < 768; i++) ph = ph * 31 + pal[i];
    if (!w || !h) return 0;
    if (ovl_tex[k] && ovl_ver[k] == v && ovl_pal[k] == ph && ovl_dim[k] == dim) return ovl_tex[k];
    pfm_overlay_image_get(k, &w, &h, &key, pix);
    if (!ovl_tex[k]) {
        ovl_tex[k] = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, PF_OVL_IMAGE_MAX, PF_OVL_IMAGE_MAX);
        if (!ovl_tex[k]) return 0;
        SDL_SetTextureScaleMode(ovl_tex[k], SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(ovl_tex[k], SDL_BLENDMODE_BLEND);
    }
    for (i = 0; i < w * h; i++) {
        unsigned r = pal[3 * pix[i]], g = pal[3 * pix[i] + 1], b = pal[3 * pix[i] + 2];
        if (dim) { r /= 2; g /= 2; b /= 2; }
        argb[i] = (key >= 0 && pix[i] == key ? 0u : 0xff000000u) | r << 16 | g << 8 | b;
    }
    { SDL_Rect u = { 0, 0, w, h }; SDL_UpdateTexture(ovl_tex[k], &u, argb, w * 4); }
    ovl_ver[k] = v; ovl_pal[k] = ph; ovl_dim[k] = dim; ovl_w[k] = w; ovl_h[k] = h;
    return ovl_tex[k];
}
/* the program's overlay over the picture, at the window's resolution (after the picture, before the present); pal the
   picture's palette (lane 6.K: the pictures' colours) */
static void draw_overlay(const unsigned char *pal)
{
    struct pf_overlay_item it[PF_OVERLAY_MAX]; int n = pfm_overlay_get(it, PF_OVERLAY_MAX), k, x0, y0, x1, y1, t, r, c;
    SDL_FRect f;
    t = view.vw / PF_OVERLAY_COLS; if (t < 2) t = 2;
    for (k = 0; k < n; k++) {
        const Uint8 *rgb; struct pf_overlay_item whole = it[k];
        if (!pf_overlay_clip(&it[k])) continue;
        rgb = ovl_rgb[it[k].colour];
        pf_overlay_to_window(it[k].col, it[k].row, view.vx, view.vy, view.vw, view.vh, &x0, &y0);
        pf_overlay_to_window(it[k].col + it[k].w, it[k].row + it[k].h, view.vx, view.vy, view.vw, view.vh, &x1, &y1);
        if (it[k].kind == PF_OVL_IMAGE) {     /* lane 6.K: a picture scaled into the rectangle */
            SDL_Texture *tx = ovl_image(it[k].glyph, pal, it[k].colour == PF_OVL_DIM);
            if (tx) { SDL_FRect src = { 0, 0, (float)ovl_w[it[k].glyph], (float)ovl_h[it[k].glyph] }; f.x = (float)x0; f.y = (float)y0; f.w = (float)(x1 - x0); f.h = (float)(y1 - y0); SDL_RenderTexture(ren, tx, &src, &f); }
        } else if (it[k].kind == PF_OVL_TEXT) {   /* lane 6.K: the platform's letters, as high as the rectangle */
            int px, xs, ys, lw, lh, len, i, cr, cc, bits;
            it[k].text[PF_OVL_TEXT_MAX - 1] = 0;
            len = pf_overlay_text_fit(x1 - x0, y1 - y0, (int)strlen(it[k].text), &px, &xs, &ys, &lw, &lh);   /* lane 6.S: centred in height */
            SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);   /* a dark shadow one pixel down right, then the letters */
            for (c = 0; c < 2; c++) {
                if (c) SDL_SetRenderDrawColor(ren, rgb[0], rgb[1], rgb[2], 255);
                for (i = 0; i < len; i++)
                    for (cr = 0; cr < 7; cr++) {
                        bits = pf_overlay_font((unsigned char)it[k].text[i], cr);
                        for (cc = 0; cc < 5; cc++) if (bits & (16 >> cc)) {
                            f.x = (float)(x0 + xs + i * 6 * px + cc * px + (c ? 0 : (px + 1) / 2)); f.y = (float)(y0 + ys + cr * px + (c ? 0 : (px + 1) / 2));
                            f.w = (float)px; f.h = (float)px; SDL_RenderFillRect(ren, &f);
                        }
                    }
            }
            if (it[k].glyph == PF_OVL_TEXT_FRAMED && len) {   /* lane 6.S: the highlight frame just outside the letters drawn */
                SDL_SetRenderDrawColor(ren, ovl_rgb[PF_OVL_HIGHLIGHT][0], ovl_rgb[PF_OVL_HIGHLIGHT][1], ovl_rgb[PF_OVL_HIGHLIGHT][2], 255);
                for (r = 1; r <= t; r++) { f.x = (float)(x0 + xs - r); f.y = (float)(y0 + ys - r); f.w = (float)(lw + 2 * r); f.h = (float)(lh + 2 * r); SDL_RenderRect(ren, &f); }
            }
        } else if (it[k].kind == PF_OVL_FILL) {
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            /* 2026-12-23 (the owner: the overlay was hard to read): a dim fill is the dark backdrop of what lies on it -
               black at two thirds; the white and highlight fills (the page dots) half transparent as before */
            if (it[k].colour == PF_OVL_DIM) SDL_SetRenderDrawColor(ren, 0, 0, 0, 170);
            else SDL_SetRenderDrawColor(ren, rgb[0], rgb[1], rgb[2], 96);
            f.x = (float)x0; f.y = (float)y0; f.w = (float)(x1 - x0); f.h = (float)(y1 - y0); SDL_RenderFillRect(ren, &f);
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
        } else if (it[k].kind == PF_OVL_FRAME || it[k].kind == PF_OVL_MARK) {   /* lane 6.L: the mark is a frame in the view */
            /* lane 6.S: the frame of the whole rectangle, cut where the item is cut (the render clip: the picture, the band,
               the view) - a frame cut at the picture's edge loses its band there instead of drawing it inside, over what
               it frames */
            SDL_Rect cut; int wx0, wy0, wx1, wy1;
            pf_overlay_to_window(whole.col, whole.row, view.vx, view.vy, view.vw, view.vh, &wx0, &wy0);
            pf_overlay_to_window(whole.col + whole.w, whole.row + whole.h, view.vx, view.vy, view.vw, view.vh, &wx1, &wy1);
            cut.x = x0; cut.y = y0; cut.w = x1 - x0; cut.h = y1 - y0;
            SDL_SetRenderClipRect(ren, &cut);
            SDL_SetRenderDrawColor(ren, rgb[0], rgb[1], rgb[2], 255);
            for (r = 0; r < t; r++) { f.x = (float)(wx0 + r); f.y = (float)(wy0 + r); f.w = (float)(wx1 - wx0 - 2 * r); f.h = (float)(wy1 - wy0 - 2 * r); if (f.w > 0 && f.h > 0) SDL_RenderRect(ren, &f); }
            SDL_SetRenderClipRect(ren, 0);
        } else if (it[k].glyph == PF_OVL_STAR) {   /* lane 6.N: a favourite's star, 5 x 5 cells */
            static const Uint8 star[5] = { 4, 31, 14, 14, 17 };
            int cw = (x1 - x0) / 5, ch = (y1 - y0) / 5;
            if (cw < 1) cw = 1;
            if (ch < 1) ch = 1;
            SDL_SetRenderDrawColor(ren, rgb[0], rgb[1], rgb[2], 255);
            for (r = 0; r < 5; r++) for (c = 0; c < 5; c++) if (star[r] & (16 >> c)) {
                f.x = (float)(x0 + c * cw); f.y = (float)(y0 + r * ch); f.w = (float)cw; f.h = (float)ch; SDL_RenderFillRect(ren, &f);
            }
        } else if (it[k].glyph >= PF_OVL_DIGIT_0) {
            int d = it[k].glyph - PF_OVL_DIGIT_0, cw = (x1 - x0) / 3, ch = (y1 - y0) / 5;
            SDL_SetRenderDrawColor(ren, rgb[0], rgb[1], rgb[2], 255);
            for (r = 0; r < 5; r++) for (c = 0; c < 3; c++) if (ovl_digit[d][r] & (4 >> c)) {
                f.x = (float)(x0 + c * cw); f.y = (float)(y0 + r * ch); f.w = (float)cw; f.h = (float)ch; SDL_RenderFillRect(ren, &f);
            }
        } else {                                /* an arrow: a filled triangle pointing that way */
            SDL_Vertex v[3]; float cx = (x0 + x1) / 2.0f, cy = (y0 + y1) / 2.0f, hw = (x1 - x0) / 2.0f, hh = (y1 - y0) / 2.0f, s = hw < hh ? hw : hh;
            int i;
            memset(v, 0, sizeof v);
            switch (it[k].glyph) {
            case PF_OVL_ARROW_LEFT:  v[0].position.x = cx - s; v[0].position.y = cy; v[1].position.x = cx + s; v[1].position.y = cy - s; v[2].position.x = cx + s; v[2].position.y = cy + s; break;
            case PF_OVL_ARROW_RIGHT: v[0].position.x = cx + s; v[0].position.y = cy; v[1].position.x = cx - s; v[1].position.y = cy - s; v[2].position.x = cx - s; v[2].position.y = cy + s; break;
            case PF_OVL_ARROW_UP:    v[0].position.x = cx; v[0].position.y = cy - s; v[1].position.x = cx - s; v[1].position.y = cy + s; v[2].position.x = cx + s; v[2].position.y = cy + s; break;
            default:                 v[0].position.x = cx; v[0].position.y = cy + s; v[1].position.x = cx - s; v[1].position.y = cy - s; v[2].position.x = cx + s; v[2].position.y = cy - s; break;
            }
            for (i = 0; i < 3; i++) { v[i].color.r = rgb[0] / 255.0f; v[i].color.g = rgb[1] / 255.0f; v[i].color.b = rgb[2] / 255.0f; v[i].color.a = 1.0f; }
            SDL_RenderGeometry(ren, 0, v, 3, 0, 0);
        }
    }
}
#endif

/* the picture and the overlay into the render target, in the rectangle `view` (lane 6.S: the window and the window shot alike);
   returns the picture's rows (0: none), argb[] its pixels */
static unsigned frame_argb[320 * 400];
static int render_frame(void)
{
    static unsigned char pix[320 * 400], rgb[768];
    int rows = pfm_scanout(pix, 400, rgb); SDL_FRect dst;
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    if (rows > 0) {
        pfm_frame_argb(pix, rows, rgb, frame_argb);
        SDL_UpdateTexture(tex, 0, frame_argb, 320 * 4);
        dst.x = (float)view.vx; dst.y = (float)view.vy; dst.w = (float)view.vw; dst.h = (float)view.vh * (float)rows / 400.0f;
        { SDL_FRect src = { 0, 0, 320, (float)rows }; SDL_RenderTexture(ren, tex, &src, &dst); }
    }
#if FIX_B1131
    draw_overlay(rgb);                      /* lane 6.J */
#endif
    return rows;
}

static void present(void)
{
    int rows;
    update_view();
    rows = render_frame();
    if (rows > 0) shot(frame_argb, rows);   /* the picture alone, as the VGA scans it out (before the overlay) */
    SDL_RenderPresent(ren);
}

#if FIX_B1131
/* lane 6.S: a window shot - the picture with the overlay as a window of w x h (aspect: --aspect 4:3) shows it, drawn by the
   same code into a texture of that size and read back (SDL_RenderReadPixels) to file (BMP); pic, when not 0, the picture
   alone (320 x its rows) to that file.  On the SDL thread (the script's event: the game's thread waits meanwhile). */
static void window_shot(const char *file, const char *pic, int w, int h, int aspect)
{
    struct pfm_view keep = view; SDL_Texture *target; SDL_Surface *s; int rows;
    if (w < 1 || h < 1 || w > 8192 || h > 8192) return;
    target = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, w, h);
    if (!target) { fprintf(stderr, "window shot: %s\n", SDL_GetError()); return; }
    if (SDL_SetRenderTarget(ren, target)) {
        pfm_view_for_window(w, h, aspect, &view);
        rows = render_frame();
        if ((s = SDL_RenderReadPixels(ren, 0)) != 0) { SDL_SaveBMP(s, file); SDL_DestroySurface(s); }
        else fprintf(stderr, "window shot: %s\n", SDL_GetError());
        SDL_SetRenderTarget(ren, 0);
        if (pic && rows > 0 && (s = SDL_CreateSurfaceFrom(320, rows, SDL_PIXELFORMAT_ARGB8888, frame_argb, 320 * 4)) != 0) { SDL_SaveBMP(s, pic); SDL_DestroySurface(s); }
    }
    SDL_DestroyTexture(target);
    view = keep;
}
struct wshot_req { const char *file, *pic; int w, h, aspect; };
/* the script (lock step, the game's thread): a window shot, done by the SDL thread before this returns */
void pfsdl_window_shot(const char *file, const char *pic, int w, int h, int aspect)
{
    struct wshot_req r; SDL_Event e;
    r.file = file; r.pic = pic; r.w = w; r.h = h; r.aspect = aspect;
    memset(&e, 0, sizeof e); e.type = wshot_event; e.user.data1 = &r;
    pfsdl_push_and_wait(&e, 1);
}
#endif

static void key(int sc, int down)
{
    unsigned char b[6]; int n = pfm_scancode_bytes(sc, down, b), k;
    for (k = 0; k < n; k++) pfm_post_key(b[k]);
}

static void mouse_to_machine(float wx, float wy, float xrel, float yrel, int moved)
{
    int u, w, mx, my;
    pfm_window_to_unit(&view, wx, wy, &u, &w);
    mick_fx += xrel * 640.0f / (float)view.vw; mick_fy += yrel * 400.0f / (float)view.vh;   /* 8 / 8, 16 / 8 per unit of 640 x 200 */
    mx = (int)mick_fx; my = (int)mick_fy; mick_fx -= (float)mx; mick_fy -= (float)my;
    pfm_post_mouse(u, w, buttons | (moved ? PFM_MOUSE_MOVED : 0), mx, my);
}

static void event(const SDL_Event *e)
{
    switch (e->type) {
    case SDL_EVENT_QUIT:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        if (++quit_requests > 1) { fprintf(stderr, "closed\n"); exit(0); }
        key(SDL_SCANCODE_LALT, 1); key(SDL_SCANCODE_Q, 1); key(SDL_SCANCODE_Q, 0); key(SDL_SCANCODE_LALT, 0);
        break;
    case SDL_EVENT_KEY_DOWN:
        quit_requests = 0;
        if (e->key.scancode == SDL_SCANCODE_RETURN && (e->key.mod & SDL_KMOD_ALT) && win) {   /* lane 6.B: Alt+Enter, window <-> full screen */
            if (!e->key.repeat) SDL_SetWindowFullscreen(win, !(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN));
            alt_enter = 1; break;               /* the game sees no Enter (the DOS program had no use for Alt+Enter) */
        }
        key(e->key.scancode, 1); break;
    case SDL_EVENT_KEY_UP:
        if (e->key.scancode == SDL_SCANCODE_RETURN && alt_enter) { alt_enter = 0; break; }
        key(e->key.scancode, 0); break;
    case SDL_EVENT_MOUSE_MOTION: mouse_to_machine(e->motion.x, e->motion.y, e->motion.xrel, e->motion.yrel, 1); break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP: {
        int bit = e->button.button == SDL_BUTTON_LEFT ? 1 : e->button.button == SDL_BUTTON_RIGHT ? 2 : 0;
        if (!bit) break;
        if (e->type == SDL_EVENT_MOUSE_BUTTON_DOWN) buttons |= bit; else buttons &= ~bit;
        mouse_to_machine(e->button.x, e->button.y, 0, 0, 0);
        break;
    }
#if FIX_B1131
    case SDL_EVENT_GAMEPAD_ADDED: pad_open_first(); break;
    case SDL_EVENT_GAMEPAD_REMOVED: pad_removed(e->gdevice.which); break;
#endif
    default:
#if FIX_B1131
        if (e->type == pad_event) { pad_command((int)e->user.code, (int)(long)e->user.data1, (int)(long)e->user.data2); break; }
        if (e->type == wshot_event) { const struct wshot_req *r = (const struct wshot_req *)e->user.data1; window_shot(r->file, r->pic, r->w, r->h, r->aspect); break; }   /* lane 6.S */
#endif
        if (e->type == sync_event) {        /* the script's batch is with the machine */
            SDL_LockMutex(sync_lock); synced = (int)e->user.code; SDL_SignalCondition(sync_cond); SDL_UnlockMutex(sync_lock);
        }
        break;
    }
}

/* the script (lock step, the game's thread): push a batch of events and wait until the loop has taken them */
void pfsdl_push_and_wait(SDL_Event *ev, int n)
{
    static int seq; SDL_Event s; int k;
    for (k = 0; k < n; k++) SDL_PushEvent(&ev[k]);
    memset(&s, 0, sizeof s); s.type = sync_event; s.user.code = ++seq;
    SDL_LockMutex(sync_lock);
    SDL_PushEvent(&s);
    while (synced != seq) SDL_WaitCondition(sync_cond, sync_lock);
    SDL_UnlockMutex(sync_lock);
}

void pfsdl_game_done(void) { game_done = 1; }
static Uint64 t_start;
double pfsdl_wall_seconds(void) { return t_start ? (double)(SDL_GetTicksNS() - t_start) / 1e9 : 0.0; }

/* the real-time tests (lane 5.G, tools/port/sdltest.py --rt): RAVENLOFT_QUIT_AFTER=S closes the window after S seconds
   (as the user does: Alt+Q; a second close RAVENLOFT_CLOSE_AGAIN seconds later ends the program), RAVENLOFT_TYPE=N
   types N keys (the letters A..Z in turn, each down then up) at RAVENLOFT_TYPE_RATE keys per second (default 30) from
   RAVENLOFT_TYPE_AT seconds on */
static void rt_inputs(Uint64 now)
{
    static int typed, closes; static double quit_at = -1, again = 1, type_at = 0, rate = 30; static int ntype = -1;
    double t = (double)(now - t_start) / 1e9; SDL_Event e;
    if (ntype < 0) {
        ntype = getenv("RAVENLOFT_TYPE") ? atoi(getenv("RAVENLOFT_TYPE")) : 0;
        if (getenv("RAVENLOFT_TYPE_RATE")) rate = atof(getenv("RAVENLOFT_TYPE_RATE"));
        if (getenv("RAVENLOFT_TYPE_AT")) type_at = atof(getenv("RAVENLOFT_TYPE_AT"));
        if (getenv("RAVENLOFT_QUIT_AFTER")) quit_at = atof(getenv("RAVENLOFT_QUIT_AFTER"));
        if (getenv("RAVENLOFT_CLOSE_AGAIN")) again = atof(getenv("RAVENLOFT_CLOSE_AGAIN"));
    }
    while (typed < ntype && t >= type_at + typed / rate) {
        int sc = SDL_SCANCODE_A + typed % 26;
        memset(&e, 0, sizeof e); e.type = SDL_EVENT_KEY_DOWN; e.key.scancode = (SDL_Scancode)sc; e.key.down = 1; SDL_PushEvent(&e);
        memset(&e, 0, sizeof e); e.type = SDL_EVENT_KEY_UP; e.key.scancode = (SDL_Scancode)sc; SDL_PushEvent(&e);
        typed++;
    }
    /* lane 5.Q: RAVENLOFT_INPUT="S down X Y; S up X Y; S kdown L; S kup L; ..." - at S seconds the left button down / up
       at window pixel X, Y (the pointer moved there first), or the key of the letter L down / up (the real-time check that a new
       game's first level has its monster: tools/port/sdltest.py rt) */
    {
        static const char *in; static int init;
        if (!init) { init = 1; in = getenv("RAVENLOFT_INPUT"); }
        while (in && *in) {
            double at; char what[8]; float x = 0, y = 0; char letter = 0; int used = 0;
            if (sscanf(in, " %lf %7s%n", &at, what, &used) != 2 || t < at) break;
            in += used;
            if ((!strcmp(what, "down") || !strcmp(what, "up")) && sscanf(in, " %f %f%n", &x, &y, &used) == 2) {
                in += used;
                memset(&e, 0, sizeof e); e.type = SDL_EVENT_MOUSE_MOTION; e.motion.x = x; e.motion.y = y; SDL_PushEvent(&e);
                memset(&e, 0, sizeof e); e.type = what[0] == 'd' ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
                e.button.button = SDL_BUTTON_LEFT; e.button.down = what[0] == 'd'; e.button.x = x; e.button.y = y; SDL_PushEvent(&e);
            } else if ((!strcmp(what, "kdown") || !strcmp(what, "kup")) && sscanf(in, " %c%n", &letter, &used) == 1 && letter >= 'a' && letter <= 'z') {
                in += used;
                memset(&e, 0, sizeof e); e.type = what[1] == 'd' ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
                e.key.scancode = (SDL_Scancode)(SDL_SCANCODE_A + (letter - 'a')); e.key.down = what[1] == 'd'; SDL_PushEvent(&e);
            } else { fprintf(stderr, "RAVENLOFT_INPUT: cannot read '%s'\n", in); in = 0; break; }
            while (*in == ';' || *in == ' ') in++;
        }
    }
    if (quit_at >= 0 && closes < 2 && t >= quit_at + closes * again) {
        memset(&e, 0, sizeof e); e.type = SDL_EVENT_QUIT; SDL_PushEvent(&e); closes++;
    }
}

/* the loop: events, the timer (real time), the picture; until the game's thread says it is done */
void pfsdl_loop(void)
{
    Uint64 next_tick = SDL_GetTicksNS(), next_frame = next_tick, period = (Uint64)(1000000000.0 * PFM_PIT_DIVISOR / PFM_PIT_CLOCK);
    SDL_Event e;
    update_view();
    t_start = next_tick;
    while (!game_done) {
        Uint64 now;
        if (pfm_mode() == PFM_REALTIME) rt_inputs(SDL_GetTicksNS());
        while (SDL_PollEvent(&e)) event(&e);
#if FIX_B1131
        if (pad) pad_post();                    /* the pad's state as the game's next world step reads it */
#endif
        now = SDL_GetTicksNS();
        pfm_safety_net(20000000ULL);        /* synchronous delivery: an event 20 ms old goes by the signal */
        if (pfm_mode() == PFM_REALTIME) while (now >= next_tick) { pfm_post_timer(); next_tick += period; }
        if (now >= next_frame) { present(); next_frame = now + 14268000; }
        SDL_DelayNS(500000);
    }
    present();
}

void pfsdl_quit(void) { SDL_Quit(); }
