/* @host */
/* script.c - scripted input for the SDL3 program's tests (lane 5.F): lock step (machine.c PFM_LOCKSTEP), the input of a
   script injected as SDL events at the service points, so that a run on the real DOS backend + the machine + SDL is
   comparable with what the fake backend gives for the same input (tools/port/sdltest.py makes the script from a fake
   run's FAKE.LOG: the events in the order the fake delivered them, each with the virtual clock at its delivery).
   Lines:
     program N          the events below are for a run of CODE.N (held until it runs)
     click R C @T       a left click at the game's position row R, column C (the driver's position C * 2, R)
     rclick R C @T      the same with the right button
     key K [S] @T       a key: K the code the game's key reader returns (ASCII, or 0x100 + scan code), S the shift
                        keys held with it (1 left, 2 right; the fake's pf_shift_state answer)
     end                (lane 5.G) CODE.2 ends at its main loop's next iteration with exit code 61h, as when the
                        script is exhausted there (the tests' cycles of R.EXE's sequence)
     auto               (lane 5.G) the fake's `auto` given: its idle count of the mouse polls runs (the script's
                        `screen` lines can then run inside a loop of the game's own after 1000 idle polls, as there)
     frameto F          (lane 5.G) no input before the run's main loop has made F iterations (F calls of the Space
                        latch: the fake's fk_frames; its `frames N` lines log the count reached)
     quit               Alt+Q, as the keyboard sends it
     screen LABEL       (CODE.2) the CRCs of the shown page, as the fake's `screen`, at the main loop's next iteration
     note TEXT          a line to the log
   As the fake keyboard of CODE.2 does, a run of CODE.2 that reaches the main loop with the script exhausted ends with
   exit code 61h.
   @T: the tick count set when the event is delivered as the fake delivered it (the next read of the counter gives
   T + 1, as the fake's next read does): the clock at every input is the fake's.  Delivery follows the fake drivers
   (src/platform/fake/mouse_c1.c, mouse_c2.c, irq_c1.c, irq_c2.c):
     CODE.1 click   at the mouse status calls: the pointer moves to the position (again at each call until the
                    program's cursor is drawn there, glue.c), 8 calls later the button goes down (that call sees it:
                    @T), at the next call up;
     CODE.2 click   button down at a status call or a key peek, held for 7 more of them, up at the 8th (@T there):
                    the fake's key peek polls its mouse too (irq_c2.c key_peek), so it counts as a poll;
     CODE.1 key     at a key poll (pf_input_poll, pf_key_pending, pf_key_peek, pf_key_wait: the program's calls are
                    renamed to the glue, glue.c): make code (@T); the next event waits until the program has taken the
                    key (a wait returned it); the break code goes just before the next event's input;
     CODE.2 key     make at the main loop's Space latch (pf_key_take_space: the end of an iteration) or a key poll,
                    break at the next Space latch (@T there): down for one iteration, as the fake holds it; (lane 5.V)
                    a key wait that takes it ends it there (@T) with its break, as the fake's key wait consumes the
                    key;
     CODE.2 click   (lane 5.V) its button still down when the program waits for a key (the glue's wait point, before
                    the wait's key poll): up there (@T), as the fake mouse lets it go.
   The log (SDL.LOG in the current directory): every event as delivered with the clock, the screen lines.
   Lane 6.H (FIX_B1131 only; tools/port/sdltest.py pad1), at the main loop's next iteration each:
     pad attach | detach | axis K V | button K 0|1   the virtual game pad (sdl.c pfsdl_pad_command): attached, detached,
                        its axis K (include/pf_pad.h's order) to V (-32768 .. 32767), its button K (SDL's order) down / up
     peek LABEL ADDR N  N bytes at ADDR (hex; the test resolves the program's symbols) to the log, in hex
     poke ADDR BYTES    the bytes (hex, no spaces) written at ADDR (a test's set-up of the game's state)
   Lane 6.J (FIX_B1131 only; pad2):
     overlay LABEL      the overlay the program has set (include/pf_overlay.h, machine.h pfm_overlay_get) to the log,
                        one item per line (kind, glyph, colour, column, row, width, height; lane 6.K: a text item's
                        text, an image item's picture size and key)
   Lane 6.N (FIX_B1131 only; pad5): the pad, peek, poke and overlay lines run at a read of the pad too (the program's
   read through include/pf_pad.h - the main loop's once per iteration, the inventory screen's once per step of its own),
   so that a script can work inside the inventory, whose loop makes no main-loop iteration;
     padto P            no input before the run's P-th read of the pad (as frameto F for the iterations)
   Lane 6.O (FIX_B1131 only; pad6 ...): the game's own screens read the pad at every poll of their waits (the menu bar, the
   dialogue, a message, the save screen ...: include/engpad.h), so that their counts are the program's business:
     padby N            no input before the N-th read of the pad after this line is reached
     shot NAME          a picture of the screen as RAVENLOFT_SHOT_EVENTS/NAME.bmp (debugging a script; nothing without it)
   Lane 6.S (FIX_B1131 only; tools/port/ovlshot.py, the pixel checks of pad3 / pad5 / pad6s):
     wshot NAME [WxH[a] ...]   window shots: the picture with the overlay as a window of W x H shows it (a: --aspect 4:3),
                        drawn by sdl.c's own code into a texture of that size and read back, as RAVENLOFT_WSHOT_DIR/
                        NAME-WxH[a].bmp, the picture alone as NAME-pic.bmp (nothing without the variable); the sizes
                        RAVENLOFT_WSHOT_SIZES (the same form) if set, else the line's, else 640x400 1280x800; the overlay
                        to the log as the `overlay` command's lines with `wshot` for `overlay`
   Debugging (lane 5.G): RAVENLOFT_POINTS=1 counts the service points between events; RAVENLOFT_PEEK=ADDR:N logs N bytes at
   the address (hex; `nm build/sdl/ravenloft`) and their CRC at every main-loop iteration. */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "machine.h"
#include "fixes.h"
#if FIX_B1131
#include "pf_overlay.h"                     /* lane 6.J: the overlay command */
#endif

extern void pfsdl_push_and_wait(SDL_Event *ev, int n);
extern void pfsdl_view_cached(struct pfm_view *v);

enum { S_PROGRAM, S_CLICK, S_RCLICK, S_KEY, S_QUIT, S_SCREEN, S_NOTE, S_FRAMETO, S_AUTO, S_END, S_PAD, S_PEEK, S_POKE, S_OVERLAY, S_PADTO, S_PADBY, S_SHOT, S_WSHOT };
struct sev { int kind, a, b, t; char text[64]; unsigned long addr; };
static struct sev *ev; static int nev, pos, phase, polls, held_key = -1, held_shift, last_x = 320, last_y = 100, held_btn, held_btn2, held_r, held_c;
static FILE *logf;
static unsigned long pads;                 /* lane 6.N: the program's pad reads in this run (PT_PAD) */
static unsigned long frames, idle, idle_frame, runs, program_taken = (unsigned long)-1; static int auto_on, cmd_ok;               /* main-loop iterations of this run (the Space latch calls), as the fake's fk_frames */
static unsigned long kinds[16];            /* service points by kind since the last event (RAVENLOFT_POINTS=1) */
enum { PT_TICK = PFM_POINT_TICK, PT_MOUSE = PFM_POINT_MOUSE, PT_STI = PFM_POINT_STI, PT_KEY = 10, PT_FRAME = 11, PT_TAKEN = 12, PT_PEEK = 13, PT_POLL = 14, PT_WAIT = 15, PT_PAD = PFM_POINT_PAD };

static void slog(const char *fmt, ...)
{
    va_list a;
    if (!logf) return;
    va_start(a, fmt); vfprintf(logf, fmt, a); va_end(a);
    fputc('\n', logf); fflush(logf);
}

int pfsdl_script_load(const char *path)
{
    FILE *f = fopen(path, "r"); char line[256];
    if (!f) return 0;
    while (fgets(line, sizeof line, f)) {
        struct sev e; char w[32], *at; memset(&e, 0, sizeof e); e.t = -1;
        if (sscanf(line, "%31s", w) != 1 || w[0] == '#') continue;
        if ((at = strchr(line, '@')) != 0) e.t = atoi(at + 1);
        if (!strcmp(w, "program")) { e.kind = S_PROGRAM; sscanf(line, "%*s %d", &e.a); }
        else if (!strcmp(w, "click") || !strcmp(w, "rclick")) { e.kind = w[0] == 'r' ? S_RCLICK : S_CLICK; sscanf(line, "%*s %d %d", &e.a, &e.b); }
        else if (!strcmp(w, "key")) { e.kind = S_KEY; sscanf(line, "%*s %i %i", &e.a, &e.b); }
        else if (!strcmp(w, "auto")) e.kind = S_AUTO;
        else if (!strcmp(w, "end")) e.kind = S_END;
        else if (!strcmp(w, "frameto")) { e.kind = S_FRAMETO; sscanf(line, "%*s %d", &e.a); }
        else if (!strcmp(w, "quit")) e.kind = S_QUIT;
        else if (!strcmp(w, "screen")) { e.kind = S_SCREEN; sscanf(line, "%*s %63s", e.text); }
#if FIX_B1131
        else if (!strcmp(w, "pad")) {           /* lane 6.H: a = 0 attach, 1 axis, 2 button, 3 detach; b, t: index, value */
            char op[16] = ""; int k = 0, v = 0; e.kind = S_PAD; sscanf(line, "%*s %15s %i %i", op, &k, &v);
            e.a = !strcmp(op, "attach") ? 0 : !strcmp(op, "axis") ? 1 : !strcmp(op, "button") ? 2 : !strcmp(op, "detach") ? 3 : -1;
            if (e.a < 0) { fprintf(stderr, "script: unknown pad command %s", line); fclose(f); return 0; }
            e.b = k; e.t = v;
        }
        else if (!strcmp(w, "peek")) { e.kind = S_PEEK; sscanf(line, "%*s %63s %lx %i", e.text, &e.addr, &e.a); }
        else if (!strcmp(w, "poke")) { e.kind = S_POKE; sscanf(line, "%*s %lx %63s", &e.addr, e.text); }
        else if (!strcmp(w, "overlay")) { e.kind = S_OVERLAY; sscanf(line, "%*s %63s", e.text); }    /* lane 6.J */
        else if (!strcmp(w, "padto")) { e.kind = S_PADTO; sscanf(line, "%*s %d", &e.a); }    /* lane 6.N */
        else if (!strcmp(w, "padby")) { e.kind = S_PADBY; sscanf(line, "%*s %d", &e.a); e.b = 0; }    /* lane 6.O */
        else if (!strcmp(w, "shot")) { e.kind = S_SHOT; sscanf(line, "%*s %63s", e.text); }    /* lane 6.O */
        else if (!strcmp(w, "wshot")) {         /* lane 6.S: the name and the window sizes, as written */
            char *a = line + strspn(line, " \t") + 5; e.kind = S_WSHOT;
            a += strspn(a, " \t"); a[strcspn(a, "\r\n#")] = 0; snprintf(e.text, sizeof e.text, "%.63s", a);
        }
#endif
        else if (!strcmp(w, "note")) { e.kind = S_NOTE; line[strcspn(line, "\r\n")] = 0; snprintf(e.text, sizeof e.text, "%.63s", line + 5); }
        else { fprintf(stderr, "script: unknown line %s", line); fclose(f); return 0; }
        ev = realloc(ev, sizeof *ev * (size_t)(nev + 1)); ev[nev++] = e;
    }
    fclose(f);
    logf = fopen("SDL.LOG", "a");
    slog("script: %d events", nev);
    return 1;
}
void pfsdl_script_log(const char *line) { slog("%s", line); }

/* the SDL scancode of a key code of the game's reader (keys.h: ASCII, or 0x100 + scan code) */
static int scancode_of(int code)
{
    int sc; unsigned char b[6];
    if (code >= 'a' && code <= 'z') code -= 32;
    if (code >= 'A' && code <= 'Z') return SDL_SCANCODE_A + code - 'A';
    if (code >= '1' && code <= '9') return SDL_SCANCODE_1 + code - '1';
    switch (code) {
    case '0': return SDL_SCANCODE_0;     case 13: return SDL_SCANCODE_RETURN; case 8: return SDL_SCANCODE_BACKSPACE;
    case 27: return SDL_SCANCODE_ESCAPE; case ' ': return SDL_SCANCODE_SPACE; case 9: return SDL_SCANCODE_TAB;
    case '-': return SDL_SCANCODE_MINUS; case '.': return SDL_SCANCODE_PERIOD; case ',': return SDL_SCANCODE_COMMA;
    }
    if (code > 0x100)                       /* 0x100 + scan code: the key whose set-1 make code it is, without E0 */
        for (sc = 0; sc < SDL_SCANCODE_COUNT; sc++)
            if (pfm_scancode_bytes(sc, 1, b) == 1 && b[0] == (code & 0xff)) return sc;
    return SDL_SCANCODE_UNKNOWN;
}

static void key_event(SDL_Event *e, int sc, int down)
{
    memset(e, 0, sizeof *e);
    e->type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    e->key.scancode = (SDL_Scancode)sc; e->key.down = down;
}
static int mouse_events(SDL_Event *e, int row, int col, int button, int down, int move)
{
    struct pfm_view v; float x, y; int n = 0, dx = 2 * col, dy = row, range[4];
    pfsdl_view_cached(&v); pfm_mouse_range(range);
    pfm_driver_to_window(&v, range, dx, dy, &x, &y);
    if (move) {
        memset(&e[n], 0, sizeof e[n]);
        e[n].type = SDL_EVENT_MOUSE_MOTION; e[n].motion.x = x; e[n].motion.y = y;
        e[n].motion.xrel = (float)(dx - last_x) * (float)v.vw / 640.0f; e[n].motion.yrel = (float)(dy - last_y) * (float)v.vh / 400.0f;
        n++; last_x = dx; last_y = dy;
    }
    if (button) {
        memset(&e[n], 0, sizeof e[n]);
        e[n].type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e[n].button.button = (Uint8)button; e[n].button.down = down; e[n].button.x = x; e[n].button.y = y;
        n++;
    }
    return n;
}
static int mouse_events(SDL_Event *e, int row, int col, int button, int down, int move);
/* the shift keys a key event holds with it (bits 1 left, 2 right: the fake's pf_shift_state answer) */
static int shift_events(SDL_Event *e, int bits)
{
    int n = 0;
    if (bits & 1) key_event(&e[n++], SDL_SCANCODE_LSHIFT, 1);
    if (bits & 2) key_event(&e[n++], SDL_SCANCODE_RSHIFT, 1);
    held_shift = bits & 3;
    return n;
}
/* what the last event left pressed: its release goes ahead of the next input (a key's break code; a CODE.1 click's
   button, which the fake reports for one status call only: it is also released at the next status call) */
static int release_held(SDL_Event *e)
{
    int n = 0;
    if (held_key >= 0) { key_event(e, held_key, 0); held_key = -1; n++; }
    if (held_shift & 1) { key_event(e + n, SDL_SCANCODE_LSHIFT, 0); n++; }
    if (held_shift & 2) { key_event(e + n, SDL_SCANCODE_RSHIFT, 0); n++; }
    held_shift = 0;
    if (held_btn) { n += mouse_events(e + n, held_r, held_c, held_btn, 0, 0); held_btn = 0; }
    return n;
}
static void done(const char *what, int clock_set)
{
    struct sev *s = &ev[pos];
    if (clock_set && s->t >= 0) pfm_set_tick_request(s->t);
    if (s->kind == S_KEY) slog("%d %s %d clock %d (reads %lu)", pos, what, s->a, s->t, pfm_tick_reads());
    else if (s->kind == S_CLICK || s->kind == S_RCLICK) slog("%d %s %d %d clock %d (reads %lu)", pos, what, s->a, s->b, s->t, pfm_tick_reads());
    else slog("%d %s", pos, what);
    if (getenv("RAVENLOFT_POINTS")) { slog("   points since: tick %lu mouse %lu sti %lu key %lu frame %lu", kinds[PT_TICK], kinds[PT_POLL], kinds[PT_STI], kinds[PT_KEY], kinds[PT_FRAME]); memset(kinds, 0, sizeof kinds); }
    pos++; phase = 0; polls = 0;
    if (getenv("RAVENLOFT_SHOT_EVENTS")) {      /* a picture after each event (debugging a script) */
        char f[300]; extern void pfsdl_request_shot(const char *); snprintf(f, sizeof f, "%s/ev%03d.bmp", getenv("RAVENLOFT_SHOT_EVENTS"), pos - 1); pfsdl_request_shot(f);
    }
}

#if FIX_B1131
extern void pfsdl_window_shot(const char *file, const char *pic, int w, int h, int aspect);
/* the overlay the program has set to the log (lane 6.J's `overlay` lines; lane 6.S: `wshot` lines too) */
static void log_overlay(const char *what, const char *label)
{
    struct pf_overlay_item it[PF_OVERLAY_MAX]; int i, n = pfm_overlay_get(it, PF_OVERLAY_MAX);
    slog("%s %s frame %lu: %d items", what, label, frames, n);
    for (i = 0; i < n; i++) {
        char extra[80] = "";
        if (it[i].kind == PF_OVL_TEXT) { it[i].text[PF_OVL_TEXT_MAX - 1] = 0; snprintf(extra, sizeof extra, " text '%s'", it[i].text); }   /* lane 6.K */
        if (it[i].kind == PF_OVL_IMAGE) { int w, h, key; pfm_overlay_image_get(it[i].glyph, &w, &h, &key, 0); snprintf(extra, sizeof extra, " image %dx%d key %d", w, h, key); }
        if (it[i].screen) snprintf(extra + strlen(extra), sizeof extra - strlen(extra), " screen");   /* lane 6.N: the inventory's */
        slog("%s %s item %d: kind %d glyph %d colour %d at %d %d size %d %d%s", what, label, i, it[i].kind, it[i].glyph, it[i].colour, it[i].col, it[i].row, it[i].w, it[i].h, extra);
    }
}
#endif

extern void pfm_prog_exit(int code);
static void point(int kind)
{
    SDL_Event e[8]; int n = 0, prog = pfm_program();
    struct sev *s;
    kinds[kind & 15]++;
    if (kind == PT_FRAME) frames++;
    if (kind == PT_PAD) pads++;             /* lane 6.N */
    if (kind == PT_FRAME && getenv("RAVENLOFT_PEEK")) { unsigned long a = 0, n = 0; sscanf(getenv("RAVENLOFT_PEEK"), "%lx:%lu", &a, &n); { char hx[128]; unsigned long i; for (i = 0; i < n && i < 40; i++) sprintf(hx + 3 * i, "%02x ", ((const unsigned char *)a)[i]); slog("peek frame %lu crc %08lx %s", frames, pfm_crc32(0, (const unsigned char *)a, n), hx); } }
    if (held_btn && kind == PT_POLL) { n = release_held(e); pfsdl_push_and_wait(e, n); n = 0; return; }
    cmd_ok = kind == PT_FRAME;
    if (prog == 2 && (kind == PT_POLL || kind == PT_PEEK) && pos < nev) {
        /* the fake mouse's idle count (src/platform/fake/mouse_c2.c): with `auto` given, the polls without a click to
           deliver and without a main-loop iteration are counted; at 1000 the script's commands may run there (a
           `screen` inside a loop of the game's own: the inventory, the automap, a menu) */
        if (ev[pos].kind != S_CLICK && ev[pos].kind != S_RCLICK) {
            if (frames != idle_frame) { idle_frame = frames; idle = 0; }
            if (idle == 1000) {
                cmd_ok = 1;
                while (pos < nev && (ev[pos].kind == S_SCREEN || ev[pos].kind == S_NOTE || ev[pos].kind == S_AUTO)) {
                    struct sev *c = &ev[pos];
                    if (c->kind == S_SCREEN) { unsigned long k4[4]; pfm_screen_crcs(k4); slog("%s shown page %d planes %08lx %08lx %08lx %08lx", c->text, pfm_shown_address() / 0x8000, k4[0], k4[1], k4[2], k4[3]); }
                    else if (c->kind == S_NOTE) slog("%d note %s", pos, c->text);
                    pos++;
                }
                cmd_ok = 0;
                if (pos < nev && (ev[pos].kind == S_CLICK || ev[pos].kind == S_RCLICK)) idle = 0;
            }
            if (auto_on && pos < nev && ev[pos].kind != S_CLICK && ev[pos].kind != S_RCLICK && ++idle == 2000)
                slog("2000 polls without input: the fake would give its auto click here (not modelled)");
        } else idle = 0;
    }
    if (pos >= nev && prog == 2 && kind == PT_FRAME && nev) {  /* as the fake keyboard (irq_c2.c): the end of the run */
        slog("script exhausted in the main loop"); pfm_prog_exit(0x61);
    }
    while (pos < nev) {
        s = &ev[pos];
        switch (s->kind) {
        case S_PROGRAM:                     /* one `program` line per run: the next is for the next run (lane 5.G) */
            if (prog != s->a || program_taken == runs) return;
            program_taken = runs; slog("%d program %d", pos, s->a); pos++; continue;
        case S_NOTE: slog("%d note %s", pos, s->text); pos++; continue;
        case S_END:                         /* CODE.2 in its main loop: the run ends as at the script's end */
            if (prog != 2 || kind != PT_FRAME) return;
            slog("%d end in the main loop", pos); pos++; pfm_prog_exit(0x61); return;
        case S_AUTO: if (!cmd_ok) return; auto_on = 1; pos++; continue;   /* a command: at the quiet point */
        case S_FRAMETO:                     /* the fake's `frames N`: no input before this run's iteration a */
            if (frames < (unsigned long)s->a) return;
            slog("%d frames to %lu", pos, frames); pos++; continue;
#if FIX_B1131
        case S_PAD:                         /* lane 6.H: at the main loop's iteration, before its pad read (lane 6.O: CODE.1 at a
                                               pad read of its screens) */
            if ((prog != 2 && kind != PT_PAD) || (kind != PT_FRAME && kind != PT_PAD)) return;
            { extern void pfsdl_pad_command(int what, int a, int b); pfsdl_pad_command(s->a, s->b, s->t); }
            slog("%d pad %d %d %d (frame %lu)", pos, s->a, s->b, s->t, frames); pos++; continue;
        case S_PEEK: {
            char hx[3 * 64 + 1]; int i, n = s->a > 64 ? 64 : s->a;
            if (prog != 2 || (kind != PT_FRAME && kind != PT_PAD)) return;
            for (i = 0; i < n; i++) sprintf(hx + 3 * i, "%02x ", ((const unsigned char *)s->addr)[i]);
            hx[3 * n] = 0;
            slog("peek %s frame %lu: %s", s->text, frames, hx); pos++; continue;
        }
        case S_POKE: {
            int i; unsigned v;
            if (prog != 2 || (kind != PT_FRAME && kind != PT_PAD)) return;
            for (i = 0; s->text[2 * i] && s->text[2 * i + 1] && sscanf(s->text + 2 * i, "%2x", &v) == 1; i++) ((unsigned char *)s->addr)[i] = (unsigned char)v;
            slog("%d poke %lx %s (frame %lu)", pos, s->addr, s->text, frames); pos++; continue;
        }
        case S_PADTO:                       /* lane 6.N: no input before this run's pad read a (the main loop's and the game's own
                                               loops' - the inventory's - reads alike) */
            if (pads < (unsigned long)s->a) return;
            slog("%d pads to %lu (frame %lu)", pos, pads, frames); pos++; continue;
        case S_SHOT:                        /* lane 6.O: a picture of the screen (RAVENLOFT_SHOT_EVENTS/NAME.bmp; nothing without) */
            if (kind != PT_FRAME && kind != PT_PAD) return;
            if (getenv("RAVENLOFT_SHOT_EVENTS") && *getenv("RAVENLOFT_SHOT_EVENTS")) {
                char f[300]; extern void pfsdl_request_shot(const char *); snprintf(f, sizeof f, "%s/%s.bmp", getenv("RAVENLOFT_SHOT_EVENTS"), s->text); pfsdl_request_shot(f);
            }
            slog("%d shot %s (frame %lu)", pos, s->text, frames); pos++; continue;
        case S_PADBY:                       /* lane 6.O: no input before the a-th pad read after this line is reached (the game's
                                               screens read the pad at every poll of their waits: a count from here) */
            if (!s->b) { s->b = 1; s->t = (int)pads + s->a; }
            if (pads < (unsigned long)s->t) return;
            slog("%d pads by %d to %lu (frame %lu)", pos, s->a, pads, frames); pos++; continue;
        case S_OVERLAY:                     /* lane 6.J */
            if ((prog != 2 && kind != PT_PAD) || (kind != PT_FRAME && kind != PT_PAD)) return;
            log_overlay("overlay", s->text); pos++; continue;
        case S_WSHOT: {                     /* lane 6.S: window shots (RAVENLOFT_WSHOT_DIR/NAME-WxH[a].bmp, NAME-pic.bmp; the
                                               sizes RAVENLOFT_WSHOT_SIZES, else the line's, else 640x400 1280x800) and the
                                               overlay to the log as `wshot NAME item ...` */
            const char *dir = getenv("RAVENLOFT_WSHOT_DIR"), *sz = getenv("RAVENLOFT_WSHOT_SIZES"); char name[64] = "";
            int used = 0, w, h, first = 1;
            if ((prog != 2 && kind != PT_PAD) || (kind != PT_FRAME && kind != PT_PAD)) return;
            sscanf(s->text, "%63s%n", name, &used);
            if (!sz || !*sz) sz = s->text[used] ? s->text + used : "640x400 1280x800";
            log_overlay("wshot", name);
            while (dir && *dir && *sz) {
                char f[400], pic[400]; int n = 0;
                sz += strspn(sz, " ,");
                if (sscanf(sz, "%dx%d%n", &w, &h, &n) != 2) break;
                sz += n;
                snprintf(f, sizeof f, "%s/%s-%dx%d%s.bmp", dir, name, w, h, *sz == 'a' ? "a" : "");
                snprintf(pic, sizeof pic, "%s/%s-pic.bmp", dir, name);
                pfsdl_window_shot(f, first ? pic : 0, w, h, *sz == 'a');
                slog("%d wshot %s %dx%d%s (frame %lu)", pos, name, w, h, *sz == 'a' ? " 4:3" : "", frames);
                if (*sz == 'a') sz++;
                first = 0;
            }
            pos++; continue;
        }
#endif
        case S_SCREEN: {
            unsigned long c[4];
            if (!cmd_ok) return;
            pfm_screen_crcs(c);
            slog("%s shown page %d planes %08lx %08lx %08lx %08lx", s->text, pfm_shown_address() / 0x8000, c[0], c[1], c[2], c[3]);
            pos++; continue;
        }
        case S_QUIT:
            if (kind != PT_KEY && kind != PT_FRAME) return;
            n = release_held(e);
            key_event(&e[n++], SDL_SCANCODE_LALT, 1); key_event(&e[n++], SDL_SCANCODE_Q, 1);
            key_event(&e[n++], SDL_SCANCODE_Q, 0); key_event(&e[n++], SDL_SCANCODE_LALT, 0);
            pfsdl_push_and_wait(e, n); done("quit", 0); return;
        case S_KEY:
            if (prog == 2 && kind == PT_WAIT) return;   /* lane 5.V: the press comes at the wait's key poll (PT_KEY) */
            if (prog == 1) {                /* make at a key poll; the event ends when the program takes the key */
                if (phase == 0) {
                    if (kind != PT_KEY) return;
                    n = release_held(e);
                    n += shift_events(e + n, s->b);
                    held_key = scancode_of(s->a); key_event(&e[n++], held_key, 1);
                    pfsdl_push_and_wait(e, n); if (s->t >= 0) pfm_set_tick_request(s->t); phase = 1; return;
                }
                if (kind != PT_TAKEN) return;
                done("key", 0); continue;
            }
            if (phase == 0) {               /* CODE.2: down for one main-loop iteration, from its start (the end of
                                               the last one) or from the first key poll outside the main loop */
                if (kind != PT_KEY && kind != PT_FRAME) return;
                n = release_held(e);
                n += shift_events(e + n, s->b);
                held_key = scancode_of(s->a); key_event(&e[n++], held_key, 1);
                pfsdl_push_and_wait(e, n); phase = 1; return;
            }
            /* lane 5.V: a wait that took the key ends it, as the fake's key wait consumes its key (irq_c2.c key_wait):
               typed, the key comes up at once */
            if (kind == PT_TAKEN) { n = release_held(e); pfsdl_push_and_wait(e, n); done("key", 1); continue; }
            if (kind != PT_FRAME) return;
            n = release_held(e); pfsdl_push_and_wait(e, n); done("key", 1); return;
        case S_CLICK: case S_RCLICK: {
            int b = s->kind == S_CLICK ? SDL_BUTTON_LEFT : SDL_BUTTON_RIGHT;
            /* CODE.2: the fake's key peek polls its mouse as well (src/platform/fake/irq_c2.c key_peek: loops waiting
               on the click ring and the keyboard get clicks there), so each peek is one of the 8 polls of a click */
            /* lane 5.V: a CODE.2 click whose button is down is let go when the program waits for a key (the glue's wait
               point), as the fake mouse lets it go (src/platform/fake/mouse_c2.c fk_mouse_release_held): the loops that
               read keys only - the save screen's name editor, entered with the slot's click down - never poll it */
            if (prog == 2 && kind == PT_WAIT && phase) {
                n = mouse_events(e, s->a, s->b, b, 0, 0); pfsdl_push_and_wait(e, n); held_btn2 = 0;
                done(s->kind == S_CLICK ? "click" : "rclick", 1); continue;
            }
            if (kind != PT_POLL && !(prog == 2 && kind == PT_PEEK)) return;
            if (prog == 1) {
                if (phase == 0) { n = release_held(e); n += mouse_events(e + n, s->a, s->b, 0, 0, 1); pfsdl_push_and_wait(e, n); phase = 1; polls = 1; return; }
                if (phase == 1) {           /* the pointer moved again until the program's cursor is drawn there */
                    int there = !pfm_cursor_at || pfm_cursor_at(s->a, s->b);
                    if (!there) { n = mouse_events(e, s->a, s->b, 0, 0, 1); pfsdl_push_and_wait(e, n); }
                    if (++polls < 9 || !there) { if (polls > 9) polls = 9; return; }   /* 8 calls with the position, the 9th sees the button */
                    n = mouse_events(e, s->a, s->b, b, 1, 0); pfsdl_push_and_wait(e, n);
                    held_btn = b; held_r = s->a; held_c = s->b;
                    done(s->kind == S_CLICK ? "click" : "rclick", 1); return;
                }
                return;
            }
            if (phase == 0) {
                n = release_held(e); n += mouse_events(e + n, s->a, s->b, b, 1, 1); pfsdl_push_and_wait(e, n); phase = 1; polls = 1;
                if (getenv("RAVENLOFT_POINTS")) slog("   press at %s (reads %lu)", kind == PT_PEEK ? "peek" : "poll", pfm_tick_reads());
                held_btn2 = b; held_r = s->a; held_c = s->b;   /* a program that ends while it is down: released at the next run */
                return;
            }
            if (++polls < 8) return;
            n = mouse_events(e, s->a, s->b, b, 0, 0); pfsdl_push_and_wait(e, n); held_btn2 = 0;
            done(s->kind == S_CLICK ? "click" : "rclick", 1); return;
        }
        }
        return;
    }
}
void pfsdl_script_start(void) { pfm_point_hook = point; }
/* a program starts (src/app/sdl/main.c): what is left of the last run's part of the script is not delivered (the
   fake run it was made from ended there too); the next `program` line is next */
void pfsdl_script_new_run(void)
{
    SDL_Event e[4]; int n = release_held(e);
    if (held_btn2) { n += mouse_events(e + n, held_r, held_c, held_btn2, 0, 0); held_btn2 = 0; }
    if (n) pfsdl_push_and_wait(e, n);
    last_x = 320; last_y = 100;                 /* the mouse driver's reset position (machine.c) */
    frames = 0; idle = 0; idle_frame = 0; auto_on = 0; runs++; pads = 0;
    if (pos == 0) return;
    while (pos < nev && ev[pos].kind != S_PROGRAM) { slog("%d not delivered (the run ended)", pos); pos++; }
    phase = 0; polls = 0;
}

/* the glue's key and frame points (glue.c) */
void pfm_key_taken(int code) { (void)code; if (pfm_mode() == PFM_LOCKSTEP && pfm_point_hook) pfm_point_hook(PT_TAKEN); }
void pfm_key_point(void) { if (pfm_mode() == PFM_LOCKSTEP && pfm_point_hook) pfm_point_hook(PT_KEY); pfm_service(); }
void pfm_poll_point(void) { if (pfm_mode() == PFM_LOCKSTEP && pfm_point_hook) pfm_point_hook(PT_POLL); pfm_service(); }
void pfm_wait_point(void) { if (pfm_mode() == PFM_LOCKSTEP && pfm_point_hook) pfm_point_hook(PT_WAIT); pfm_service(); }   /* lane 5.V */
void pfm_peek_point(void) { if (pfm_mode() == PFM_LOCKSTEP && pfm_point_hook) pfm_point_hook(PT_PEEK); pfm_service(); }
void pfm_frame_point(void) { if (pfm_mode() == PFM_LOCKSTEP && pfm_point_hook) pfm_point_hook(PT_FRAME); pfm_service(); }
