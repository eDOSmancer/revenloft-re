#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
char g_fcb_wildcard[48];
struct LSP *g_spellbook_rows[6];
void *g_ui_saved_strips[10];
unsigned char g_ui_colour_map[256];
char g_save_path[160];
char g_copy_dir_mask[160];
char g_copy_src_path[160];
char g_copy_dst_path[160];
char g_save_name_edit[80];
/* BSS end */
/* Module: spellbook_fit_mage_slots, spellbook_fit_priest_slots, spellbook_init_cleric, spellbook_init_paladin, ui_msg_box_wait, rest_area_enclosed, rest_blocked,
   rest_wandering_monster, rest_count_unlearned, rest_cast_cure, rest_party, spell_caster_slot, spellbook_draw_list, spellbook_leave_palette,
   spellbook_adjust_count, spellbook_palette_peek, spellbook_palette_dim, spellbook_menu, spellbook_slots_for_level, spellbook_screen_priest, spellbook_screen_mage,
   options_save, options_load, options_draw, options_draw_background, options_drag_click_speed, options_drag_palette, options_drag_distancing,
   options_screen, save_write, save_update_fixture_flag, save_list_slots, save_free_slot_images, save_draw_slot_screen, save_delete_dir_files,
   save_copy_dir, save_edit_slot_name, save_quick_save, save_quick_load, save_read, save_screen_save, save_screen_load,
   ui_confirm_dialogue, ui_msg_panel, game_menu
   Module file (tools/modfile.py, round 23): not a verified module; the build splices the functions that match here.
   (no function of this module is layout-only any more) */
/* ---- from src/CODE2/wip/f13a78.c */
extern void spellbook_slots_for_level(int mode, int i, int row, unsigned char *tbl); /* module prototype */
/* Round 18: MATCH in module 0x13a78, written like its matched priest twin spellbook_fit_priest_slots: `row--;` as a statement and the declarations hi, k, lo, lev (the frame slots follow), and the low-nibble clamp as `lo + e.lo > cap`. Earlier: NEAR MISS 395/395, slots only: every instruction matches (nibble bitfield, record index inline in every access); only the frame slots of the compiler temporaries differ (orig lev*4 0x14, i*0x248 0xc, its +10 copy 0x1c, lo 0x10, hi 4; here 0x20, 0x1c, 0x14, 8, 0xc). Declaration orders (24), init orders, row pointers/offsets and byte arithmetic tried */
/* spellbook_fit_mage_slots @ 00013a78: after a level change, clamp the memorised (low nibble) and prepared (high nibble) spell counts of member i to the slots of the new table row */
/* struct spell_cell: struct spell_cell (records.h) */

#include "chars.h"
#define g_member0_mage_spells ((struct spell_cell *)((char *)&g_party + 106)) /* STANDIN: view, g_party + 0x6a */
extern unsigned char g_mage_slots[], g_spell_slots[]; extern int g_mage_spells_per_level[]; 
void spellbook_fit_mage_slots(int i, int row)
{
    int hi; int k; int lo; int lev;
    row--;
    spellbook_slots_for_level(1, i, row, g_mage_slots);
    for (lev = 0; lev < 8; lev++) {
        lo = 0;
        hi = 0;
        for (k = 0; k < g_mage_spells_per_level[lev]; k++) {
            if (g_member0_mage_spells[i * 0x248 + lev * 10 + k].memorised == 0xf) continue;
            if (lo + g_member0_mage_spells[i * 0x248 + lev * 10 + k].memorised > g_spell_slots[lev]) g_member0_mage_spells[i * 0x248 + lev * 10 + k].memorised = g_spell_slots[lev] - lo;
            lo += g_member0_mage_spells[i * 0x248 + lev * 10 + k].memorised;
            if (g_member0_mage_spells[i * 0x248 + lev * 10 + k].left > g_member0_mage_spells[i * 0x248 + lev * 10 + k].memorised) g_member0_mage_spells[i * 0x248 + lev * 10 + k].left = g_member0_mage_spells[i * 0x248 + lev * 10 + k].memorised;
            if (hi + g_member0_mage_spells[i * 0x248 + lev * 10 + k].left > g_spell_slots[lev]) g_member0_mage_spells[i * 0x248 + lev * 10 + k].left = g_spell_slots[lev] - hi;
            hi += g_member0_mage_spells[i * 0x248 + lev * 10 + k].left;
        }
    }
}

/* ---- from src/CODE2/wip/f13c04.c */
extern void spellbook_slots_for_level(int mode, int i, int row, unsigned char *tbl); /* module prototype */
#define g_member0_class0 (*(signed char *)((char *)&g_party + 21)) /* STANDIN: view, g_party + 0x15 */
/* the module declaration (seen through a cast view below) */ 
#define M000718f5_h2 ((signed char *)&g_member0_class0)
/* Round 18: MATCH in module 0x13a78: the low-nibble clamp is written like the high one, `lo + e.lo > cap` (the sum is the left operand, so it is evaluated into ebp first and compared against the cap: cmp cap, sum; jae). Earlier: NEAR MISS 477/479: the prelude matches (if/else of two spellbook_slots_for_level calls, nibble bitfields for the two entries, the else-copy merged by the compiler); the clamp loop has the same temp-slot difference as wip/f13a78 (twin function, also tried together in one file) */
/* [2026-11-09: declaration order from an automatic sweep, 113 diff lines with -3s -oimelr -oe -s -w0] */
/* spellbook_fit_priest_slots @ 00013c04: priest twin of spellbook_fit_mage_slots: rebuild the slot row, reset the first two spell entries for clerics, then clamp the memorised (low) and prepared (high) nibbles */
/* struct spell_cell: struct spell_cell */

#define g_member0_priest_spells ((struct spell_cell *)((char *)&g_party + 186)) /* STANDIN: view, g_party + 0xba */
extern unsigned char g_paladin_slots[], g_cleric_slots[], g_spell_slots[]; extern int g_mage_spells_per_level[]; 
void spellbook_fit_priest_slots(int i, int row)
{
    int hi; int k; int lo; int lev;
    row--;
    if (M000718f5_h2[i * 0x248] == 1) spellbook_slots_for_level(0, i, row, g_paladin_slots);
    else spellbook_slots_for_level(0, i, row, g_cleric_slots);
    if (M000718f5_h2[i * 0x248] == 1) {
        g_member0_priest_spells[i * 0x248 + 7].memorised = 1;
        g_member0_priest_spells[i * 0x248 + 7].left = 1;
        if (row < 3) {
            g_member0_priest_spells[i * 0x248 + 8].memorised = 0xf;
            g_member0_priest_spells[i * 0x248 + 8].left = 0xf;
        } else {
                g_member0_priest_spells[i * 0x248 + 8].memorised = 1;
            g_member0_priest_spells[i * 0x248 + 8].left = 1;
        }
    } else {
        g_member0_priest_spells[i * 0x248 + 8].memorised = 1;
        g_member0_priest_spells[i * 0x248 + 8].left = 1;
    }
    for (lev = 0; lev < 8; lev++) {
        lo = 0;
        hi = 0;
        for (k = 0; k < g_mage_spells_per_level[lev]; k++) {
            if (g_member0_priest_spells[i * 0x248 + lev * 10 + k].memorised == 0xf) continue;
            if (lo + g_member0_priest_spells[i * 0x248 + lev * 10 + k].memorised > g_spell_slots[lev]) g_member0_priest_spells[i * 0x248 + lev * 10 + k].memorised = g_spell_slots[lev] - lo;
            lo += g_member0_priest_spells[i * 0x248 + lev * 10 + k].memorised;
            if (g_member0_priest_spells[i * 0x248 + lev * 10 + k].left > g_member0_priest_spells[i * 0x248 + lev * 10 + k].memorised) g_member0_priest_spells[i * 0x248 + lev * 10 + k].left = g_member0_priest_spells[i * 0x248 + lev * 10 + k].memorised;
            if (hi + g_member0_priest_spells[i * 0x248 + lev * 10 + k].left > g_spell_slots[lev]) g_member0_priest_spells[i * 0x248 + lev * 10 + k].left = g_spell_slots[lev] - hi;
            hi += g_member0_priest_spells[i * 0x248 + lev * 10 + k].left;
        }
    }
}

#undef M000718f5_h2
/* ---- from src/CODE2/f13de4.c */
#define NB T2_NB
#define M000718e0_iO ((struct party_member *)&g_party)
/* spellbook_init_cleric @ 00013de4: reset the priest spell book of party member i for class level lvl */
#pragma pack(1)
/* struct spell_cell: struct spell_cell (records.h) */
/* struct party_member: struct party_member (records.h) */
#pragma pack()
 extern unsigned char g_cleric_slots[]; extern int g_priest_spells_per_level[8];
void spellbook_init_cleric(int i, int lvl)
{
    int k, j;
    lvl--;
    M000718e0_iO[i].priest_spell[0][8].memorised = 1;
    M000718e0_iO[i].priest_spell[0][8].left = 1;
    for (k = 0; k < 8; k++) {
        if (g_cleric_slots[lvl * 8 + k]) {
            for (j = 0; j < g_priest_spells_per_level[k]; j++) {
                if (M000718e0_iO[i].priest_spell[k][j].memorised == 0xf) {
                    M000718e0_iO[i].priest_spell[k][j].memorised = 0;
                    M000718e0_iO[i].priest_spell[k][j].left = 0;
                }
            }
        } else {
            for (j = 0; j < g_priest_spells_per_level[k]; j++) {
                if (M000718e0_iO[i].priest_spell[k][j].memorised != 0xf) {
                    M000718e0_iO[i].priest_spell[k][j].memorised = 0xf;
                    M000718e0_iO[i].priest_spell[k][j].left = 0xf;
                }
            }
        }
    }
}

#undef M000718e0_iO
#undef NB
#pragma pack()
/* ---- from src/CODE2/f13ea4.c */
#define M0007199a_mo ((struct spell_cell *)g_member0_priest_spells)
/* spellbook_init_paladin @ 00013ea4: reset the memorised-spell nibbles of party member who for caster class n */
/* local N: struct spell_cell */
 extern unsigned char g_paladin_slots[]; extern int g_priest_spells_per_level[];
void spellbook_init_paladin(int who, int n)
{
    int i, j;
    n--;
    M0007199a_mo[who * 0x248 + 7].memorised = 1;
    M0007199a_mo[who * 0x248 + 7].left = 1;
    if (n >= 3) {
        M0007199a_mo[who * 0x248 + 8].memorised = 1;
        M0007199a_mo[who * 0x248 + 8].left = 1;
    }
    for (i = 0; i < 8; i++) {
        if (g_paladin_slots[n * 8 + i]) {
            for (j = 0; j < g_priest_spells_per_level[i]; j++)
                if (M0007199a_mo[who * 0x248 + i * 10 + j].memorised == 0xf) {
                    M0007199a_mo[who * 0x248 + i * 10 + j].memorised = 0;
                    M0007199a_mo[who * 0x248 + i * 10 + j].left = 0;
                }
        } else {
            for (j = 0; j < g_priest_spells_per_level[i]; j++)
                if (M0007199a_mo[who * 0x248 + i * 10 + j].memorised != 0xf) {
                    M0007199a_mo[who * 0x248 + i * 10 + j].memorised = 0xf;
                    M0007199a_mo[who * 0x248 + i * 10 + j].left = 0xf;
                }
        }
    }
}

#undef M0007199a_mo
/* ---- from src/CODE2/f13f78.c */
/* ui_msg_box_wait @ 00013f78: show a two-line message box and wait for a click or key */
extern void gfx_set_draw_page(unsigned char), ui_draw_stone_frame(int, int, int, int, int), text_draw_centred(int, int, int, char *, int), gfx_page_show(int), gfx_page_show_with_item(int, short, unsigned char);
extern int mouse_poll_buttons(void), pf_key_peek(void); extern int g_draw_page; extern short g_held_item; extern unsigned char g_held_item_flag;
void ui_msg_box_wait(char *a, char *b)
{
    gfx_set_draw_page(g_draw_page);
    ui_draw_stone_frame(g_draw_page, 0x50, 0x50, 0xf0, 0xa0);
    text_draw_centred(0xc4, 0x50, 0xa0, a, 1);
    text_draw_centred(0xce, 0x50, 0xa0, b, 1);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    while (mouse_poll_buttons());
    while (!mouse_poll_buttons() && !pf_key_peek());
    while (mouse_poll_buttons() || pf_key_peek());
    gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
    g_draw_page ^= 1;
}

/* ---- from src/CODE2/f14040.c (round 61 blind rewrite) */
/* rest_area_enclosed @ 00014040: is the party position enclosed (rays in all 360 directions) */
#include "world.h"
union FX { int v; struct { unsigned short f; short i; } s; };
struct CELL { unsigned short wall : 6, seen : 1, door : 1, rest : 8; };
#define MAPC ((struct CELL *)&g_level_map)
extern int g_party_x, g_party_y;
extern unsigned short g_level_map;
extern void move_step_vector(int *, int *, int, int);
extern unsigned short level_door_open_state(int);
extern int move_point_in_hostile(unsigned y, unsigned x, int skip);

int rest_area_enclosed(void)
{
    int a, c, step;
    union FX x, y;
    int dx, dy;

    step = 0x5000;
    for (a = 0; a < 360; a++) {
        x.v = g_party_x;
        y.v = g_party_y;
        move_step_vector(&dx, &dy, step, a);
        for (;;) {
            x.v += dx;
            y.v += dy;
            c = y.s.i * B00075618_b1.width + x.s.i;
            if (MAPC[c].wall) {
                if (!MAPC[c].door) break;
                if (level_door_open_state(c) == 0x8000) break;
            }
            if (move_point_in_hostile(y.v, x.v, -1)) return 0;
        }
    }
    return 1;
}

/* ---- from src/CODE2/wip/f14100.c */
extern int rest_area_enclosed(void); /* module prototype */
/* Round 18: MATCH in module 0x13a78: the party cell is the high word of the int positions g_party_x/g_party_y (recipe 36), and the x distance is abs(ENT_X(k) - x) (the earlier -(x - ENT_X) was a stand-in for the node-count order the high-word read gives). Earlier note: NEAR MISS 293/293, 2 instr: plain abs(ENT_Y - G) for the first distance gives the original load order (G in edx, entity in eax, sub eax,edx); the second distance should load G into eax and compute entity - G in edx then copy (sub edx,eax; mov eax,edx). 36 form combinations and split conditions tried; -(G - E) is the closest */
/* rest_blocked @ 00014100: may the party rest here? 1 when a monster is near or the spot forbids it */
#include "world.h"
int abs(int);
#pragma intrinsic(abs)
extern int mon_type_is_hostile(int);
#define g_map_cell_seen_byte (*(unsigned short *)((char *)&g_level_map + 1)) /* STANDIN: view, g_level_map + 0x1 */
#define g_monster_flags (*(int *)((char *)&g_monsters + 11)) /* STANDIN: view, g_monsters + 0xb */
#define g_monster0_type (*(unsigned short *)((char *)&g_monsters + 14)) /* STANDIN: view, g_monsters + 0xe */
#define g_monster0_cell (*(unsigned short *)((char *)&g_monsters + 12)) /* STANDIN: view, g_monsters + 0xc */
extern struct ENT g_monsters[];
#define g_monster0_row (*(short *)((char *)&g_monsters + 2)) /* STANDIN: view, g_monsters + 0x2 */
#define g_monster0_col (*(short *)((char *)&g_monsters + 6)) /* STANDIN: view, g_monsters + 0x6 */
extern int g_rest_enclosed, g_level; extern int g_party_x, g_party_y;  extern unsigned short g_level_map; 
#define ENT(sym, i) (*(&sym + 0) , 0)
#define ENT_FL(i) (*(int *)((char *)&g_monster_flags + (i) * 0x16))
#define ENT_ID(i) (*(unsigned short *)((char *)&g_monster0_type + (i) * 0x16))
#define ENT_CELL(i) (*(unsigned short *)((char *)&g_monster0_cell + (i) * 0x16))
#define ENT_Y(i) (*(short *)((char *)&g_monster0_row + (i) * 0x16))
#define ENT_X(i) (*(short *)((char *)&g_monster0_col + (i) * 0x16))
int rest_blocked(void)
{
    int k;
    g_rest_enclosed = 0;
    if (g_level == 0x1d && ((short *)&g_party_x)[1] > 0x41) return 1;
    if (g_level == 0xb && ((short *)&g_party_x)[1] >= 4 && ((short *)&g_party_x)[1] <= 7 && ((short *)&g_party_y)[1] >= 7 && ((short *)&g_party_y)[1] <= 0xb) return 0;
    if (rest_area_enclosed()) {
        g_rest_enclosed = 1;
        return 0;
    }
    for (k = 0; k < B00075618_b1.n_monsters; k++) {
        if (ENT_FL(k) & 2) continue;
        if (!mon_type_is_hostile(ENT_ID(k))) continue;
        if (*(int *)((char *)&g_level_map + ENT_CELL(k) * 2) & 0x40) return 1;
        if (abs(ENT_Y(k) - ((short *)&g_party_y)[1]) < 0xf && abs(ENT_X(k) - ((short *)&g_party_x)[1]) < 0xf && (*(int *)((char *)&g_map_cell_seen_byte + ENT_CELL(k) * 2) & 4)) return 1;
    }
    return 0;
}

#undef ENT
#undef ENT_FL
#undef ENT_ID
#undef ENT_CELL
#undef ENT_Y
#undef ENT_X
/* ---- from src/CODE2/f14228.c (round 61 blind rewrite) */
/* rest_wandering_monster @ 00014228: round 61 lane N blind rewrite */
struct ENT { union FX y, x; unsigned lo : 24, fb0 : 1, dead : 1, fb2 : 2, st : 2, fb6 : 2;
    unsigned short cell, type; short timer, hp; unsigned short w14; };
extern struct ENT g_monsters[];
extern unsigned short g_level_map;
extern int g_party_x, g_party_y;
extern short move_can_stand_at(int, int, int);

int rest_wandering_monster(void)
{
    int k, i, type, found, oy, ox;

    for (k = 0; k < 3; k++) {
        type = B00075618_b1.unk_292[k];
        for (i = 0; i < B00075618_b1.n_monsters; i++) {
            if (g_monsters[i].dead) continue;
            if (MAPC[g_monsters[i].cell].seen) continue;
            if (g_monsters[i].type != type) continue;
            found = 0;
            if (abs(g_monsters[i].x.s.i - ((short *)&g_party_x)[1]) > 10 &&
                abs(g_monsters[i].y.s.i - ((short *)&g_party_y)[1]) > 10) {
                oy = g_monsters[i].y.v;
                ox = g_monsters[i].x.v;
                g_monsters[i].x.v = g_party_x;
                g_monsters[i].y.v = g_party_y;
                g_monsters[i].y.s.i++;
                if (!move_can_stand_at(g_monsters[i].y.v, g_monsters[i].x.v, i)) {
                    g_monsters[i].y.v = g_party_y;
                    g_monsters[i].y.s.i--;
                    if (!move_can_stand_at(g_monsters[i].y.v, g_monsters[i].x.v, i)) {
                        g_monsters[i].x.v = g_party_y;
                        g_monsters[i].x.s.i--;
                        if (!move_can_stand_at(g_monsters[i].y.v, g_monsters[i].x.v, i)) {
                            g_monsters[i].x.v = g_party_y;
                            g_monsters[i].x.s.i++;
                            if (!move_can_stand_at(g_monsters[i].y.v, g_monsters[i].x.v, i)) {
                                g_monsters[i].x.v = ox;
                                g_monsters[i].y.v = oy;
                            } else found = 1;
                        } else found = 1;
                    } else found = 1;
                } else found = 1;
            }
            if (found) {
                g_monsters[i].st = 1;
                return 1;
            }
        }
    }
    return 0;
}

/* ---- from src/CODE2/f143f4.c */
extern int spell_caster_slot(int mode, int i); /* module prototype */
#define NB T8_NB
#define M000718e0_iO ((struct party_member *)&g_party)
/* rest_count_unlearned @ 000143f4: count the spells still to be memorised (priest -> *pm, mage -> *pp) */
#pragma pack(1)
/* struct spell_cell: struct spell_cell (records.h) */
/* struct party_member: struct party_member */
#pragma pack()


void rest_count_unlearned(int i, int *pm, int *pp)
{
    int m, p, lvl, j; struct party_member *c;
    m = spell_caster_slot(0, i);
    p = spell_caster_slot(1, i);
    c = &M000718e0_iO[i];
    for (lvl = 0; lvl < 8; lvl++) {
        for (j = 0; j < 10; j++) {
            if (p != 0 && c->mage_spell[lvl][j].memorised != 0xf && c->mage_spell[lvl][j].memorised != c->mage_spell[lvl][j].left && c->mage_spell[lvl][j].left < c->mage_spell[lvl][j].memorised) *pp -= c->mage_spell[lvl][j].memorised - c->mage_spell[lvl][j].left;
            if (m != 0 && c->priest_spell[lvl][j].memorised != 0xf && c->priest_spell[lvl][j].memorised != c->priest_spell[lvl][j].left && c->priest_spell[lvl][j].left < c->priest_spell[lvl][j].memorised) (*pm)--;
        }
    }
}

#undef M000718e0_iO
#undef NB
#pragma pack()
/* ---- from src/CODE2/f144d0.c */
#define M0007199a_mo ((struct spell_cell *)g_member0_priest_spells)
/* rest_cast_cure @ 000144d0: memorise spells from a slot: each resting priest/mage learns while charges remain */
/* local SLOT: struct spell_cell */
extern void spell_apply_cure(int, int, int), hud_draw_party_panels(int);
#define g_member0_flags (g_party[0].status)
   extern unsigned char g_portrait_dirty;
int rest_cast_cure(int a, int b, int c, int d, int *e, int *f, int g)
{
    int r, k, idx, t;
    t = a * 0x248;
    idx = c + (b * 10 + t);
    if (M0007199a_mo[idx].memorised == 0xf) return 0;
    {
        if (!M0007199a_mo[idx].left) return 0;
        r = 0;
        for (k = 0; k < 4; k++) {
            if (!(*(unsigned short *)((char *)&g_member0_flags + k * 0x248) & 0xc000) && g_party[k].hp != g_party[k].hp_max) {
                while (M0007199a_mo[idx].left && g_party[k].hp < g_party[k].hp_max) {
                    spell_apply_cure(d, k, a);
                    (&g_portrait_dirty)[k] = 1;
                    hud_draw_party_panels(1);
                    M0007199a_mo[idx].left--;
                    if (d != 0x57 && *e == 0) {
                        r = 1;
                        *e = g + 0xf0;
                    }
                }
                if (g_party[k].hp == g_party[k].hp_max) (*f)--;
            }
        }
    }
    return r;
}

#undef M0007199a_mo
/* ---- r62ab f1461c */
/* rest_party: MATCH (round 72 lane FD, build/var/r72fd; flags -3s -ox -oe -oa -ot -j -w0, 2749 bytes, nothing forced).
   The instruction stream was the original's since round 66 (lane BB; pass-1 register ties right since `--hurt` in the
   hp == 1 branch); what stayed open through rounds 66-71 was the frame-slot handout: 31 slots handed out in the order of
   AssignOtherLocals' SortList(Names[N_TEMP], TempAllocBefore), an unstable shell sort on SIZE over the 429-entry temp list
   (gaps 214/108/54/28/14/8/4/3/1), so every small entry anywhere in the list can throw a 4-byte temp forward by one gap.
   Target handout: t113 t104 t95 t56 (loop-1 nibble spill bytes), t420 priest-learn row end, t427 mage lvl*10 IV, t424 priest
   k*4 IV, t416 priest spell IV (0x92), t283 priest name, t421 priest &DAT[k] IV, t430 mage bound n*10, t413 priest row ptr,
   t336 mage name, t431 mage &DAT[k] IV, lvl hurt mg pr, t388 loop-1 k*4 IV, t any heal done toldp toldd, t434 mage k*4 IV,
   t385 loop-1 &DAT[k] IV, t384 loop-1 row ptr, t330 mage k*4 copy, tm, mt.
   What decides it (lane FA's list model, build/var/r71fa cmod.py, verified against the real 10.0a):
   - head of the list (254 entries): declaration order of the memory scalars (relabelled onto the handout ranks, lane BL) and
     the code-neutral spellings marked STANDIN below (lanes BB / BO);
   - tail (175 CONST_TEMPs): sorted four times by RoughSortTemps (savings, ties scrambled by the shell sort).  Its input
     order is the creation order of the function's constant names: ConstToTemp walks Names[N_CONSTANT], so in every loop the
     constant temps take their ids in reverse first-appearance order of the constants.  The dead stores `o = C;` at function
     entry create the names in a chosen order (no code, no list entry, n stays 429).
   Last step (lane FD): with FA's prologue 3 of 31 positions were wrong (t416 ahead of t427 / t424: both jumped +8 at the
   gap-8 pass).  The exhaustive single-move neighbourhood of that creation order (2625 relocations / transpositions through
   the exact model, round-1 global-bit set unchanged) has exactly one solution: 0x5a0 and 0x78 exchanged.
   Pitfall: a prologue constant must be spelled with the signedness of its natural use (`o = -65536;` creates a second name
   next to the unsigned 0xffff0000 of the mask test and moves nothing).
   History of the search (levers that are inert or change code, models, 1536 lever combinations): docs/MODULES.md rounds
   62-71; lane notes build/var/r66bb, r67bl, r68bo, r71bv, r71fa, r72fd/NOTES.md. */
#include <stdio.h>
#include <string.h>
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)
#define g_portrait_dirty ((unsigned char *)&g_portrait_dirty)
int rand(void);
extern int rest_blocked(void), member_has_class(int, int), ui_confirm_dialogue(char *msg), rest_wandering_monster(void), pf_key_peek(void), pf_key_get(void);
extern void hud_msg_post(char *), hud_msg_draw(void), sky_hourly_update(void), party_expire_effects(void), combat_damage_member(int, int);
extern void clock_set(int t), spellpanel_build_list(int, int), res_string_get(char *, int);
extern char g_text_buf[], *g_rest_too_many_monsters, *g_rest_heal_prompt, *g_rest_poisoned_prompt, *g_rest_diseased_prompt, *g_rest_learned_fmt, *g_rest_hours_fmt, *g_rest_minutes_fmt;
extern int g_game_clock, g_time_of_day, g_spellpanel_member, g_spellpanel_member_1;
extern unsigned char g_spellpanel_open, g_spellpanel_open_1;
void rest_party(void)
{
    int s;
    int toldp;
    int lvl;
    int hurt;
    int mg;
    int pr;
    int tm[4];
    int t;
    int toldd;
    int any;
    int k;
    int heal;
    int j;
    int n;
    int mt[4];
    int done;
    struct party_member *c; /* STANDIN: declaration order s toldp lvl hurt mg pr tm t toldd any k heal j n mt done c (frame-slot sort input: the memory scalars relabelled onto the handout ranks, code unchanged) */
    int o; /* STANDIN: dead stores below create the function's constant names in this order (ConstToTemp walks Names[N_CONSTANT]; the per-loop CONST_TEMP ids, the rough-sort tie order of the constant temps and through it the frame-slot shell sort follow it); no code */
    o = 0x1e0; o = 0x800; o = 0xa; o = -1; o = 0x42; o = 0; o = 0x6e; o = 0x50; o = 0x920; o = 0x438; o = 0x248; o = 0x1000; o = 0xff; o = 0x92; o = 0x5a0; o = 0x8000; o = 0xc000; o = 0xf; o = 0x78; o = -241; o = 0xef; o = 0x64; o = 0x11; o = 0x1b; o = 2; o = -256; /* STANDIN: constant-name creation order (see o) */
    done = 0;
    if (rest_blocked()) {
        strcpy(g_text_buf, g_rest_too_many_monsters);
        hud_msg_post(g_text_buf);
        hud_msg_draw();
        return;
    }
    pr = mg = hurt = 0;
    memset(tm, 0, sizeof(tm));
    for (k = 0; k < 4; k++) {
        if (M000718e0_iO[k].status & 0x1000) {
            g_portrait_dirty[k] = 1;
            ((unsigned char *)&M000718e0_iO[k].status)[1] &= 0xef; /* STANDIN: byte view (constant temp EF of size 1 instead of FFFFEFFF of size 2) */
        }
    }
    toldp = toldd = 0; /* STANDIN: toldd's store first ([esp+0x30] before [esp+0x34]) */
    for (k = 0; k < 4; k -= -1) { /* STANDIN: SUB -1 instead of k++ (constant temp -1 in loop 1 and its chain) */
        c = &M000718e0_iO[k];
        if (!(c->status & 0xc000) && c->hp != c->hp_max) hurt++;
        if (c->hp == c->hp_max && (c->status & 0xc00)) hurt++;
        if (!(c->status & 0xc000)) {
            for (lvl = 0; lvl < 8; lvl++) {
                for (j = 0; j < 10; j++) {
                    if (c->caster & 2) {
                        if (c->mage_spell[lvl][j].memorised != 0xf && c->mage_spell[lvl][j].memorised != c->mage_spell[lvl][j].left) {
                            if (c->mage_spell[lvl][j].left > c->mage_spell[lvl][j].memorised) c->mage_spell[lvl][j].left = c->mage_spell[lvl][j].memorised;
                            else mg += c->mage_spell[lvl][j].memorised - c->mage_spell[lvl][j].left;
                        }
                    }
                    if (c->caster & 5) {
                        if (c->priest_spell[lvl][j].memorised != 0xf && c->priest_spell[lvl][j].memorised != c->priest_spell[lvl][j].left) {
                            if (c->priest_spell[lvl][j].left > c->priest_spell[lvl][j].memorised) c->priest_spell[lvl][j].left = c->priest_spell[lvl][j].memorised;
                            else tm[k] = 720;
                        }
                    }
                }
            }
        }
        if (tm[k]) pr++;
    }
    g_portrait_dirty[0] = 1;
    g_portrait_dirty[1] = 1;
    g_portrait_dirty[2] = 1;
    g_portrait_dirty[3] = 1;
    any = pr | mg;
    t = 0;
    mt[0] = 0;
    mt[1] = 0;
    mt[2] = 0;
    mt[3] = 0;
    if (hurt) {
        for (k = 0; k < 4; k++) {
            if (!(M000718e0_iO[k].status & 0xc000)) {
                if (spell_caster_slot(0, k) >= 0) {
                    if ((M000718e0_iO[k].priest_spell[0][1].memorised != 0xf && M000718e0_iO[k].priest_spell[0][1].memorised)
                        || (M000718e0_iO[k].priest_spell[3][0].memorised != 0xf && M000718e0_iO[k].priest_spell[0][1].memorised)
                        || (M000718e0_iO[k].priest_spell[4][0].memorised != 0xf && M000718e0_iO[k].priest_spell[0][1].memorised)
                        || (M000718e0_iO[k].priest_spell[5][0].memorised != 0xf && M000718e0_iO[k].priest_spell[0][1].memorised)) {
                        heal = ui_confirm_dialogue(g_rest_heal_prompt);
                        break;
                    }
                } else if (member_has_class(k, 1)) {
                    heal = ui_confirm_dialogue(g_rest_heal_prompt);
                    break;
                }
            }
        }
    }
    do {
        if (!hurt && !mg && !pr) break;
        for (j = 0; j < 10; j++) {
            t++;
            g_game_clock += 0x438;
            g_time_of_day += 0x445;
            sky_hourly_update();
            if (!(g_time_of_day & 0xffff0000)) {
                for (k = 0; k < 4; k++) {
                    if (!(M000718e0_iO[k].status & 0xc000)) {
                        if (M000718e0_iO[k].cls[0] == 1) {
                            M000718e0_iO[k].priest_spell[0][7].memorised = 1;
                            M000718e0_iO[k].priest_spell[0][7].left = 1;
                        }
                        if (spell_caster_slot(0, k) >= 0) {
                            M000718e0_iO[k].priest_spell[0][8].memorised = 1;
                            M000718e0_iO[k].priest_spell[0][8].left = 1;
                        }
                    }
                }
            }
        }
        if (t >= 0x1e0) done = 1;
        party_expire_effects();
        if (B00075618_b1.sky_set != 0xff && (int)((unsigned)(rand() * 100) / 0x8000) > 0x5f && rest_wandering_monster()) { /* STANDIN: divide instead of >> 15 (constant 0x8000 in the do loop) */
            clock_set(g_game_clock);
            return;
        }
        for (k = 0; k < 4; k++) {
            if (M000718e0_iO[k].status < 0x4000) {
                if (M000718e0_iO[k].status & 0x800) {
                    if (M000718e0_iO[k].hp == 1) {
                        --hurt; /* STANDIN: pre-decrement: changes the constant temps (-1); gives the pass-1 ties t269<t288 / t286<t413 unforced */
                        rest_count_unlearned(k, &pr, &mg);
                    }
                    combat_damage_member(k, 1);
                    g_portrait_dirty[k] = 1;
                    if (toldp == 0) {
                        toldp = 1;
                        if (!ui_confirm_dialogue(g_rest_poisoned_prompt)) {
                            clock_set(g_game_clock);
                            return;
                        }
                    }
                }
                if (M000718e0_iO[k].status & 0x400) {
                    if (M000718e0_iO[k].hp <= 3) {
                        hurt--;
                        rest_count_unlearned(k, &pr, &mg);
                    }
                    combat_damage_member(k, 3);
                    g_portrait_dirty[k] = 1;
                    if (toldd == 0) {
                        toldd = 1;
                        if (!ui_confirm_dialogue(g_rest_diseased_prompt)) {
                            clock_set(g_game_clock);
                            return;
                        }
                    }
                }
            }
        }
        if (heal) {
            for (k = 0; k < 4; k++) {
                if (!(M000718e0_iO[k].status & 0xc000)) {
                    if (spell_caster_slot(0, k) >= 0) {
                        pr += rest_cast_cure(k, 0, 1, 0x51, &tm[k], &hurt, t);
                        pr += rest_cast_cure(k, 3, 0, 0x6e, &tm[k], &hurt, t);
                        pr += rest_cast_cure(k, 4, 0, 0x78, &tm[k], &hurt, t);
                    }
                    if (member_has_class(k, 1)) rest_cast_cure(k, 0, 7, 0x57, 0, &hurt, t);
                }
            }
        }
        if (t % 60 == 0) {
            for (k = 0; k < 4; k++) {
                if (!(M000718e0_iO[k].status & 0x8000) && M000718e0_iO[k].cls[0] == 1) {
                    M000718e0_iO[k].priest_spell[0][7].memorised = 1;
                    M000718e0_iO[k].priest_spell[0][7].left = 1;
                }
            }
        }
        if (hurt && t % 1440 == 0) {
            for (k = 0; k < 4; k++) {
                c = &M000718e0_iO[k];
                if (!(c->status & 0xc000) && c->hp != c->hp_max) {
                    c->hp += 3;
                    if (c->hp >= c->hp_max) {
                        c->hp = c->hp_max;
                        hurt--;
                    }
                    g_portrait_dirty[k] = 1;
                }
            }
        }
        hud_draw_party_panels(1);
        if (done) {
            if (pr) {
                for (k = 0; k < 4; k++) {
                    c = &M000718e0_iO[k];
                    if (!(c->status & 0xc000) && (c->caster & 5) && tm[k] && t > tm[k]) {
                        pr--;
                        tm[k] = 0;
                        for (lvl = 0; lvl < 8; lvl++) {
                            for (j = 0; j < 10; j++) {
                                if (c->priest_spell[lvl][j].memorised != 0xf && c->priest_spell[lvl][j].left != c->priest_spell[lvl][j].memorised) {
                                    c->priest_spell[lvl][j].left = c->priest_spell[lvl][j].memorised;
                                    sprintf(g_text_buf, g_rest_learned_fmt, M000718e0_iO[k].name); /* STANDIN: name through its own hoisted slot ([esp+0x70]), tm/mt slots and ESI/EBP of the priest-learn loop */
                                    res_string_get(g_text_buf + strlen(g_text_buf), lvl * 10 + 0x92 + j);
                                    hud_msg_post(g_text_buf);
                                    hud_msg_draw();
                                }
                            }
                        }
                    }
                }
            }
            if (mg) {
                for (k = 0; k < 4; k++) {
                    c = &M000718e0_iO[k];
                    if (!(c->status & 0xc000) && (c->caster & 2)) {
                        n = (t - mt[k]) / 10;
                        for (lvl = 0; lvl < n && lvl < 8; lvl++) {
                            for (j = 0; j < 10; j++) {
                                if (c->mage_spell[lvl][j].memorised != 0xf && c->mage_spell[lvl][j].left != c->mage_spell[lvl][j].memorised) {
                                    c->mage_spell[lvl][j].left++;
                                    s = lvl * 10 + 0x42 + j; /* STANDIN: named spell number: add 0x42 in place in ESI before the call, mt[k] store before the call, loop-1 mage nibble dl/dh */
                                    mt[k] = t;
                                    sprintf(g_text_buf, g_rest_learned_fmt, M000718e0_iO[k].name);
                                    res_string_get(g_text_buf + strlen(g_text_buf), s);
                                    hud_msg_post(g_text_buf);
                                    hud_msg_draw();
                                    mg--;
                                    break;
                                }
                            }
                            if (j != 10) break;
                        }
                    }
                }
            }
        }
    } while (pf_key_peek() != 0x1b);
    if (pf_key_peek()) pf_key_get();
    if (any) {
        if (g_spellpanel_open) {
            g_spellpanel_open = 2;
            spellpanel_build_list(g_spellpanel_member, (unsigned char)M000718e0_iO[g_spellpanel_member].spell_level_shown);
        }
        if (g_spellpanel_open_1) {
            g_spellpanel_open_1 = 2;
            spellpanel_build_list(g_spellpanel_member_1, (unsigned char)M000718e0_iO[g_spellpanel_member_1].spell_level_shown);
        }
    }
    if (t / 60) sprintf(g_text_buf, g_rest_hours_fmt, t / 60, t % 60);
    else sprintf(g_text_buf, g_rest_minutes_fmt, t % 60);
    hud_msg_post(g_text_buf);
    hud_msg_draw();
    clock_set(g_game_clock);
}

#undef M000718e0_iO
#undef g_portrait_dirty

/* ---- from src/CODE2/f150dc.c */
/* spell_caster_slot @ 000150dc: which class slot of party member i can cast (mode 0: priest, 1: mage) */
#include "chars.h"

#define CB(i, o) (*(signed char *)(CHAR_REC(i) + (o)))
#define CW(i, o) (*(short *)(CHAR_REC(i) + (o)))
int spell_caster_slot(int mode, int i)
{
    if ((*(unsigned short *)(CHAR_REC(i) + 0x10) & 0xf240) == 0) {
        if (mode == 0) {
            if (CB(i, 0x15) == 3) return 0;
            if (CB(i, 0x16) == 3) return 1;
            if (CB(i, 0x17) == 3) return 2;
            if (CB(i, 0x15) == 1 && CW(i, 0x20) >= 9) return 0;
        } else {
            if (CB(i, 0x15) == 4) return 0;
            if (CB(i, 0x16) == 4) return 1;
            if (CB(i, 0x17) == 4) return 2;
        }
    }
    return -1;
}

#undef CB
#undef CW
/* ---- spellbook_draw_list (round 71 lane FB): the cell x is x + j * 0xc (an induction of j, as spellbook_adjust_count writes it), declarations at function level in the order m, x, n, j, lev, k, ty; stand-ins marked below. Frame slots follow the unstable ShellSort of the slot-sort input (docs: lane report r71fb) */
/* spellbook_draw_list @ 0001518c: draw the six-level spell list of member ch (portrait buttons of the party at the left, sel highlighted; per level the free points and every known spell with its count) and fade in palette pal */
struct LBOX { int x, y; };
struct LSP { signed char id, cnt; };
extern int sprintf(char *, const char *, ...);
extern void *memset(void *, int, unsigned);
extern void text_set_colour(unsigned char *), pal_fade_out(unsigned char *, int, int, int, int, int), pal_fade_in(unsigned char *, int, int, int, int, int);
extern void pal_load(unsigned char *, int, char *, char *, int), pal_blend_toward(unsigned char *, int, int, int, int, unsigned char *);
extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), gfx_draw_res(int, int, int, int, int), text_draw_centred(int, int, int, char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_clipped(int, int, char *, int, int), res_string_get(char *, int), gfx_remap_sprite(int, unsigned char *, unsigned char *);
extern void gfx_page_show_with_item(int, short, unsigned char); extern char *str_int_to_dec(int);
#pragma aux gfx_remap_sprite modify [eax ebx ecx edx esi edi];
extern struct LSP *g_spellbook_rows[6];
extern struct LBOX g_spellbook_list_pos[];
extern int g_priest_spells_per_level[1][8], g_draw_page; extern char *g_res_base_hud; /* STANDIN: one char * declaration module-wide (options_drag_palette needs a pointer-typed -oa node; an int node changes its code); the int uses cast it */
extern unsigned char g_palette[], g_ui_colour_map[256], g_cursor_shapes[], g_held_item_flag;
extern char g_text_buf[], *g_spell_level_fmt, *g_spell_max_fmt, *g_done; extern short g_held_item;
void spellbook_draw_list(int ch, int sel, int y, int pal, struct spell_cell *sk, unsigned char *mx, int nm)
{
    unsigned char c[3] = { 0, 0, 0 };
    int m;
    int h0; /* STANDIN: helper that exists only in the first RoughSortTemps input (savings 860, id between m and x): permutes the equal-savings ties there (n / j*2, ty + 2 / + 0x19 / + 0x20, the 61 group) and with them the slot-sort input; its stores are deleted by AxeDeadCode: no pass-1 node, no slot, no code */
    int x;
    int n;
    int j;
    int lev;
    int k;
    int ty;

    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < 256; k++) g_ui_colour_map[k] = k;
    g_ui_colour_map[0x1b] = 0xf1;
    g_ui_colour_map[0] = 0xf0;
    text_set_colour(g_ui_colour_map);
    gfx_draw_resource_picture(0, 0, y, 0);
    gfx_draw_resource_picture(0xc8, 0, y + 1, 0);
    for (k = 0; k < 5; k++) {
        if (k == 4 || spell_caster_slot(ch, k) >= 0) {
            gfx_draw_res(k == sel, 0, k * 0x42 + 5, (int)g_res_base_hud + 0x4a + ch, 0);
            if (k == 4) text_draw_centred((k != sel) + 1, k * 0x42 + 6, 0x30, g_done, 1);
            else text_draw_centred((k != sel) + 1, k * 0x42 + 6, 0x30, CHAR_REC(k), 1);
        }
    }
    for (lev = 0; lev < 6; lev++) {
        memset(g_spellbook_rows[lev], -1, 0x14);
        m = lev * 10;
        x = g_spellbook_list_pos[lev].x;
        ty = g_spellbook_list_pos[lev].y;
        h0 = x; h0 = lev; /* STANDIN: two depth-1 stores of the helper (+20 each for h0, x, lev in the first rough sort only) */
        sprintf(g_text_buf, g_spell_level_fmt, lev + 1);
        text_draw_centred(x + 2, ty, 0x64, g_text_buf, 1);
        sprintf(g_text_buf, g_spell_max_fmt, *(unsigned char *)((int)mx + lev)); /* STANDIN: int-class sum for mx[lev]: IncAndInit keeps the initialisation temp of the mx + lev accumulator as a 4-byte entry ahead of the SetOnCondition byte temps (12 entries between m and the first of them, list length 131) */
        text_draw_centred(x + 0xe, ty, 0x64, g_text_buf, 1);
        x += 0x2d;
        for (n = j = 0; n < g_priest_spells_per_level[ch][lev]; n++) {
            h0 = lev; h0 = ty; /* STANDIN: two depth-2 stores of the helper (+400 each for h0, lev, ty in the first rough sort only) */
            if (sk[m + n].memorised == 0xf) continue;
            text_draw_at(x + j * 0xc, ty + 2, "[-] [+]", 1);
            text_draw_at(x + j * 0xc, ty + 0x19, str_int_to_dec(sk[m + n].memorised), 1);
            res_string_get(g_text_buf, nm + lev * 10 + n);
            text_draw_clipped(x + j * 0xc, ty + 0x20, g_text_buf, 1, 0x44);
            g_spellbook_rows[lev][j].id = n;
            g_spellbook_rows[lev][j].cnt = sk[m + n].memorised;
            j++;
        }
        x = h0; ty = n; ty = lev; /* STANDIN: dead stores (x and ty are reloaded at the loop top): the read keeps h0 through InsDead, +20 each for x, ty, n, lev in the first rough sort only; deleted by AxeDeadCode */
    }
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    pal_load(g_palette, 0, (char *)pal, "COLORS.", 0x100);
    pal_blend_toward(g_palette, 0, 0xec, 6, 3, c);
    for (k = 0; k < 256; k++) g_ui_colour_map[k] = k;
    g_ui_colour_map[8] = 0xf0;
    g_ui_colour_map[0x1b] = 0xf1;
    g_ui_colour_map[0x16] = 0xf2;
    g_ui_colour_map[0x1a] = 0xf3;
    g_ui_colour_map[0x12] = 0xf4;
    g_ui_colour_map[9] = 0xf5;
    g_ui_colour_map[0x10] = 0xf6;
    g_ui_colour_map[0xb] = 0xf7;
    g_ui_colour_map[0xa] = 0xf8;
    g_ui_colour_map[0x5c] = 0xf9;
    g_ui_colour_map[0x58] = 0xfa;
    g_ui_colour_map[0x55] = 0xfb;
    g_ui_colour_map[0x53] = 0xfc;
    g_ui_colour_map[0x57] = 0xfd;
    g_ui_colour_map[0x54] = 0xfe;
    g_ui_colour_map[0x56] = 0xff;
    g_ui_colour_map[0x59] = 0xed;
    g_ui_colour_map[0xd] = 0xee;
    g_ui_colour_map[0xc] = 0xef;
    gfx_remap_sprite(0, g_ui_colour_map, g_cursor_shapes);
    gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
    g_draw_page ^= 1;
    pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
}
/* ---- from src/CODE2/f15578.c */
#define text_set_colour ((void (*)(int))text_set_colour)
#define pal_fade_out ((void (*)(unsigned char *, int, int, int, int, int))pal_fade_out)
/* spellbook_leave_palette @ 00015578: reset the palette and install the identity colour map with the UI colours (gfx_remap_sprite declared with the parameter types of the module's other declaration: with a different prototype the merge aliased it and the #pragma aux, whose name is not macro-expanded, no longer applied to this call) */
void *memset(void *, int, unsigned);
extern void gfx_remap_sprite(int, unsigned char *, unsigned char *);
extern unsigned char g_palette[], g_ui_colour_map[256], g_cursor_shapes[];
void spellbook_leave_palette(void)
{
    int k;
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    memset(g_palette, 0, 0x300);
    for (k = 0; k < 256; k++) g_ui_colour_map[k] = k;
    g_ui_colour_map[0xf0] = 8;
    g_ui_colour_map[0xf1] = 0x1b;
    g_ui_colour_map[0xf2] = 0x16;
    g_ui_colour_map[0xf3] = 0x1a;
    g_ui_colour_map[0xf4] = 0x12;
    g_ui_colour_map[0xf5] = 9;
    g_ui_colour_map[0xf6] = 0x10;
    g_ui_colour_map[0xf7] = 0xb;
    g_ui_colour_map[0xf8] = 10;
    g_ui_colour_map[0xf9] = 0x5c;
    g_ui_colour_map[0xfa] = 0x58;
    g_ui_colour_map[0xfb] = 0x55;
    g_ui_colour_map[0xfc] = 0x53;
    g_ui_colour_map[0xfd] = 0x57;
    g_ui_colour_map[0xfe] = 0x54;
    g_ui_colour_map[0xff] = 0x56;
    g_ui_colour_map[0xed] = 0x59;
    g_ui_colour_map[0xee] = 0xd;
    g_ui_colour_map[0xef] = 0xc;
    gfx_remap_sprite(0, g_ui_colour_map, g_cursor_shapes);
    for (k = 0; k < 256; k++) g_ui_colour_map[k] = k;
    text_set_colour(0);
}

#undef text_set_colour
#undef pal_fade_out
/* ---- r62ab f15698 */
/* spellbook_adjust_count @ 00015698: click on a spell row of the six-level list of member who: raise / lower the memorised count of the spell under (x, y) within the level's points, redraw its cell and store the count in base */
struct LBOX2 { int x, y; };
struct LSP2 { signed char id, cnt; };
#define g_spellbook_list_pos ((struct LBOX2 *)g_spellbook_list_pos)
#define g_spellbook_rows ((struct LSP2 **)g_spellbook_rows)
#define g_priest_spells_per_level ((int (*)[8])g_priest_spells_per_level)
extern void gfx_set_clip(int, int, int, int), gfx_draw_picture_part_clip(int, int, int, int, int); extern int res_get(int, int);
void spellbook_adjust_count(int who, int x, int y, int font, struct spell_cell *base, unsigned char *pts, int names)
{
    int j; int row; int n; int m; int lev; int d;

    for (lev = 0; lev < 6; lev++) {
        m = lev * 10;
        if (x <= g_spellbook_list_pos[lev].x + 0x2d || x >= g_spellbook_list_pos[lev].x + 0xa5) continue;
        d = 0;
        if (y >= g_spellbook_list_pos[lev].y + 2 && y <= g_spellbook_list_pos[lev].y + 9) d = -1;
        if (y >= g_spellbook_list_pos[lev].y + 0xd && y <= g_spellbook_list_pos[lev].y + 0x15) d = 1;
        if (d == 0) continue;
        row = x - (g_spellbook_list_pos[lev].x + 0x2d);
        row /= 12;
        if (g_spellbook_rows[lev][row].id == -1) continue;
        n = 0;
        for (j = 0; j < g_priest_spells_per_level[who][lev]; j++)
            if (g_spellbook_rows[lev][j].id != -1) n += g_spellbook_rows[lev][j].cnt;
        if (n + d > pts[lev]) continue;
        if (d == -1 && g_spellbook_rows[lev][row].cnt == 0) return;
        g_spellbook_rows[lev][row].cnt += d;
        x = g_spellbook_list_pos[lev].x + 0x2d + row * 12;
        y = g_spellbook_list_pos[lev].y;
        gfx_set_draw_page(g_draw_page);
        gfx_set_clip(x, y + 1, x + 0xc, y + 0x62);
        if (lev < 3) gfx_draw_picture_part_clip(x, 0, x, 0xc, res_get(font, 0));
        else gfx_draw_picture_part_clip(x, 0, x - 0xc8, 0xc, res_get(font + 1, 0));
        gfx_set_clip(0, 0, 0x18f, 0x13f);
        text_draw_at(x, y + 2, "[-] [+]", 1);
        text_draw_at(x, y + 0x19, str_int_to_dec(g_spellbook_rows[lev][row].cnt), 1);
        res_string_get(g_text_buf, names + m + g_spellbook_rows[lev][row].id);
        text_draw_clipped(x, y + 0x20, g_text_buf, 1, 0x44);
        base[m + g_spellbook_rows[lev][row].id].memorised = g_spellbook_rows[lev][row].cnt;
        gfx_page_copy_region(g_draw_page, x, y, 0xc, 0x64);
        return;
    }
}


#undef g_spellbook_list_pos
#undef g_spellbook_rows
#undef g_priest_spells_per_level

/* ---- from src/CODE2/f15984.c */
#define pal_load ((void (*)(void *, int, int, char *, int))pal_load)
/* spellbook_palette_peek @ 00015984 */
extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), gfx_page_show(int), gfx_set_palette(void *);
extern unsigned char g_spellbook_palette_bright, g_palette[]; extern int g_draw_page;
void spellbook_palette_peek(int a, int b)
{
    if (g_spellbook_palette_bright == 0) {
        g_spellbook_palette_bright = 1;
        pal_load(g_palette, 0, b, "COLORS", 0x100);
        gfx_set_draw_page(g_draw_page);
        gfx_draw_resource_picture(0, 0, a, 0);
        gfx_draw_resource_picture(0xc8, 0, a + 1, 0);
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        gfx_set_palette(g_palette);
    }
}

#undef pal_load
/* ---- from src/CODE2/f15a14.c */
#define gfx_page_show_with_item ((void (*)(int, int, int))gfx_page_show_with_item)
#define gfx_set_palette ((void (*)(unsigned char *))gfx_set_palette)
#define pal_blend_toward ((void (*)(unsigned char *, int, int, int, int, unsigned char *))pal_blend_toward)
#define pal_load ((void (*)(unsigned char *, int, int, char *, int))pal_load)
/* spellbook_palette_dim @ 00015a14: on the first call after a level load, load the level palette (COLORS block of file f), darken entries 0..235 by 6/8 and show it, then redraw the status panel and flip pages */
extern unsigned char g_spellbook_palette_bright, g_palette[], g_held_item_flag; extern short g_held_item; extern int g_draw_page;

void spellbook_palette_dim(int f)
{
    unsigned char c[3] = { 0, 0, 0 };
    if (g_spellbook_palette_bright) {
        g_spellbook_palette_bright = 0;
        pal_load(g_palette, 0, f, "COLORS", 0x100);
        pal_blend_toward(g_palette, 0, 0xec, 6, 3, c);
        gfx_set_palette(g_palette);
        gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
        g_draw_page ^= 1;
    }
}

#undef gfx_page_show_with_item
#undef gfx_set_palette
#undef pal_blend_toward
#undef pal_load
/* ---- from src/CODE2/f15aa4.c */
extern int spell_caster_slot(int mode, int i); /* module prototype */
extern void spellbook_draw_list(int ch, int sel, int y, int pal, struct spell_cell *sk, unsigned char *mx, int nm); /* module prototype */
extern void spellbook_leave_palette(void); /* module prototype */
extern void spellbook_adjust_count(int who, int x, int y, int font, struct spell_cell *base, unsigned char *pts, int names); /* module prototype */
extern void spellbook_palette_peek(int a, int b); /* module prototype */
extern void spellbook_palette_dim(int f); /* module prototype */
#define g_spellbook_rows ((void **)g_spellbook_rows)
#define spellbook_draw_list ((void (*)(int, int, int, int, int, int, int))spellbook_draw_list)
#define spellbook_adjust_count ((void (*)(int, int, int, int, int, int, int))spellbook_adjust_count)
/* spellbook_menu @ 00015aa4: run the six-entry list menu of member m until a valid entry is clicked; returns the entry (4 = cancel) */
extern void *mem_alloc(int); extern void mem_free(void *);
extern int mouse_poll_buttons(void);
 extern short g_mouse, g_mouse_col;
int spellbook_menu(int m, int cur, int a, int b, int c, int d, int e)
{
    int k, sel, y, r, x;
    for (k = 0; k < 6; k++) g_spellbook_rows[k] = mem_alloc(0x14);
    spellbook_draw_list(m, cur, a, b, c, d, e);
    for (;;) {
        if (!mouse_poll_buttons()) {
            if (g_mouse_col == 0x13f || g_mouse == 0x18f) spellbook_palette_peek(a, b);
            else spellbook_palette_dim(b);
            continue;
        }
        spellbook_palette_dim(b);
        if (g_mouse < 0xf) {
            y = g_mouse_col - 5;
            sel = y / 0x42;
            r = y % 0x42;
            if (r >= 0 && r < 0x30 && sel != cur) {
                if (sel == 4) break;
                if (spell_caster_slot(m, sel) >= 0) break;
            }
        }
        x = g_mouse;
        spellbook_adjust_count(m, x, g_mouse_col, a, c, d, e);
        while (mouse_poll_buttons()) ;
    }
    spellbook_leave_palette();
    for (k = 0; k < 6; k++) mem_free(g_spellbook_rows[k]);
    return sel;
}

#undef g_spellbook_rows
#undef spellbook_draw_list
#undef spellbook_adjust_count
/* ---- from src/CODE2/f15bdc.c */
/* spellbook_slots_for_level @ 00015bdc: build the spell-slot table for a character */
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
extern unsigned char g_spell_slots[8], g_cleric_slots[], g_priest_bonus_by_wis[], g_mage_max_level_by_int[];
void spellbook_slots_for_level(int mode, int i, int row, unsigned char *tbl)
{
    int k;
    memset(g_spell_slots, 0, 8);
    memmove(g_spell_slots, tbl + row * 8, 8);
    if (mode == 0) {
        if (g_party[i].cls[0] != 1) {
            for (k = 0; k < 8; k++) {
                if (g_cleric_slots[row * 8 + k]) g_spell_slots[k] += g_priest_bonus_by_wis[g_party[i].ability[4][1] * 8 + k];
            }
        }
    } else if (g_mage_max_level_by_int[g_party[i].ability[3][1]] != 0) {
        for (k = g_mage_max_level_by_int[g_party[i].ability[3][1]]; k < 8; k++) g_spell_slots[k] = 0;
    }
}

/* ---- from src/CODE2/wip/f15c84.c */
extern int spell_caster_slot(int mode, int i); /* module prototype */
extern void spellbook_draw_list(int ch, int sel, int y, int pal, struct spell_cell *sk, unsigned char *mx, int nm); /* module prototype */
extern void spellbook_leave_palette(void); /* module prototype */
extern void spellbook_adjust_count(int who, int x, int y, int font, struct spell_cell *base, unsigned char *pts, int names); /* module prototype */
extern void spellbook_palette_peek(int a, int b); /* module prototype */
extern void spellbook_palette_dim(int f); /* module prototype */
/* Round 18: spellbook_screen_mage (13 lines): the original keeps r in esi (live across a call) and ok in edi, whose 1 is reused for the constant 1 arguments; ok = 1 at the loop top: 12 lines. */
/* NEAR MISS module 00015aa4..00015dcf (-oa): spellbook_menu and spellbook_slots_for_level MATCH here; spellbook_screen_mage exits through spellbook_screen_priest's epilogue. Left in both spell screens: the original evaluates spellbook_slots_for_level's row argument (with the spell_caster_slot call inline in the index, which fixes the first-loop r register) before the table ternary, and pushes the two table addresses inside the branches; here the ternary is evaluated first into eax. Tried: row as a statement, if/else with two calls, - ok for - 1. Promote the whole file (dropping f15aa4.c/f15bdc.c) once both match. 2026-11-08: spellbook_screen_priest as an if/else of two spellbook_slots_for_level calls (row expression in both) gives the right size (26 lines left: the original calls spell_caster_slot and loads the row before the class test, here after) */
#include "chars.h"
#define g_spellbook_rows ((void **)g_spellbook_rows)
/* spellbook_menu @ 00015aa4: run the six-entry list menu of member m until a valid entry is clicked; returns the entry (4 = cancel) */
extern void *mem_alloc(int); extern void mem_free(void *);
extern int mouse_poll_buttons(void);
 extern short g_mouse, g_mouse_col;

/* spellbook_slots_for_level @ 00015bdc: build the spell-slot table for a character */
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
extern unsigned char g_spell_slots[8], g_cleric_slots[], g_priest_bonus_by_wis[], g_mage_max_level_by_int[];

/* spellbook_screen_priest near miss (180/176): the first loop result r is kept in ESI in the original (callee-saved) but in EDX here; declaration order and loop phrasing do not change it; otherwise identical */
/* spellbook_screen_priest @ 00015c84: priest spell memorisation screen for every priest in the party */
extern unsigned char g_paladin_slots[], g_cleric_slots[], g_spell_slots[]; extern char *g_res_base_hud;
#define CB(i, o) (*(signed char *)(CHAR_REC(i) + (o)))
#define CW(i, o) (*(short *)(CHAR_REC(i) + (o)))
int spellbook_screen_priest(void)
{
    int k, r, ok = 0;
    for (k = 0; 4 > k; k = k + 1) { r = spell_caster_slot(0, k); if (r >= 0) break; }
    if (0 <= r) {
        while (k != 4) {
            ok = 1;
            r = *(short *)(CHAR_REC(k) + 0x20 + spell_caster_slot(0, k) * 2) - 1;
            if (CB(k, 0x15) == 1) spellbook_slots_for_level(0, k, r, g_paladin_slots);
            else spellbook_slots_for_level(0, k, r, g_cleric_slots);
            k = spellbook_menu(0, k, (int)g_res_base_hud + 0x30, 0xa, (int)(CHAR_REC(k) + 0xba), (int)g_spell_slots, 0x92);
        }
    }
    return ok;
}

extern void *mem_alloc(int); extern void mem_free(void *);
extern int mouse_poll_buttons(void);
 extern short g_mouse, g_mouse_col;

extern int party_wears_ring(int, int); extern unsigned char g_mage_slots[], g_spell_slots_l3;
/* Round 38: MATCH (with spellbook_screen_priest): the level-index read written CHAR_REC(k) + 0x20 + call * 2 (not CHAR_REC(k) + (0x20 + call * 2)): the base side then has as many tree nodes as the call side and the code generator evaluates k * 0x248 first (into ESI, before the call), as the original; spellbook_screen_priest the same with ok = 1 first, which also gives both functions the shared epilogue. Round 32: ok = 1 first in the loop body: the code generator then takes the 1 of spell_caster_slot(1, k) and of the - 1 from ok's register (push edi / sub eax,edi as in the original), 48 -> 36 masked lines in module. Left: the original computes k * 0x248 before the spell_caster_slot call and keeps it in ESI (r's register); here it is computed after the call in EDX. In the twin spellbook_screen_priest that product is a CSE shared with the class byte test; 7 index forms of the CW read (array, struct, operand orders): 36-48 */
/* spellbook_screen_mage @ 00015d34: mage spell memorisation screen for every mage in the party */
int spellbook_screen_mage(void)
{
    int k, r, ok = 0;
    for (k = 0; k < 4; k += 1) { r = spell_caster_slot(1, k); if (0 <= r) break; }
    if (r >= 0) {
        while (4 != k) {
            ok = 1;
            r = *(short *)(CHAR_REC(k) + 0x20 + spell_caster_slot(1, k) * 2) - 1;
            spellbook_slots_for_level(1, k, r, g_mage_slots);
            if (party_wears_ring(k, 0x48)) g_spell_slots_l3 <<= 1;
            k = spellbook_menu(1, k, (int)g_res_base_hud + 0x32, 0xb, (int)(CHAR_REC(k) + 0x6a), (int)g_spell_slots, 0x42);
        }
    }
    return ok;
}

#undef g_spellbook_rows
#undef CB
#undef CW
/* ---- from src/CODE2/f15dd0.c */
/* options_save @ 00015dd0: save GAME.OPT */
extern void pf_file_delete(char *); extern int pf_file_create(char *); extern void pf_file_close(int); extern int pf_file_open_rw(char *);
extern void ui_msgbox(char *, int); extern void pf_file_write(void *, unsigned, int);
extern char *g_game_opt_name, *g_options_save_failed; extern unsigned char g_opt_double_click_speed;
void options_save(void)
{
    int h;
    pf_file_delete(g_game_opt_name);
    pf_file_close(pf_file_create(g_game_opt_name));
    h = pf_file_open_rw(g_game_opt_name);
    if (h == -1) { ui_msgbox(g_options_save_failed, 0x36); return; }
    pf_file_write(&g_opt_double_click_speed, 0xe, h);
    pf_file_close(h);
}

/* ---- from src/CODE2/f15e38.c */
#define pal_load ((void (*)(void *, int, int, char *, int))pal_load)
/* options_load @ 00015e38: load GAME.OPT */
extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void pf_file_close(int), gfx_set_palette(void *), snd_sfx_set_enabled(unsigned char), snd_music_set_enabled(int);
extern char *g_game_opt_name; extern unsigned char g_opt_double_click_speed, g_opt_sound, g_opt_music, g_opt_palette_intensity, g_palette[]; extern int g_palette_set; extern char *g_cfg;
void options_load(void)
{
    int h = pf_file_open_read(g_game_opt_name);
    if (h != -1) {
        pf_file_read(&g_opt_double_click_speed, 0xe, h);
        pf_file_close(h);
        g_cfg[0x6c] = g_opt_palette_intensity;
        pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
        gfx_set_palette(g_palette);
        snd_sfx_set_enabled(g_opt_sound);
        snd_music_set_enabled(g_opt_music);
    }
}

#undef pal_load
/* ---- from src/CODE2/f15eec.c */
/* options_draw @ 00015eec: draw the ten option rows: label k at y = 23 + 30k and the current setting (sliders for 0, 5 and 8, check boxes for the rest) */
extern void gfx_set_draw_page(unsigned char), text_draw_at(int, int, char *, int), gfx_draw_res(int, int, int, int, int);
extern int g_draw_page; extern unsigned char g_opt_double_click_speed, g_opt_floors, g_opt_ceiling, g_opt_sky, g_opt_sprite_dither, g_opt_distancing, g_opt_sound, g_opt_music, g_opt_palette_intensity, g_opt_step_movement;
extern char *g_option_labels[]; extern char *g_res_base_hud;
void options_draw(void)
{
    int k, ly, y;
    gfx_set_draw_page(g_draw_page);
    k = 0; ly = 0x17; y = 0xf;
    do {
        text_draw_at(ly, 0xf, g_option_labels[k], 1);
        switch (k) {
        case 0: gfx_draw_res(0, y, g_opt_double_click_speed * 10 + 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 1: gfx_draw_res(g_opt_floors + 2, y, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 2: gfx_draw_res(g_opt_ceiling + 2, y, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 3: gfx_draw_res(g_opt_sky + 2, y, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 4: gfx_draw_res(g_opt_sprite_dither + 2, y, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 5: gfx_draw_res(0, y, g_opt_distancing + 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 6: gfx_draw_res(g_opt_sound + 2, y, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 7: gfx_draw_res(g_opt_music + 2, y, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 8: gfx_draw_res(0, y, g_opt_palette_intensity * 10 + 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 9: gfx_draw_res(g_opt_step_movement + 2, y, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        }
        ly += 30; k++; y += 30;
    } while (k < 10);
}

/* ---- from src/CODE2/f16008.c */
extern void options_draw(void); /* module prototype */
/* options_draw_background @ 00016008: draw the title/character-creation background: random star field, coloured frame lines, the three boxes, then load the ten portraits */
#include "world.h"
#define gfx_set_palette ((void (*)(unsigned char *))gfx_set_palette)
#define gfx_draw_res ((void (*)(int, int, int, char *, int))gfx_draw_res)
#define pal_load ((void (*)(unsigned char *, int, int, char *, int))pal_load)
int rand(void);
extern void gfx_set_draw_page(unsigned char), gfx_draw_frame(int, int, int, int, unsigned char), text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];
void options_draw_background(void)
{
    int x, y, k;
    gfx_set_draw_page(g_draw_page);
    for (y = 0; y < 400; y += 0x10)
        for (x = 0; x < 0x140; x += 8)
            gfx_draw_res((unsigned)rand() * 4 >> 15, y, x, g_res_base_hud + 0x35, 0);
    for (x = 8; x < 0x138; x += 8) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 9, 0, x, g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 5, 0x180, x, g_res_base_hud + 0x35, 0);
    }
    for (y = 0x10; y < 0x180; y += 0x10) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xc, y, 0, g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xe, y, 0x138, g_res_base_hud + 0x35, 0);
    }
    gfx_draw_res(8, 0, 0, g_res_base_hud + 0x35, 0);
    gfx_draw_res(0xb, 0, 0x138, g_res_base_hud + 0x35, 0);
    gfx_draw_res(4, 0x180, 0, g_res_base_hud + 0x35, 0);
    gfx_draw_res(7, 0x180, 0x138, g_res_base_hud + 0x35, 0);
    gfx_draw_frame(0xf, 0x78, 0x18, 0x89, 0x3d);
    gfx_draw_frame(0xa5, 0x78, 0x18, 0xaf, 0x3d);
    gfx_draw_frame(0xff, 0x78, 0x18, 0xbb, 0x3d);
    text_draw_at(0x17, 0x7c, g_min, 1);
    text_draw_at(0xad, 0x7c, g_min, 1);
    text_draw_at(0x107, 0x7c, g_min, 1);
    text_draw_right(0x17, 0xfc, g_max, 1);
    text_draw_right(0xad, 0x122, g_max, 1);
    text_draw_right(0x107, 0x12d, g_max, 1);
    for (k = 0, x = 0xf; k < 10; k++, x += 0x1e)
        g_ui_saved_strips[k] = gfx_grab_sprite(x, 0x78, 0x19, 0xc8, 0xff);
    options_draw();
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_page_show_back();
}

extern void gfx_set_draw_page(unsigned char), gfx_draw_frame(int, int, int, int, unsigned char), text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];

extern int mouse_poll_buttons(void); extern void pf_video_blit(int, int, int, void *), gfx_page_copy_region(int, int, int, int, int);
extern short g_mouse_col; extern unsigned char g_opt_double_click_speed;
/* options_drag_click_speed: drag the level slider while the button is held */
void options_drag_click_speed(void)
{
    int v;
    while (mouse_poll_buttons()) {
        v = (g_mouse_col - 0x90) / 10;
        if (v < 0) v = 0;
        if (v > 9) v = 9;
        if (v == g_opt_double_click_speed) continue;
        g_opt_double_click_speed = v;
        v *= 10;
        gfx_set_draw_page(g_draw_page);
        pf_video_blit(0, 0xf, 0x78, g_ui_saved_strips[0]);
        gfx_draw_res(1, 0xf, v + 0x78, g_res_base_hud + 0x40, 0);
        gfx_page_copy_region(g_draw_page, 0xf, 0x78, 0x19, 0xc8);
    }
}

extern void gfx_set_draw_page(unsigned char), gfx_draw_frame(int, int, int, int, unsigned char), text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];


extern unsigned char g_opt_palette_intensity, g_palette[]; extern int g_palette_set; extern char *g_cfg;
/* options_drag_palette: drag the brightness slider while the button is held, reloading the palette */
void options_drag_palette(void)
{
    int v;
    while (mouse_poll_buttons()) {
        v = (g_mouse_col - 0x90) / 10;
        if (v < 0) v = 0;
        if (v > 14) v = 14;
        if (v == g_opt_palette_intensity) continue;
        g_opt_palette_intensity = v;
        gfx_set_draw_page(g_draw_page);
        pf_video_blit(0, 0xff, 0x78, g_ui_saved_strips[8]);
        gfx_draw_res(1, 0xff, v * 10 + 0x78, g_res_base_hud + 0x40, 0);
        gfx_page_copy_region(g_draw_page, 0xff, 0x78, 0x19, 0xc8);
        g_cfg[0x6c] = g_opt_palette_intensity;
        pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
        gfx_set_palette(g_palette);
    }
}

#undef gfx_set_palette
#undef gfx_draw_res
#undef pal_load
/* ---- from src/CODE2/f16444.c */
/* ROUND 22: matches alone under the module set (-oa -j, flags.csv) and in module 0x13a78: `(0x80 - v) * g_opt_distancing` (the product into the register of 0x80 - v, as in the original); round 21 had lost it in module with the operands the other way. */
/* options_drag_distancing @ 00016444: drag the brightness slider (the final gamma value reuses the loop variable) */
#include "world.h"
#define pf_video_blit ((void (*)(int, int, int, int))pf_video_blit)
extern int mouse_poll_buttons(void); extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), gfx_page_copy_region(int, int, int, int, int);
extern short g_mouse_col; extern unsigned char g_opt_distancing, g_view_fog_limit; extern int g_draw_page; extern char *g_res_base_hud;
void options_drag_distancing(void)
{
    int v;
    { int d; d = g_palette_set; } /* STANDIN: dead read of a scalar this function does not use - one zero-savings -oa memory node in the pass-1 conflict list; the handle below is element 5 of the 10-entry table (no node), not a variable of its own */
    while (mouse_poll_buttons()) {
        v = g_mouse_col - 0x90;
        if (v < 0) v = 0;
        if (v > 0x80) v = 0x80;
        if (v != g_opt_distancing) {
            g_opt_distancing = v;
            gfx_set_draw_page(g_draw_page);
            pf_video_blit(0, 0xa5, 0x78, g_ui_saved_strips[5]);
            gfx_draw_res(1, 0xa5, v + 0x78, (int)g_res_base_hud + 0x40, 0);
            gfx_page_copy_region(g_draw_page, 0xa5, 0x78, 0x19, 0xc8);
        }
    }
    v = B00075618_b1.fog_range;
    v = 0x80 - ((0x80 - v) * g_opt_distancing + 0x40) / 128;
    g_view_fog_limit = v;
}

#undef pf_video_blit
/* ---- from src/CODE2/f16548.c */
extern void options_draw(void); /* module prototype */
extern void options_draw_background(void); /* module prototype */
extern void options_drag_click_speed(void); /* module prototype */
extern void options_drag_palette(void); /* module prototype */
extern void options_drag_distancing(void); /* module prototype */
/* options_screen @ 00016548: options screen loop: wait for a click, toggle or drag the option under the mouse, redraw; right button leaves */
#include "world.h"
extern int mouse_poll_buttons(void);
extern void interact_toggle_step_mode(void), gfx_page_show(int), gfx_page_show_back(void);
extern void snd_sfx_set_enabled(unsigned char), snd_music_set_enabled(int), snd_music_play_fade(int, int, int), res_sprite_free(void *);
extern short g_mouse, g_mouse_col, g_mouse_buttons;
extern unsigned char g_opt_floors, g_opt_ceiling, g_opt_sky, g_opt_sprite_dither, g_opt_sound, g_opt_music;
extern int g_draw_page; extern void *g_ui_saved_strips[10];
void options_screen(void)
{
    int x, y, i;
    options_draw_background();
    for (;;) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        if (g_mouse_buttons & 2) break;
        x = g_mouse_col;
        y = g_mouse;
        if (x < 0x78) continue;
        y -= 0xf;
        if (y % 30 >= 25) continue;
        y /= 30;
        switch (y) {
        case 0: options_drag_click_speed(); break;
        case 1: if (x < 0xa8) g_opt_floors ^= 1; break;
        case 2: if (x < 0xa8) g_opt_ceiling ^= 1; break;
        case 3: if (x < 0xa8) g_opt_sky ^= 1; break;
        case 4: if (x < 0xa8) g_opt_sprite_dither ^= 1; break;
        case 5: options_drag_distancing(); break;
        case 6: if (x < 0xa8) { g_opt_sound ^= 1; snd_sfx_set_enabled(g_opt_sound); } break;
        case 7:
            if (x < 0xa8) {
                g_opt_music ^= 1;
                snd_music_set_enabled(g_opt_music);
                if (g_opt_music) snd_music_play_fade(B00075618_b1.music, 1, 0x9c4);
            }
            break;
        case 8: options_drag_palette(); break;
        case 9: if (x < 0xa8) interact_toggle_step_mode(); break;
        }
        options_draw();
        gfx_page_show(g_draw_page);
        gfx_page_show_back();
        g_draw_page ^= 1;
    }
    for (i = 0; i < 9; i++) res_sprite_free(g_ui_saved_strips[i]);
}

/* ---- from src/CODE2/f166e8.c */
/* save_write @ 000166e8: save the game into SAVE.DAT of the save directory under slot name slot (-1: TEMP); 1 on a write error */
#include <string.h>
#define g_spellpanel_member ((int *)&g_spellpanel_member)
#define M000718e0_iO ((char *)&g_party)
#define pf_file_write ((int (*)(void *, int, int))pf_file_write)
#pragma pack(1)
/* local G: struct container_type */
#pragma pack()
extern char g_dir_work[], g_save_path[160], g_quest_flags[], g_save_slot_names[], g_missiles[], g_npc_member_templates[];
extern int g_level, g_party_x, g_party_y, g_party_facing, g_see_illusions_count, g_time_of_day, g_missile_count, g_game_clock, g_ambient_level, g_light_boost;
extern short g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count, g_held_item; extern unsigned char g_held_item_flag, g_item_charges[], g_open_container[]; extern struct container_type g_container_types[];
extern int pf_file_create(char *), pf_file_open_rw(char *); extern void pf_file_delete(char *), pf_file_close(int); extern unsigned pf_ticks(void);
int save_write(int slot)
{
    int fh; int t;
    strcpy(g_save_path, g_dir_work);
    strcat(g_save_path, "\\");
    strcat(g_save_path, "SAVE.DAT");
    pf_file_delete(g_save_path);
    pf_file_close(pf_file_create(g_save_path));
    fh = pf_file_open_rw(g_save_path);
    if (fh == -1) return 1;
    if (slot == -1) strcpy(g_save_path, "TEMP");
    else strcpy(g_save_path, g_save_slot_names + slot * 0x32);
    if (pf_file_write(g_save_path, 0x32, fh) != 0x32) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(g_quest_flags, 0x20, fh) != 0x20) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_level, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_party_x, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_party_y, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_party_facing, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_detect_undead_count, 2, fh) != 2) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_detect_enemies_count, 2, fh) != 2) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_see_illusions_count, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_detect_magic_count, 2, fh) != 2) {
        pf_file_close(fh);
        return 1;
    }
    t = pf_ticks();
    if (pf_file_write(&t, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_time_of_day, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_held_item, 2, fh) != 2) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_held_item_flag, 1, fh) != 1) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(M000718e0_iO, 0x920, fh) != 0x920) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_missile_count, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(g_missiles, g_missile_count * 0x16, fh) != g_missile_count * 0x16) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(g_spellpanel_member, 8, fh) != 8) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_game_clock, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    for (t = 0; t < 0x3e; t++) {
        if (pf_file_write(g_container_types[t].slots, g_container_types[t].capacity * 2, fh) != g_container_types[t].capacity * 2) {
            pf_file_close(fh);
            return 1;
        }
        if (pf_file_write(&g_container_types[t].id_mask, 1, fh) != 1) {
            pf_file_close(fh);
            return 1;
        }
    }
    if (pf_file_write(&g_ambient_level, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_light_boost, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(g_item_charges, 0xf, fh) != 0xf) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(g_npc_member_templates, 0x16d0, fh) != 0x16d0) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(g_open_container, 0x10, fh) != 0x10) {
        pf_file_close(fh);
        return 1;
    }
    pf_file_close(fh);
    return 0;
}

#undef g_spellpanel_member
#undef M000718e0_iO
#undef pf_file_write
#pragma pack()
/* ---- from src/CODE2/f16c68.c */
/* save_update_fixture_flag @ 00016c68 */
extern unsigned char *level_find_cell_object(int, int);
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view, g_party_x + 0x2 */
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view, g_party_y + 0x2 */
 extern int g_view_spin;
void save_update_fixture_flag(void)
{
    unsigned char *p = level_find_cell_object(g_party_col, g_party_row);
    g_view_spin = 0;
    if (p && p[0] == 6 && (*(int *)(p + 1) & 4) && p[6]) g_view_spin = 1;
}

/* ---- save_read (round 50) */
/* Round 50: defined here, after save_update_fixture_flag, because the original's code for it lies here (0x16cad..0x17070): save_quick_load ends in a call of it (call + ret -> jmp) and StraightenCode pushes the head (entry up to the fh == -1 return) down behind that jump at 0x17938 (recipe 172; srcpos.csv). The body is spliced as save_update_fixture_flag's extent. Matches since round 54 (save_edit_slot_name matched; its 4 extra bytes had moved the head's jne into the body). Written like its twin save_write (the save); the frame (pos, sv, sw, no, lv, t, held, h2 at 0..0x1c) is the reverse declaration order. */
/* save_read @ 00017938: load the game from SAVE.DAT of the save directory (after the slot name); 1 if it cannot be opened */
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)
extern unsigned char g_spellpanel_open, g_spellpanel_open_1, g_opt_step_movement, g_portrait_dirty, g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3;
extern char g_save_path[160], g_dir_work[], g_quest_flags[], g_missiles[], g_npc_member_templates[];
extern unsigned char g_item_charges[], g_open_container[]; extern int g_spellpanel_member;
extern int g_party_x, g_party_y, g_see_illusions_count, g_time_of_day, g_member_sheet_mode, g_member_sheet_mode_1, g_member_sheet_mode_2, g_member_sheet_mode_3, g_level, g_pending_story_event, g_missile_count;
extern short g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count;
extern int pf_file_open_read(char *); extern long pf_file_seek(long, int, int);
extern void view_set_facing(int), pf_ticks_set(int), cursor_set_held_item(short, unsigned char), clock_set(int), shade_set_ambient(int), shade_set_boost(int), level_enter(int);
void *memmove(void *, const void *, unsigned);
int save_read(void)
{
    int t; int lv; int no; int sw; int sv; int pos; short held; unsigned char h2;
    int fh; int r; int i; void *p;
    g_spellpanel_open = 0;
    g_spellpanel_open_1 = 0;
    strcpy(g_save_path, g_dir_work);
    strcat(g_save_path, "\\");
    strcat(g_save_path, "SAVE.DAT");
    fh = pf_file_open_read(g_save_path);
    if (fh == -1) return 1;
    pf_file_seek(0x32, 0, fh);
    pf_file_read(g_quest_flags, 0x20, fh);
    pf_file_read(&lv, 4, fh);
    pf_file_read(&g_party_x, 4, fh);
    pf_file_read(&g_party_y, 4, fh);
    pf_file_read(&pos, 4, fh);
    view_set_facing(pos);
    if (g_opt_step_movement) {
        *(unsigned short *)&g_party_x = 0x8000;
        *(unsigned short *)&g_party_y = 0x8000;
    }
    pf_file_read(&g_detect_undead_count, 2, fh);
    pf_file_read(&g_detect_enemies_count, 2, fh);
    pf_file_read(&g_see_illusions_count, 4, fh);
    pf_file_read(&g_detect_magic_count, 2, fh);
    pf_file_read(&t, 4, fh);
    pf_ticks_set(t);
    pf_file_read(&g_time_of_day, 4, fh);
    pf_file_read(&held, 2, fh);
    pf_file_read(&h2, 1, fh);
    cursor_set_held_item(held, h2);
    pf_file_read(M000718e0_iO, 0x920, fh);
    pf_file_read(&no, 4, fh);
    pf_file_read(g_missiles, no * 0x16, fh);
    for (i = 0; i < 4; i++) {
        if (M000718e0_iO[i].status & 0x8000) continue;
        if (M000718e0_iO[i].cls[0] == 1) M000718e0_iO[i].caster |= 4;
        if (M000718e0_iO[i].cls[0] == 4 || M000718e0_iO[i].cls[1] == 4 || M000718e0_iO[i].cls[2] == 4) M000718e0_iO[i].caster |= 2;
        if (M000718e0_iO[i].cls[0] == 3 || M000718e0_iO[i].cls[1] == 3 || M000718e0_iO[i].cls[2] == 3) M000718e0_iO[i].caster |= 1;
    }
    pf_file_read(&g_spellpanel_member, 8, fh);
    pf_file_read(&t, 4, fh);
    clock_set(t);
    for (t = 0; t < 0x3e; t++) {
        pf_file_read(g_container_types[t].slots, g_container_types[t].capacity * 2, fh);
        pf_file_read(&g_container_types[t].id_mask, 1, fh);
    }
    pf_file_read(&sw, 4, fh);
    pf_file_read(&sv, 4, fh);
    if ((r = pf_file_read(g_save_path, 0xf, fh)) == 0xf) memmove(g_item_charges, g_save_path, r);
    p = mem_alloc(0x248);
    for (t = 0; t < 10; t++) {
        if ((r = pf_file_read(p, 0x248, fh)) == 0x248) memmove(g_npc_member_templates + r * t, p, r);
    }
    if ((r = pf_file_read(p, 0x10, fh)) == 0x10) memmove(g_open_container, p, r);
    mem_free(p);
    pf_file_close(fh);
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    shade_set_ambient(sw);
    shade_set_boost(sv);
    g_member_sheet_mode = 0;
    g_member_sheet_mode_1 = 0;
    g_member_sheet_mode_2 = 0;
    g_member_sheet_mode_3 = 0;
    g_level = -1;
    level_enter(lv);
    g_pending_story_event = 9999;
    g_missile_count = no;
    save_update_fixture_flag();
    return 0;
}
#undef M000718e0_iO


/* ---- from src/CODE2/wip/f17070.c */
#define g_ui_saved_strips ((int *)g_ui_saved_strips)
#define gfx_grab_sprite ((int (*)(int, int, int, int, int))gfx_grab_sprite)
#define pf_file_read ((void (*)(char *, int, int))pf_file_read)
/* save_list_slots matches in module 0x13a78 (round 15): the button coordinates, x = k * 2, y = k * 0x25 + 0x15, y2 = k * 0x25 + 0x1d
   and the table slot g_ui_saved_strips[k], are written from the counter, not kept as variables: the loop optimiser makes them
   induction variables and puts their initial stores after the name pointer's (the original order k, ebp, x, y, off, y2);
   `int n, k, fd` gives their frame slots. Earlier note: do-while with k = 0 first put the counter store first. */
/* save_list_slots @ 00017070: list the ten save-game slots: read each slot name (or EMPTY) and draw the buttons */
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern int pf_file_open_read(char *); extern void pf_file_close(int), gfx_draw_res(int, int, int, int, int), text_draw_at(int, int, char *, int);
extern char g_save_slot_names[], g_save_dir_template[], *g_save_slot_empty; 
void save_list_slots(int a)
{
    int n, k, fd;
    k = 0;
    do {
        n = k + 1;
        g_save_dir_template[4] = n / 10 + '0';
        g_save_dir_template[5] = n % 10 + '0';
        fd = pf_file_open_read(g_save_dir_template);
        if (fd == -1) {
            strcpy(g_save_slot_names + (k + 1) * 0x32, g_save_slot_empty);
        } else {
            pf_file_read(g_save_slot_names + (k + 1) * 0x32, 0x32, fd);
            pf_file_close(fd);
        }
        g_ui_saved_strips[k] = gfx_grab_sprite(k * 0x25 + 0x1d, 0x64, 0xf, 0xd8, 0xff);
        gfx_draw_res(k * 2, k * 0x25 + 0x15, 0x14, a, 0);
        text_draw_at(k * 0x25 + 0x1d, 0x64, g_save_slot_names + (k + 1) * 0x32, 1);
        k++;
    } while (k < 10);
}

#undef g_ui_saved_strips
#undef gfx_grab_sprite
#undef pf_file_read
/* ---- from src/CODE2/f1719c.c */
#define g_ui_saved_strips ((int *)g_ui_saved_strips)
#define res_sprite_free ((void (*)(int))res_sprite_free)
/* save_free_slot_images @ 0001719c: free the ten sprite handles */
 
void save_free_slot_images(void) { int k; for (k = 0; k < 10; k++) res_sprite_free(g_ui_saved_strips[k]); }

#undef g_ui_saved_strips
#undef res_sprite_free
/* ---- from src/CODE2/f171b8.c */
extern void options_draw(void); /* module prototype */
extern void save_list_slots(int a); /* module prototype */
#define gfx_grab_sprite ((void *(*)(int, int, int, int, int))gfx_grab_sprite)
/* save_draw_slot_screen @ 000171b8: redraw the character-creation background (star field and frame) and the panel of party member m */
int rand(void);
extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), gfx_draw_frame(int, int, int, int, unsigned char), text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);

extern int g_draw_page; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10]; extern char *g_res_base_hud;

void save_draw_slot_screen(int m)
{
    int x, y;
    gfx_set_draw_page(g_draw_page);
    for (y = 0; y < 400; y += 0x10)
        for (x = 0; x < 0x140; x += 8)
            gfx_draw_res((unsigned)rand() * 4 >> 15, y, x, (int)g_res_base_hud + 0x35, 0);
    for (x = 8; x < 0x138; x += 8) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 9, 0, x, (int)g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 5, 0x180, x, (int)g_res_base_hud + 0x35, 0);
    }
    for (y = 0x10; y < 0x180; y += 0x10) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xc, y, 0, (int)g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xe, y, 0x138, (int)g_res_base_hud + 0x35, 0);
    }
    gfx_draw_res(8, 0, 0, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(0xb, 0, 0x138, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(4, 0x180, 0, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(7, 0x180, 0x138, (int)g_res_base_hud + 0x35, 0);
    save_list_slots(m);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_page_show_back();
    gfx_set_draw_page(g_draw_page);
}

#undef gfx_grab_sprite
/* ---- from src/CODE2/f17378.c */
/* save_delete_dir_files @ 00017378: delete all files of the current directory through an FCB ("???????????", DOS 13h) */
#include <string.h>
extern char g_fcb_wildcard[48];
void fcb_delete(char *fcb);
#pragma aux fcb_delete = 0xb4 0x13 0xcd 0x21 parm [edx] modify [eax];
void save_delete_dir_files(void)
{
    g_fcb_wildcard[0] = 0;
    strncpy(g_fcb_wildcard + 1, "???????????", 11);
    fcb_delete(g_fcb_wildcard);
}

/* ---- from src/CODE2/f173a0.c */
/* save_copy_dir @ 000173a0: copy every file of directory src into directory dst (save-game slots); 1 on a read/write error, 0 when done or the directory is empty */
#include <string.h>
#include <dos.h>
#define pf_file_read ((void (*)(void *, int, int))pf_file_read)
#define pf_file_write ((int (*)(void *, int, int))pf_file_write)
extern char g_copy_dir_mask[160], g_copy_src_path[160], g_copy_dst_path[160];
extern int pf_file_size(char *), pf_file_open_read(char *), pf_file_create(char *), pf_file_open_rw(char *);
extern void *mem_alloc(int); extern void pf_file_close(int), pf_file_delete(char *), mem_free(void *);
int save_copy_dir(char *src, char *dst)
{
    struct find_t ff; int size, fh; void *buf;
    strcpy(g_copy_dir_mask, src);
    strcat(g_copy_dir_mask, "\\*.*");
    if (_dos_findfirst(g_copy_dir_mask, 0, &ff)) return 0;
    do {
        strcpy(g_copy_src_path, src);
        strcat(g_copy_src_path, "\\");
        strcat(g_copy_src_path, ff.name);
        size = pf_file_size(g_copy_src_path);
        fh = pf_file_open_read(g_copy_src_path);
        if (fh == -1) return 1;
        buf = mem_alloc(size);
        pf_file_read(buf, size, fh);
        pf_file_close(fh);
        strcpy(g_copy_dst_path, dst);
        strcat(g_copy_dst_path, "\\");
        strcat(g_copy_dst_path, ff.name);
        pf_file_delete(g_copy_dst_path);
        pf_file_close(pf_file_create(g_copy_dst_path));
        fh = pf_file_open_rw(g_copy_dst_path);
        if (fh == -1) {
            mem_free(buf);
            return 1;
        }
        if (pf_file_write(buf, size, fh) != size) {
            mem_free(buf);
            pf_file_close(fh);
            return 1;
        }
        pf_file_close(fh);
        mem_free(buf);
    } while (!_dos_findnext(&ff));
    return 0;
}

#undef pf_file_read
#undef pf_file_write
/* ---- from src/CODE2/wip/f175cc.c */
/* Round 54: MATCH in module context: the loop as `key = 0; while (key != 0xd) { ... }` (the do-while had the same code but one temp fewer in the slot sort input, which put key and the hoisted row*4 in each other's slots; sw.py: any single insert at 0-9 / 39-49). */
/* Round 50 (real 10.0a, 16 compiles + slot trace): the only difference is the frame slots of key (t9) and the hoisted row*4 (t17): sw.py on the trace gives the original order after removing any one of 15 later temps of the slot input (t40 .. t62, among them the loop constants 1 / 0x64 / 0xd / 2 and OFFSET g_save_name_edit) or inserting one at input 0..9 / 39..49 (a parity question). Code-neutral rewrites tried, all unchanged (7 lines): first = 1; redraw = 1 / redraw = first = 1 / y in two statements / 0x1d + row*0x25 / != 0 / continue for the Enter test / '\r' / block-scope key / first != 0 / an unused n / a block around the loop / (char)key / strlen into n at either site / the length test as two ifs / the call inside the condition / first set before strcpy / no int* or prototype cast views. This function's 4 extra bytes ([esp+4] for key) are also what keeps save_read's head off: its jne into the body crosses this function. */
/* Round 18: module 0x13a78 is -j (recipe 60): with -ox -oe -oa -ot -j in module context 12 -> 6 lines (key and the row*4 temp slots remain). */
/* Formerly NEAR MISS (flags -3s -ox -oe -ot -j -w0: the ctype tests read _IsTable with movsx, so plain char is signed in this module), 219 lines from one cause: key and the hoisted row*4 temp swap stack slots ([esp] / [esp+4]; 2 bytes longer). Declaration orders, an explicit offset variable or pointer, assignment forms tried */
/* save_edit_slot_name @ 000175cc: edit the text line of row row (save-game name): Esc returns 0, Enter copies the edited text back and returns 1; backspace deletes, printable keys append while the text fits (49 chars, 210 pixels); the first key replaces the old text */
#include <string.h>
#include <ctype.h>
#define g_ui_saved_strips ((int *)g_ui_saved_strips)
#define pf_video_blit ((void (*)(int, int, int, int))pf_video_blit)
#define pf_key_get ((int (*)(void))pf_key_get)
extern char g_save_name_edit[80]; extern int g_draw_page;
extern void gfx_set_draw_page(unsigned char), text_draw_at(int, int, char *, int), text_draw_char(int, int), gfx_page_copy_region(int, int, int, int, int);
extern int text_width(char *, int);
int save_edit_slot_name(char *text, int row)
{
    int key, y, first, redraw;
    gfx_set_draw_page(g_draw_page);
    strcpy(g_save_name_edit, text);
    y = row * 0x25 + 0x1d;
    first = 1;
    redraw = first;
    key = 0;
    while (key != 0xd) {
        if (redraw) {
            pf_video_blit(0, y, 0x64, g_ui_saved_strips[row]);
            text_draw_at(y, 0x64, g_save_name_edit, 1);
            text_draw_char(0x7c, 1);
            gfx_page_copy_region(g_draw_page, y, 0x64, 0xa, 0xd8);
            redraw = 0;
        }
        key = pf_key_get();
        if (key == 0x1b) return 0;
        if (key != 0xd) {
            if (key == 8) {
                if (strlen(g_save_name_edit) > 0) {
                    redraw = 1;
                    g_save_name_edit[strlen(g_save_name_edit) - 1] = 0;
                }
            } else if (strlen(g_save_name_edit) < 0x31 && text_width(g_save_name_edit, 1) < 0xd2) {
                if (first) memset(g_save_name_edit, 0, 0x50);
                if (isalnum(key) || isspace(key) || ispunct(key)) {
                    redraw = 1;
                    g_save_name_edit[strlen(g_save_name_edit)] = key;
                }
            }
            first = 0;
        }
    }
    strcpy(text, g_save_name_edit);
    return 1;
}

#undef g_ui_saved_strips
#undef pf_video_blit
#undef pf_key_get
/* ---- from src/CODE2/f177a0.c */
extern int save_write(int slot); /* module prototype */
extern void save_delete_dir_files(void); /* module prototype */
extern int save_copy_dir(char *src, char *dst); /* module prototype */
extern void ui_msg_panel(int a); /* module prototype */
#define ui_msg_panel ((void (*)(char *))ui_msg_panel)
/* save_quick_save @ 000177a0: quick save into SAVE00\SAVE.DAT */
int mkdir(const char *); int chdir(const char *);
extern void level_save_work(int), hud_msg_post(char *), sys_fatal(char *); 
extern unsigned char g_level_save_inhibit; extern int g_level; extern char g_save_dir_template[], g_dir_work[];
extern char *g_quick_save_no_space, *g_quick_save_failed, *g_dos_dir_error;
void save_quick_save(void)
{
    g_level_save_inhibit = 0;
    level_save_work(g_level);
    g_level_save_inhibit = 1;
    if (save_write(0) == 0) {
        g_save_dir_template[4] = '0';
        g_save_dir_template[5] = '0';
        g_save_dir_template[6] = 0;
        mkdir(g_save_dir_template);
        if (chdir(g_save_dir_template)) { hud_msg_post(g_quick_save_failed); return; }
        save_delete_dir_files();
        if (chdir("..")) sys_fatal(g_dos_dir_error);
        if (save_copy_dir(g_dir_work, g_save_dir_template) == 1) { hud_msg_post(g_quick_save_failed); return; }
        g_save_dir_template[6] = '\\';
    } else ui_msg_panel(g_quick_save_no_space);
}

#undef ui_msg_panel
/* ---- from src/CODE2/m17874.c */
extern void save_delete_dir_files(void); /* module prototype */
extern int save_copy_dir(char *src, char *dst); /* module prototype */
/* save_quick_load @ 00017874: prepare the save directory SAVE00: chdir into it (or report), back to the game directory, then copy the current game into it and continue with save_read (tail call, falls through). save_read is defined after save_update_fixture_flag (round 50) */
#include <direct.h>
#include <string.h>
extern unsigned char g_spellpanel_open, g_spellpanel_open_1; extern int pf_file_open_read(char *); extern char g_save_path[160], g_save_dir_template[], g_dir_work[], *g_quick_restore_failed, *g_dos_dir_error, *g_restore_no_space;
extern void hud_msg_post(char *), sys_fatal(char *); extern int save_read(void);
void save_quick_load(void)
{
    g_save_dir_template[4] = '0';
    g_save_dir_template[5] = '0';
    g_save_dir_template[6] = 0;
    if (chdir(g_save_dir_template)) {
        hud_msg_post(g_quick_restore_failed);
        return;
    }
    if (chdir("..")) sys_fatal(g_dos_dir_error);
    if (chdir(g_dir_work)) {
        hud_msg_post(g_quick_restore_failed);
        return;
    }
    save_delete_dir_files();
    if (chdir("..")) sys_fatal(g_dos_dir_error);
    if (save_copy_dir(g_save_dir_template, g_dir_work) == 1) sys_fatal(g_restore_no_space);
    g_save_dir_template[6] = '\\';
    save_read();
}



/* ---- from src/CODE2/f179e0.c */
extern int save_write(int slot); /* module prototype */
extern void save_draw_slot_screen(int m); /* module prototype */
extern void save_delete_dir_files(void); /* module prototype */
extern int save_copy_dir(char *src, char *dst); /* module prototype */
extern int save_edit_slot_name(char *text, int row); /* module prototype */
#define g_ui_saved_strips ((int *)g_ui_saved_strips)
#define res_sprite_free ((void (*)(int))res_sprite_free)
/* save_screen_save @ 000179e0: the save-game screen: pick a slot, confirm, create the directory and write the game; 2 = right-click cancel */
int mkdir(const char *); int chdir(const char *);
extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), gfx_page_copy_region(int, int, int, int, int), sys_fatal(char *);
extern int mouse_poll_buttons(void);
extern int g_draw_page; extern short g_mouse, g_mouse_col, g_mouse_buttons; extern char g_save_slot_names[], g_save_dir_template[], g_dir_work[], *g_dos_dir_error; extern char *g_res_base_hud;
int save_screen_save(void)
{
    int x, y, cx, r, n, k;
    r = 0;
    save_draw_slot_screen((int)g_res_base_hud + 0x41);
    while (1) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        x = g_mouse;
        y = g_mouse_col;
        if (g_mouse_buttons & 2) return 2;
        if (x < 0x15 || x >= 0x17b || y < 0x14 || y >= 0x5c) continue;
        x -= 0x15;
        if (x % 0x25 > 0x19) continue;
        x /= 0x25;
        gfx_set_draw_page(g_draw_page);
        cx = x * 0x25 + 0x15;
        gfx_draw_res(x * 2 + 1, cx, 0x14, (int)g_res_base_hud + 0x41, 0);
        gfx_page_copy_region(g_draw_page, cx, 0x14, 0x19, 0x48);
        if (save_edit_slot_name(g_save_slot_names + (x + 1) * 0x32, x)) {
            n = x + 1;
            if (save_write(n) == 0) {
                g_save_dir_template[4] = n / 10 + '0';
                g_save_dir_template[5] = n % 10 + '0';
                g_save_dir_template[6] = 0;
                mkdir(g_save_dir_template);
                if (chdir(g_save_dir_template) == 0) {
                    save_delete_dir_files();
                    if (chdir("..")) sys_fatal(g_dos_dir_error);
                    r = save_copy_dir(g_dir_work, g_save_dir_template);
                    g_save_dir_template[6] = '\\';
                } else {
                    r = 1;
                }
            } else {
                r = 1;
            }
        }
        break;
    }
    for (k = 0; k < 10; k++) res_sprite_free(g_ui_saved_strips[k]);
    return r;
}

#undef g_ui_saved_strips
#undef res_sprite_free
/* ---- from src/CODE2/f17b94.c */
extern void save_draw_slot_screen(int m); /* module prototype */
extern void save_delete_dir_files(void); /* module prototype */
extern int save_copy_dir(char *src, char *dst); /* module prototype */
extern int save_read(void); /* module prototype */
#define g_ui_saved_strips ((int *)g_ui_saved_strips)
#define res_sprite_free ((void (*)(int))res_sprite_free)
/* save_screen_load @ 00017b94: the load-game screen: pick a slot and restore it; 1 when the slot is missing, 2 = right-click cancel */
int chdir(const char *);
extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), gfx_page_copy_region(int, int, int, int, int), sys_fatal(char *);
extern int mouse_poll_buttons(void);
extern int g_draw_page; extern short g_mouse, g_mouse_col, g_mouse_buttons; extern char g_save_dir_template[], g_dir_work[], *g_dos_dir_error, *g_restore_no_space; extern char *g_res_base_hud;
int save_screen_load(void)
{
    int x, y, cx, r, n, k;
    save_draw_slot_screen((int)g_res_base_hud + 0x64);
    while (1) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        x = g_mouse;
        y = g_mouse_col;
        if (g_mouse_buttons & 2) return 2;
        if (x < 0x15 || x >= 0x17b || y < 0x14 || y >= 0x5c) continue;
        x -= 0x15;
        if (x % 0x25 > 0x19) continue;
        x /= 0x25;
        gfx_set_draw_page(g_draw_page);
        cx = x * 0x25 + 0x15;
        gfx_draw_res(x * 2 + 1, cx, 0x14, (int)g_res_base_hud + 0x64, 0);
        n = x + 1;
        gfx_page_copy_region(g_draw_page, cx, 0x14, 0x19, 0x48);
        g_save_dir_template[4] = n / 10 + '0';
        g_save_dir_template[5] = n % 10 + '0';
        g_save_dir_template[6] = 0;
        if (chdir(g_dir_work) != 0) break;
        save_delete_dir_files();
        if (chdir("..")) sys_fatal(g_dos_dir_error);
        r = save_copy_dir(g_save_dir_template, g_dir_work);
        g_save_dir_template[6] = '\\';
        if (r != 1) {
            r = save_read();
            for (k = 0; k < 10; k++) res_sprite_free(g_ui_saved_strips[k]);
            return r;
        }
        sys_fatal(g_restore_no_space);
    }
    r = 1;
    for (k = 0; k < 10; k++) res_sprite_free(g_ui_saved_strips[k]);
    return r;
}

#undef g_ui_saved_strips
#undef res_sprite_free
/* ---- from src/CODE2/f17d44.c */
#define gfx_set_draw_page ((void (*)(int))gfx_set_draw_page)
/* ui_confirm_dialogue @ 00017d44: yes/no dialog: draw a stone frame from random tiles, the message and the two buttons, then wait for a click on YES (0) or NO (1) */
int rand(void);
extern void gfx_draw_res(int, int, int, int, int), text_draw_centred(int, int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern int mouse_poll_buttons(void);
 extern char *g_res_base_hud;
extern short g_mouse, g_mouse_col;
int ui_confirm_dialogue(char *msg)
{
    int x, y;
    gfx_set_draw_page(*(unsigned char *)&g_draw_page); /* STANDIN: byte views of the int page flag; the address taken keeps this function without a g_draw_page -oa node */
    for (x = 0xa0; x < 0xf0; x += 0x10)
        for (y = 0x20; y < 0x120; y += 8)
            gfx_draw_res((unsigned)rand() * 4 >> 15, x, y, (int)g_res_base_hud + 0x35, 0);
    for (y = 0x20; y < 0x118; y += 8) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 9, 0xa0, y, (int)g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 5, 0xe0, y, (int)g_res_base_hud + 0x35, 0);
    }
    for (x = 0xb0; x < 0xe0; x += 0x10) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xc, x, 0x20, (int)g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xe, x, 0x118, (int)g_res_base_hud + 0x35, 0);
    }
    gfx_draw_res(8, 0xa0, 0x20, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(0xb, 0xa0, 0x118, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(4, 0xe0, 0x20, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(7, 0xe0, 0x118, (int)g_res_base_hud + 0x35, 0);
    text_draw_centred(0xaa, 0x20, 0x100, msg, 1);
    gfx_draw_res(0, 0xc8, 0x60, (int)g_res_base_hud + 0x63, 0);
    gfx_draw_res(2, 0xc8, 0xb0, (int)g_res_base_hud + 0x63, 0);
    gfx_page_show(g_draw_page);
    *(unsigned char *)&g_draw_page ^= 1;
    gfx_page_show_back();
    gfx_set_draw_page(*(unsigned char *)&g_draw_page);
    for (;;) {
        while (mouse_poll_buttons());
        while (!mouse_poll_buttons());
        if (g_mouse < 0xc8 || g_mouse > 0xe0) continue;
        if (g_mouse_col >= 0x60 && g_mouse_col < 0x90) {
            gfx_draw_res(1, 0xc8, 0x60, (int)g_res_base_hud + 0x63, 0);
            gfx_page_show(g_draw_page);
            *(unsigned char *)&g_draw_page ^= 1;
            gfx_set_draw_page(*(unsigned char *)&g_draw_page);
            return 0;
        }
        if (g_mouse_col >= 0xb0 && g_mouse_col < 0xe0) {
            gfx_draw_res(3, 0xc8, 0xb0, (int)g_res_base_hud + 0x63, 0);
            gfx_page_show(g_draw_page);
            *(unsigned char *)&g_draw_page ^= 1;
            gfx_set_draw_page(*(unsigned char *)&g_draw_page);
            return 1;
        }
    }
}

#undef gfx_set_draw_page
/* ---- from src/CODE2/f1803c.c */
/* ui_msg_panel @ 0001803c */
extern void gfx_page_show_back(void); extern void ui_draw_stone_frame(int, int, int, int, int);
extern void gfx_draw_text_wrapped(int, int, int, int, int, int, int); extern void gfx_page_show(int);
extern int g_draw_page;
void ui_msg_panel(int a)
{
    gfx_page_show_back();
    ui_draw_stone_frame(g_draw_page, 0xf, 0x40, 0x32, 0xc0);
    gfx_draw_text_wrapped(0, 0x14, 0x46, 0x12, 0xb4, a, 1);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
}

/* ---- from src/CODE2/wip/f180ac.c */
/* Round 64 lane AM: MATCH in module context (realcc): the row height 0x28 as the local w (divisor, argument, product), cur and old one variable in the click block, img declared last. */
/* game_menu @ 000180ac: the game menu at the left edge: eight entries, hover highlight, click runs the entry (spells, save, load, options, quit ...) until the mouse leaves the menu */
extern void clock_state_push(int), clock_state_pop(void), view_redraw_screen(void), ui_click_flush(void), gfx_draw_image(int, int, int, void *);
extern void gfx_draw_res(int, int, int, int, int), text_draw_centred(int, int, int, char *, int), gfx_page_copy_region(int, int, int, int, int);
extern void pal_fade_in(unsigned char *, int, int, int, int, int);
extern void automap_screen(int), level_save_work(int), game_exit(int);
extern int mouse_poll_buttons(void);
extern short g_mouse, g_mouse_col, g_menu_request, g_pause_requested; extern unsigned char g_level_save_inhibit, g_ui_screen, g_frame_recapture;
extern char *g_menu_entries[], *g_restore_failed, *g_save_no_space, *g_quit_prompt;  extern char *g_res_base_hud;
void game_menu(void)
{
    int k; int cur; int old; int pb; int redraw; int px; int save; int o; int w; void *img; /* STANDIN: img declared last (frame slot order img, redraw, save) */

    if (g_mouse >= 0x40) {
        g_menu_request = 0;
        return;
    }
    g_level_save_inhibit = 1;
    clock_state_push(0);
    gfx_page_show_back();
    save = g_ui_screen;
    g_ui_screen = 3;
    gfx_set_draw_page(g_draw_page);
    redraw = 1;
    img = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
    while (g_mouse < 0x40) {
        if (redraw) {
            gfx_set_draw_page(g_draw_page);
            old = g_mouse_col / 0x28;
            for (k = 0; k < 8; k++) {
                gfx_draw_res(old == k, 0, k * 0x28, (int)g_res_base_hud + 0x49, 0);
                text_draw_centred(0x1b, k * 0x28, 0x28, g_menu_entries[k], 1);
            }
            redraw = 0;
            gfx_page_copy_region(g_draw_page, 0, 0, 0x40, 0x140);
        }
        while (!mouse_poll_buttons() && g_mouse < 0x40) {
            cur = g_mouse_col / 0x28;
            if (cur == old) continue;
            o = old;
            old = cur;
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(0, 0, o * 0x28, (int)g_res_base_hud + 0x49, 0);
            text_draw_centred(0x1b, o * 0x28, 0x28, g_menu_entries[o], 1);
            gfx_draw_res(1, 0, cur * 0x28, (int)g_res_base_hud + 0x49, 0);
            text_draw_centred(0x1b, cur * 0x28, 0x28, g_menu_entries[cur], 1);
            gfx_page_copy_region(g_draw_page, 0, o * 0x28, 0x40, 0x28);
            gfx_page_copy_region(g_draw_page, 0, cur * 0x28, 0x40, 0x28);
        }
        if (!mouse_poll_buttons()) continue;
        w = 0x28; /* STANDIN: the row height as a named local, reused as the divisor, an argument and the product */
        o = old;
        old = g_mouse_col / w;
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res(0, 0, o * 0x28, (int)g_res_base_hud + 0x49, 0);
        text_draw_centred(0x1b, o * 0x28, w, g_menu_entries[o], 1);
        w *= old;
        gfx_draw_res(2, 0, w, (int)g_res_base_hud + 0x49, 0);
        text_draw_centred(0x1b, w, 0x28, g_menu_entries[old], 1);
        gfx_page_copy_region(g_draw_page, 0, o * 0x28, 0x40, 0x28);
        gfx_page_copy_region(g_draw_page, 0, w, 0x40, 0x28);
        switch (g_mouse_col / 0x28) {
        case 0:
            rest_party();
            while (mouse_poll_buttons()) ;
            break;
        case 1:
            g_spellbook_palette_bright = 0;
            px = g_held_item;
            pb = g_held_item_flag;
            cursor_set_held_item(-1, 0);
            if (spellbook_screen_priest()) {
                g_frame_recapture = 0;
                view_redraw_screen();
                gfx_set_draw_page(g_draw_page);
                res_sprite_free(img);
                img = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
                pal_load(g_palette, 0, (char *)g_palette_set, "COLORS", 0x100);
                redraw = 1;
                pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            }
            cursor_set_held_item(px, pb);
            break;
        case 2:
            g_spellbook_palette_bright = 0;
            px = g_held_item;
            pb = g_held_item_flag;
            cursor_set_held_item(-1, 0);
            if (spellbook_screen_mage()) {
                g_frame_recapture = 0;
                view_redraw_screen();
                gfx_set_draw_page(g_draw_page);
                res_sprite_free(img);
                img = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
                pal_load(g_palette, 0, (char *)g_palette_set, "COLORS", 0x100);
                redraw = 1;
                pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            }
            cursor_set_held_item(px, pb);
            break;
        case 3:
            redraw = 1;
            automap_screen(0);
            break;
        case 4:
            if (save_screen_load() == 1) ui_msg_panel((int)g_restore_failed);
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(img);
            img = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        case 5:
            g_level_save_inhibit = 0;
            level_save_work(g_level);
            g_level_save_inhibit = 1;
            if (save_screen_save() == 1) ui_msg_panel((int)g_save_no_space);
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(img);
            img = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        case 6:
            if (ui_confirm_dialogue(g_quit_prompt)) {
                game_exit(-1);
                break;
            }
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(img);
            img = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        case 7:
            options_screen();
            options_save();
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(img);
            img = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        }
    }
    gfx_set_draw_page(g_draw_page);
    gfx_draw_image(0, 0, 0, img);
    res_sprite_free(img);
    gfx_page_copy_region(g_draw_page, 0, 0, 0x40, 0x140);
    ui_click_flush();
    g_level_save_inhibit = 0;
    g_menu_request = 0;
    g_ui_screen = save;
    clock_state_pop();
    g_pause_requested = 0;
}

/* ---- module data _DATA 00056098-0005669c (docs/data/dataown.CODE2.csv: inferred), generated by tools/data2c.py */
char *g_rest_learned_fmt = "%s LEARNED ";
char *g_rest_hours_fmt = "RESTED %d HOURS %d MINUTES";
char *g_rest_minutes_fmt = "RESTED %d MINUTES";
char *g_spell_level_fmt = "LEVEL %d";
char *g_spell_max_fmt = "(%d MAX)";
char *g_rest_too_many_monsters = "You cannot rest here...too many monsters about";
char *g_dos_dir_error = "Problem with dos directory functions.";
char *g_quick_save_failed = "Could not quick save";
char *g_quick_save_no_space = "Game not quick saved ... check to make sure you have enough disk space.";
char *g_quick_restore_failed = "Could not quick restore";
char *g_restore_no_space = "Could not restore...not enough disk space.";
char *g_restore_failed = "Could not restore game.";
char *g_save_no_space = "Game not saved ... check to make sure you have enough disk space.";
char *g_quit_prompt = "do you wish to quit?";
char *g_rest_heal_prompt = "Do you want spell casters to heal the party?";
char *g_rest_poisoned_prompt = "party members are poisoned...continue resting?";
char *g_rest_diseased_prompt = "party members are diseased...continue resting?";
char *g_options_save_failed = "cannot save game options";
char *g_done = "done";
char *g_min = "MIN";
char *g_max = "MAX";
char *g_save_slot_empty = "EMPTY";
char *g_menu_entries[8] = { "rest", "pray", "memorize", "automap", "load", "save", "quit", "options" };
char *g_option_labels[10] = {
    "Double Click Speed", "Floors", "Ceiling", "Sky", "Sprite Dithering", "Distancing", "Sound", "Music", "Palette Intensity", "Step Movement"
};
char *g_game_opt_name = "GAME.OPT";
unsigned char g_pad_0005613c[3] = { 0, 0, 0 };   /* no name in the sources */
unsigned char g_mage_max_level_by_int[20] = { 0, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9 };
unsigned char g_mage_max_spells_by_int[13] = { 9, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7 };   /* only other modules name it: bytes */
unsigned char g_priest_bonus_by_wis[168] = {
    9, 9, 0xb, 0xb, 0xe, 0x12, 0x12, 0x12, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0,
    2, 0, 0, 0, 0, 0, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0,
    2, 2, 0, 0, 0, 0, 0, 0, 2, 2, 1, 0, 0, 0, 0, 0,
    2, 2, 1, 1, 0, 0, 0, 0, 3, 2, 1, 2, 0, 0, 0, 0,
    3, 3, 1, 3
};
unsigned char g_spell_slots[2] = { 0 };
unsigned char g_spell_slots_l3 = 0;
unsigned char g_spell_slots_tail[5] = { 0, 0, 0, 0, 0 };   /* no name in the sources */
unsigned char g_mage_slots[160] = {
    1, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0,
    2, 1, 0, 0, 0, 0, 0, 0, 3, 2, 0, 0, 0, 0, 0, 0,
    4, 2, 1, 0, 0, 0, 0, 0, 4, 2, 2, 0, 0, 0, 0, 0,
    4, 3, 2, 1, 0, 0, 0, 0, 4, 3, 3, 2, 0, 0, 0, 0,
    4, 3, 3, 2, 1, 0, 0, 0, 4, 4, 3, 2, 2, 0, 0, 0,
    4, 4, 4, 3, 3, 0, 0, 0, 4, 4, 4, 4, 4, 1, 0, 0,
    5, 5, 5, 4, 4, 2, 0, 0, 5, 5, 5, 4, 4, 2, 1, 0,
    5, 5, 5, 5, 5, 2, 1, 0, 5, 5, 5, 5, 5, 3, 2, 1,
    5, 5, 5, 5, 5, 3, 3, 2, 5, 5, 5, 5, 5, 3, 3, 2,
    5, 5, 5, 5, 5, 3, 3, 3, 5, 5, 5, 5, 5, 4, 3, 3
};
unsigned char g_cleric_slots[160] = {
    1, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0,
    2, 1, 0, 0, 0, 0, 0, 0, 3, 2, 0, 0, 0, 0, 0, 0,
    3, 3, 1, 0, 0, 0, 0, 0, 3, 3, 2, 0, 0, 0, 0, 0,
    3, 3, 2, 1, 0, 0, 0, 0, 3, 3, 3, 2, 0, 0, 0, 0,
    4, 4, 3, 2, 1, 0, 0, 0, 4, 4, 3, 3, 2, 0, 0, 0,
    5, 4, 4, 3, 2, 1, 0, 0, 6, 5, 5, 3, 2, 2, 0, 0,
    6, 6, 6, 4, 2, 2, 0, 0, 6, 6, 6, 5, 3, 2, 1, 0,
    6, 6, 6, 6, 4, 2, 1, 0, 7, 7, 7, 6, 4, 3, 1, 0,
    7, 7, 7, 7, 5, 3, 2, 0, 8, 8, 8, 8, 6, 4, 2, 0,
    9, 9, 8, 8, 6, 4, 2, 0, 9, 9, 9, 8, 7, 5, 2
};
unsigned char g_paladin_slots[160] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0,
    2, 1, 0, 0, 0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0,
    2, 2, 1, 0, 0, 0, 0, 0, 3, 2, 1, 0, 0, 0, 0, 0,
    3, 2, 1, 1, 0, 0, 0, 0, 3, 3, 2, 1, 0, 0, 0, 0,
    3, 3, 3, 1, 0, 0, 0, 0, 3, 3, 3, 2, 0, 0, 0, 0,
    3, 3, 3, 3, 0, 0, 0, 0, 3, 3, 3, 3
};
struct LBOX g_spellbook_list_pos[6] = { 0xf, 8, 0xf, 0x6e, 0xf, 0xd4, 0xe1, 8, 0xe1, 0x6e, 0xe1, 0xd4 };
int g_priest_spells_per_level[1][8] = { 7, 6, 5, 4, 4, 2 };
int g_mage_spells_per_level[8] = { 7, 6, 10, 4, 2, 6 };
unsigned char g_spellbook_palette_bright = 0;
char g_save_slot_names[551] = "QUICKSAVE";
int g_rest_enclosed = 0;
char g_save_dir_template[16] = "SAVE??\\SAVE.DAT";
/* ---- end of module data _DATA */
