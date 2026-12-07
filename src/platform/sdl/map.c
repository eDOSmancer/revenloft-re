/* @host */
/* map.c - the SDL3 backend's pure mappings (lane 5.F), without the SDL library (only its scancode numbers, the USB
   HID usage IDs of SDL_scancode.h): a key as the bytes a PC keyboard sends, the window <-> mouse driver coordinates,
   the picture's rectangle in the window, the frame's colours.  Unit tests: tests/sdl/t_sdl.c. */
#include <SDL3/SDL_scancode.h>
#include "machine.h"

/* scan code set 1 (what the keyboard controller hands the CPU at port 60h after its translation): the make code, with
   0x100 for an E0-prefixed key; the break code is make | 0x80 with the same prefix */
#define E0 0x100
static int set1(int sc)
{
    if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) {
        static const unsigned char az[26] = { 0x1e, 0x30, 0x2e, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,
                                              0x31, 0x18, 0x19, 0x10, 0x13, 0x1f, 0x14, 0x16, 0x2f, 0x11, 0x2d, 0x15, 0x2c };
        return az[sc - SDL_SCANCODE_A];
    }
    if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_0) return 0x02 + (sc - SDL_SCANCODE_1);   /* 1..9, 0: 02h..0Bh */
    if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F10) return 0x3b + (sc - SDL_SCANCODE_F1);
    switch (sc) {
    case SDL_SCANCODE_RETURN: return 0x1c;          case SDL_SCANCODE_ESCAPE: return 0x01;
    case SDL_SCANCODE_BACKSPACE: return 0x0e;       case SDL_SCANCODE_TAB: return 0x0f;
    case SDL_SCANCODE_SPACE: return 0x39;           case SDL_SCANCODE_MINUS: return 0x0c;
    case SDL_SCANCODE_EQUALS: return 0x0d;          case SDL_SCANCODE_LEFTBRACKET: return 0x1a;
    case SDL_SCANCODE_RIGHTBRACKET: return 0x1b;    case SDL_SCANCODE_BACKSLASH: return 0x2b;
    case SDL_SCANCODE_NONUSHASH: return 0x2b;       case SDL_SCANCODE_SEMICOLON: return 0x27;
    case SDL_SCANCODE_APOSTROPHE: return 0x28;      case SDL_SCANCODE_GRAVE: return 0x29;
    case SDL_SCANCODE_COMMA: return 0x33;           case SDL_SCANCODE_PERIOD: return 0x34;
    case SDL_SCANCODE_SLASH: return 0x35;           case SDL_SCANCODE_CAPSLOCK: return 0x3a;
    case SDL_SCANCODE_F11: return 0x57;             case SDL_SCANCODE_F12: return 0x58;
    case SDL_SCANCODE_SCROLLLOCK: return 0x46;      case SDL_SCANCODE_NUMLOCKCLEAR: return 0x45;
    case SDL_SCANCODE_NONUSBACKSLASH: return 0x56;
    case SDL_SCANCODE_LCTRL: return 0x1d;           case SDL_SCANCODE_LSHIFT: return 0x2a;
    case SDL_SCANCODE_LALT: return 0x38;            case SDL_SCANCODE_RSHIFT: return 0x36;
    case SDL_SCANCODE_RCTRL: return E0 | 0x1d;      case SDL_SCANCODE_RALT: return E0 | 0x38;
    case SDL_SCANCODE_LGUI: return E0 | 0x5b;       case SDL_SCANCODE_RGUI: return E0 | 0x5c;
    case SDL_SCANCODE_APPLICATION: return E0 | 0x5d;
    /* the numeric keypad (NumLock off: the game's cursor block 47h..51h) */
    case SDL_SCANCODE_KP_7: return 0x47;            case SDL_SCANCODE_KP_8: return 0x48;
    case SDL_SCANCODE_KP_9: return 0x49;            case SDL_SCANCODE_KP_MINUS: return 0x4a;
    case SDL_SCANCODE_KP_4: return 0x4b;            case SDL_SCANCODE_KP_5: return 0x4c;
    case SDL_SCANCODE_KP_6: return 0x4d;            case SDL_SCANCODE_KP_PLUS: return 0x4e;
    case SDL_SCANCODE_KP_1: return 0x4f;            case SDL_SCANCODE_KP_2: return 0x50;
    case SDL_SCANCODE_KP_3: return 0x51;            case SDL_SCANCODE_KP_0: return 0x52;
    case SDL_SCANCODE_KP_PERIOD: return 0x53;       case SDL_SCANCODE_KP_MULTIPLY: return 0x37;
    case SDL_SCANCODE_KP_ENTER: return E0 | 0x1c;   case SDL_SCANCODE_KP_DIVIDE: return E0 | 0x35;
    /* the grey keys: the same codes as the keypad's behind E0 */
    case SDL_SCANCODE_HOME: return E0 | 0x47;       case SDL_SCANCODE_UP: return E0 | 0x48;
    case SDL_SCANCODE_PAGEUP: return E0 | 0x49;     case SDL_SCANCODE_LEFT: return E0 | 0x4b;
    case SDL_SCANCODE_RIGHT: return E0 | 0x4d;      case SDL_SCANCODE_END: return E0 | 0x4f;
    case SDL_SCANCODE_DOWN: return E0 | 0x50;       case SDL_SCANCODE_PAGEDOWN: return E0 | 0x51;
    case SDL_SCANCODE_INSERT: return E0 | 0x52;     case SDL_SCANCODE_DELETE: return E0 | 0x53;
    }
    return 0;
}

int pfm_scancode_bytes(int sc, int down, unsigned char out[6])
{
    int c, n = 0;
    if (sc == SDL_SCANCODE_PAUSE) {             /* E1 1D 45 E1 9D C5 on the press, nothing on the release */
        static const unsigned char pause[6] = { 0xe1, 0x1d, 0x45, 0xe1, 0x9d, 0xc5 };
        if (!down) return 0;
        for (n = 0; n < 6; n++) out[n] = pause[n];
        return 6;
    }
    if (sc == SDL_SCANCODE_PRINTSCREEN) {       /* E0 2A E0 37 / E0 B7 E0 AA */
        static const unsigned char make[4] = { 0xe0, 0x2a, 0xe0, 0x37 }, brk[4] = { 0xe0, 0xb7, 0xe0, 0xaa };
        for (n = 0; n < 4; n++) out[n] = down ? make[n] : brk[n];
        return 4;
    }
    if (!(c = set1(sc))) return 0;
    if (c & E0) out[n++] = 0xe0;
    out[n++] = (unsigned char)((c & 0x7f) | (down ? 0 : 0x80));
    return n;
}

/* the picture: 320 x 400 scan lines (modes 13h and X both scan 400 lines); aspect 0 shows them as square pixels of
   the 320 x 200 image (640 x 400 per unit, an integer factor b), aspect 1 as a 4:3 picture (640 x 480 per unit, the
   largest integer factor that fits; below 1 the window's size, fitted) */
void pfm_view_for_window(int ww, int wh, int aspect, struct pfm_view *v)
{
    int uw = 640, uh = aspect ? 480 : 400, b = ww / uw < wh / uh ? ww / uw : wh / uh;
    if (b >= 1) { v->vw = uw * b; v->vh = uh * b; }
    else if (ww * uh < wh * uw) { v->vw = ww; v->vh = ww * uh / uw; }
    else { v->vh = wh; v->vw = wh * uw / uh; }
    if (v->vw < 1) v->vw = 1;
    if (v->vh < 1) v->vh = 1;
    v->vx = (ww - v->vw) / 2; v->vy = (wh - v->vh) / 2;
}

/* the mouse: the pointer's place in the picture as a fraction u, v of its width and height (16-bit fixed point,
   0..65535), which the driver turns into a position inside the range the program set (int 33h functions 7 / 8: the
   game sets 0..27Eh x 0..C7h at the start, 0..27Eh x 0..18Fh for its 400-line cursor) - the whole picture covers the
   whole range, as the pointer on a DOS screen does; and back (the scripted tests): the window point at the middle of
   a driver position's cell */
void pfm_window_to_unit(const struct pfm_view *v, float wx, float wy, int *u, int *w)
{
    double fu = ((double)wx - v->vx) * 65536.0 / v->vw, fw = ((double)wy - v->vy) * 65536.0 / v->vh;
    *u = fu < 0 ? 0 : fu > 65535 ? 65535 : (int)fu;
    *w = fw < 0 ? 0 : fw > 65535 ? 65535 : (int)fw;
}
int pfm_unit_to_range(int u, int lo, int hi) { return lo + (int)(((long long)u * (hi - lo + 1)) >> 16); }
void pfm_driver_to_window(const struct pfm_view *v, const int range[4], int x, int y, float *wx, float *wy)
{
    int nx = range[1] - range[0] + 1, ny = range[3] - range[2] + 1;
    long long u = ((long long)(x - range[0]) * 65536 + 32768) / nx, w = ((long long)(y - range[2]) * 65536 + 32768) / ny;
    *wx = (float)(v->vx + ((double)u + 0.5) * v->vw / 65536.0);
    *wy = (float)(v->vy + ((double)w + 0.5) * v->vh / 65536.0);
}

void pfm_frame_argb(const unsigned char *pix, int rows, const unsigned char *rgb, unsigned *out)
{
    int k;
    for (k = 0; k < rows * 320; k++) {
        const unsigned char *c = rgb + 3 * pix[k];
        out[k] = 0xff000000u | (unsigned)c[0] << 16 | (unsigned)c[1] << 8 | c[2];
    }
}
