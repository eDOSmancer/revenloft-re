/* pf_pad.h - the platform interface: a game pad (phase 6, lane 6.H; docs/fixes.md "B1131", the switch of register
   entry B1131).  Only the native builds have it (every user is compiled under that switch, native builds only): the SDL
   direct program reads the first
   connected pad of the XInput layout (src/platform/native/native.c over src/platform/sdl/sdl.c); every other platform -
   the DOS backend compiled natively (the SDL machine build, the host build), the fake backend of the integration
   tests - answers "no pad" (pf_pad_read 0, or a reader whose pad is not present).  Nothing here is SDL.

   The pad's state as the game reads it, once per world step: two sticks and two triggers after the dead zone, the
   buttons as bits, and the user's settings of RAVENLOFT.INI that the game applies (the platform carries them, it does
   not know what they mean). */
#ifndef PF_PAD_H
#define PF_PAD_H

#define PF_PAD_ONE      1024            /* a stick or trigger at full deflection (after the dead zone) */
#define PF_PAD_RAW_MAX  32767           /* the raw range of an axis: -32768 .. 32767 (a trigger 0 .. 32767) */
enum { PF_PAD_LX, PF_PAD_LY, PF_PAD_RX, PF_PAD_RY, PF_PAD_LTRIG, PF_PAD_RTRIG, PF_PAD_AXES };
/* the sticks: x positive to the right, y positive down (pulled back) */

/* the buttons (bit n; the XInput / SDL gamepad order): every button a pad has fits, the triggers count as buttons too
   (pressed past half way) */
#define PF_PAD_A        (1u << 0)       /* the bottom face button (SDL: south) */
#define PF_PAD_B        (1u << 1)
#define PF_PAD_X        (1u << 2)
#define PF_PAD_Y        (1u << 3)
#define PF_PAD_BACK     (1u << 4)
#define PF_PAD_GUIDE    (1u << 5)
#define PF_PAD_START    (1u << 6)
#define PF_PAD_LS       (1u << 7)       /* the sticks pressed */
#define PF_PAD_RS       (1u << 8)
#define PF_PAD_LB       (1u << 9)       /* the shoulder buttons */
#define PF_PAD_RB       (1u << 10)
#define PF_PAD_UP       (1u << 11)      /* the direction pad */
#define PF_PAD_DOWN     (1u << 12)
#define PF_PAD_LEFT     (1u << 13)
#define PF_PAD_RIGHT    (1u << 14)
#define PF_PAD_LT       (1u << 16)      /* the triggers, past half way */
#define PF_PAD_RT       (1u << 17)
/* bits 15 and 18 .. 31: the pad's further buttons (SDL's misc / paddle / touchpad buttons 15 ..) */

/* the defaults of the settings (RAVENLOFT.INI: pad-deadzone, pad-forward, pad-turn, pad-strafe, pad-attack; lane 6.J:
   pad-interact, pad-prev, pad-next, pad-member1 .. pad-member4, pad-step-delay, pad-step-repeat, pad-hold; lane 6.K:
   pad-use, pad-left-hand, pad-right-hand, pad-pause; lane 6.L: pad-cast; lane 6.N: pad-inventory, pad-sheet,
   pad-sheet-all, pad-doll-order; lane 6.O: pad-menu; lane 6.Q: pad-marker; lane 6.R: pad-aim) */
#define PF_PAD_DEADZONE 8000            /* raw units of an axis */
#define PF_PAD_FORWARD  120             /* the game's forward speed at full deflection (the mouse look's units) */
#define PF_PAD_TURN     160             /* the turn speed (160: 10 degrees a step) */
#define PF_PAD_STRAFE   160             /* the sidestep speed (the keypad's limit) */
#define PF_PAD_ATTACK   PF_PAD_X        /* the owner's choice (2026-12-11): the west face button */
#define PF_PAD_INTERACT PF_PAD_A        /* lane 6.J (docs/gamepad.md 6): interact and pick up */
#define PF_PAD_PREV     PF_PAD_LB       /* the interact focus one to the left */
#define PF_PAD_NEXT     PF_PAD_RB       /* ... one to the right */
#define PF_PAD_MEMBER1  PF_PAD_LEFT     /* the four members in every chooser (the owner's mapping): member 1 left, */
#define PF_PAD_MEMBER2  PF_PAD_UP       /* 2 up, */
#define PF_PAD_MEMBER3  PF_PAD_DOWN     /* 3 down, */
#define PF_PAD_MEMBER4  PF_PAD_RIGHT    /* 4 right */
#define PF_PAD_STEP_DELAY  5            /* step movement, a stick held: the first repeat after 5 world steps (0: none) - the
                                           keyboard's typematic delay (0.5 s) rounded to world steps of 9.1 a second */
#define PF_PAD_STEP_REPEAT 1            /* then one move every world step: what a held key does (one move per step) */
#define PF_PAD_HOLD     4               /* the interact button held 4 world steps (0.44 s): "hold" */
#define PF_PAD_USE      PF_PAD_RS       /* lane 6.K (docs/gamepad.md 5): use - tap: the one usable item held, hold: Items wheel;
                                           the right stick pressed (the owner, 2026-12-23: the thumb that holds it points in the
                                           wheel; Y could not be held while the right stick pointed) */
#define PF_PAD_LHAND    PF_PAD_LT       /* with the Weapons wheel open: the pointed weapon into the left hand */
#define PF_PAD_RHAND    PF_PAD_RT       /* ... into the right hand */
#define PF_PAD_PAUSE    1               /* the world stops while a wheel or a chooser is open (0: it runs) */
#define PF_PAD_CAST     PF_PAD_B        /* lane 6.L (docs/gamepad.md 5.3): cast - tap: the last cast again, hold: Spells wheel */
#define PF_PAD_INVENTORY PF_PAD_BACK    /* lane 6.N (docs/gamepad.md 7): the inventory screen - open, leave */
#define PF_PAD_SHEET    PF_PAD_Y        /* the character sheet or the pack, the highlighted member (Y since use took R3) */
#define PF_PAD_SHEET_ALL PF_PAD_LS      /* ... all members */
#define PF_PAD_DOLL_ORDER 0             /* the paper doll's highlight: 0 the nearest slot in the pushed direction, 1 a fixed order */
#define PF_PAD_MENU     PF_PAD_START    /* lane 6.O (docs/gamepad.md 2, 9): the menu bar in the 3D view; on the game's screens
                                           the key Enter of a text entry, the skip of a film (include/engpad.h) */
#define PF_PAD_MARKER   0               /* lane 6.Q (docs/gamepad.md 6): the interact focus's marker in the 3D view - 0 never
                                           drawn (the owner's choice: it gave secret buttons away), 1 drawn */
#define PF_PAD_AIM      28              /* lane 6.R (docs/gamepad.md 6): A acts on a switch or a door only when it is aimed at -
                                           its hit area within this many picture columns of the 3D view's middle (0 .. 128) */

struct pf_pad {
    int present;                        /* 0: no pad connected (everything below 0) */
    int axis[PF_PAD_AXES];              /* -PF_PAD_ONE .. PF_PAD_ONE, the triggers 0 .. PF_PAD_ONE; 0 inside the dead zone */
    unsigned buttons;                   /* PF_PAD_* */
    int forward, turn, strafe;          /* the user's settings: the speeds at full deflection */
    unsigned attack;                    /* the user's setting: the buttons that attack (a mask of PF_PAD_*) */
    /* lane 6.J: the user's further settings (0 in a reader that sets none: no button bound, no repeat) */
    unsigned interact, prev, next;      /* the buttons of interact, focus left, focus right (masks) */
    unsigned member[4];                 /* the buttons that choose member 1 .. 4 */
    int step_delay, step_repeat;        /* step movement's repeat of a held stick, in world steps (delay 0: none) */
    int hold;                           /* world steps the interact button is held for "hold" */
    /* lane 6.K: the wheels (0 in a reader that sets none: no button bound, the world runs) */
    unsigned use, lhand, rhand;         /* the buttons of use, left hand, right hand (masks) */
    int pause;                          /* 1: the world stops while a wheel or a chooser is open */
    /* lane 6.L: Cast (0 in a reader that sets none: no button bound) */
    unsigned cast;                      /* the buttons of cast (a mask) */
    /* lane 6.N: the inventory screen (0 in a reader that sets none: no button bound, the nearest slot) */
    unsigned inventory, sheet, sheet_all;   /* the buttons of the inventory, the sheet (this member), the sheet (all) */
    int doll_order;                     /* 1: up / down step through the paper doll's slots in a fixed order */
    /* lane 6.O: the menu bar (0 in a reader that sets none: Start) */
    unsigned menu;                      /* the buttons of the menu bar (a mask) */
    /* lane 6.Q: the focus marker (0 in a reader that sets none: not drawn) */
    int marker;                         /* 1: the interact focus is marked in the 3D view */
    /* lane 6.R: the aim of switches and doors (0 in a reader that sets none: the middle columns only) */
    int aim;                            /* picture columns either side of the 3D view's two middle ones */
};

/* the platform's reader: fills *pad, returns pad->present; 0 (no function) on a platform without pads */
extern int (*pf_pad_read)(struct pf_pad *pad);

/* one axis: a raw value (-32768 .. 32767) to -PF_PAD_ONE .. PF_PAD_ONE - 0 inside the dead zone (|raw| <= deadzone),
   from its edge linear to the full value at the raw maximum (no jump at the edge), the sign kept (pure) */
static inline int pf_pad_shape(int raw, int deadzone)
{
    int a = raw < 0 ? -raw : raw, v;
    if (deadzone < 0) deadzone = 0;
    if (deadzone > PF_PAD_RAW_MAX - 1) deadzone = PF_PAD_RAW_MAX - 1;
    if (a > PF_PAD_RAW_MAX) a = PF_PAD_RAW_MAX;             /* -32768 counts as -32767: both ends saturate */
    if (a <= deadzone) return 0;
    v = (a - deadzone) * PF_PAD_ONE / (PF_PAD_RAW_MAX - deadzone);   /* at most 32767 * 1024: int (no long: PORT_LONG32) */
    if (v < 1) v = 1;                                       /* out of the dead zone is never 0 */
    return raw < 0 ? -v : v;
}

/* the pad's raw state (axes in the order of PF_PAD_LX .., buttons as bits) to the state the game reads (pure): every
   axis shaped with the dead zone, the triggers also as the buttons PF_PAD_LT / PF_PAD_RT past half way */
static inline void pf_pad_from_raw(struct pf_pad *pad, const int raw[PF_PAD_AXES], unsigned buttons, int deadzone)
{
    int k;
    pad->present = 1;
    for (k = 0; k < PF_PAD_AXES; k++) pad->axis[k] = pf_pad_shape(raw[k], deadzone);
    if (pad->axis[PF_PAD_LTRIG] < 0) pad->axis[PF_PAD_LTRIG] = 0;
    if (pad->axis[PF_PAD_RTRIG] < 0) pad->axis[PF_PAD_RTRIG] = 0;
    buttons &= ~(PF_PAD_LT | PF_PAD_RT);
    if (pad->axis[PF_PAD_LTRIG] >= PF_PAD_ONE / 2) buttons |= PF_PAD_LT;
    if (pad->axis[PF_PAD_RTRIG] >= PF_PAD_ONE / 2) buttons |= PF_PAD_RT;
    pad->buttons = buttons;
}

#endif
