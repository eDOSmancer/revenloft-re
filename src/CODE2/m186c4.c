#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
int g_ui_saved_panel_right;
int g_ui_saved_panel_left;
/* BSS end */
/* Module: spell_item_expire, spell_effect_expire, party_expire_effects, missile_launch, missile_remove, missile_hit_monsters, missile_hit_party,
   missile_play_sound, spell_pick_direction, spell_monster_at_point, spell_pick_monster, party_give_item_or_drop, spell_conjure_hand_item, spell_play_fx,
   spell_apply_cure, spell_cast_on_member, ui_hide_side_panels, ui_restore_side_panels, spell_party_buff, spell_invisibility, spell_pray_boost,
   spell_study_boost, spell_lock_door, spell_knock, spell_dispel_magic, spell_wizard_eye, spell_death_spell, spell_ray_fan,
   spell_flame_strike, spell_turn_undead, spell_mark_undead_visible, spell_cast
   Module file (tools/modfile.py, round 23): not a verified module; the build splices the functions that match here.
   */
/* ---- from src/CODE2/f186c4.c */
/* spell_item_expire @ 000186c4 */
#include "chars.h"
#define g_member0_hand0 (*(short *)((char *)&g_party + 92)) /* STANDIN: view, g_party + 0x5c */
#define g_member0_hand1 (*(short *)((char *)&g_party + 94)) /* STANDIN: view, g_party + 0x5e */
extern short g_spell_item_ids[];
extern void hud_clear_hand(int, int);
void spell_item_expire(int i, int k)
{
    if (g_party[i].inv[14] == g_spell_item_ids[k]) hud_clear_hand(i, 0);
    if (g_party[i].inv[15] == g_spell_item_ids[k]) hud_clear_hand(i, 1);
}

/* ---- from src/CODE2/f1871c.c */
/* spell_effect_expire @ 0001871c: spell effect e of member who wears off: toggle its bit, post "<name>'s <effect> wears off.", clear its duration and undo the effect */
#include <string.h>
#include <stdio.h>
#define M000718e0_iO ((struct CHR *)&g_party)
#pragma pack(1)
struct CHR { char name[0x35]; unsigned char b35; char p36[0xed]; int strength_boost; unsigned char f127; char p128[0xa]; int effects; int dur[0x22]; int giant_strength_saved; char p1c2[0x28]; int absorb_extra; char p1ee[4]; int unk_1f2; char rest[0x52]; };
#pragma pack()
 extern char g_text_buf[], *g_effect_possessive_fmt, *g_effect_wears_off; extern unsigned char g_portrait_dirty; /* STANDIN: g_portrait_dirty (the four portrait-redraw flags) is declared as a scalar byte and indexed as (&g_portrait_dirty)[k]: under -oa a function that stores it only as a scalar (ui_hide_side_panels, ui_restore_side_panels, ...) gets its zero-savings memory node, one that takes its address gets none - as with the old per-file array / scalar declarations */
extern int g_light_boost, g_see_illusions_count; extern short g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count;
extern void res_string_get(char *, int), hud_msg_post(char *), shade_set_boost(int), member_add_strength(int, int);
void spell_effect_expire(int who, unsigned e)
{
    M000718e0_iO[who].effects ^= 1 << e;
    sprintf(g_text_buf, g_effect_possessive_fmt, M000718e0_iO[who].name);
    res_string_get(g_text_buf + strlen(g_text_buf), e + 0x24c);
    strcat(g_text_buf, g_effect_wears_off);
    hud_msg_post(g_text_buf);
    (&g_portrait_dirty)[who] = 1;
    M000718e0_iO[who].dur[e] = 0;
    switch (e) {
    case 1:
    case 10:
        shade_set_boost(g_light_boost);
        break;
    case 6:
        M000718e0_iO[who].unk_1f2--;
        break;
    case 11:
        M000718e0_iO[who].absorb_extra = 0;
        break;
    case 12:
        member_add_strength(who, -M000718e0_iO[who].strength_boost);
        break;
    case 13:
        M000718e0_iO[who].b35 -= M000718e0_iO[who].f127;
        break;
    case 17:
        g_see_illusions_count--;
        break;
    case 18:
        g_detect_undead_count--;
        break;
    case 20:
        (&g_portrait_dirty)[0] = 1;
        (&g_portrait_dirty)[1] = 1;
        (&g_portrait_dirty)[2] = 1;
        (&g_portrait_dirty)[3] = 1;
        g_detect_magic_count--;
        break;
    case 21:
        (&g_portrait_dirty)[0] = 1;
        (&g_portrait_dirty)[1] = 1;
        (&g_portrait_dirty)[2] = 1;
        (&g_portrait_dirty)[3] = 1;
        M000718e0_iO[0].effects &= ~0x200000;
        M000718e0_iO[1].effects &= ~0x200000;
        M000718e0_iO[2].effects &= ~0x200000;
        M000718e0_iO[3].effects &= ~0x200000;
        break;
    case 23:
        member_add_strength(who, -M000718e0_iO[who].giant_strength_saved);
        break;
    case 25:
        g_detect_enemies_count--;
        break;
    }
}

#undef M000718e0_iO
#pragma pack()
/* ---- from src/CODE2/f1893c.c */
extern void spell_item_expire(int i, int k); /* module prototype */
extern void spell_effect_expire(int who, unsigned e); /* module prototype */
/* party_expire_effects @ 0001893c: expire the party's timed effects (spell durations, hunger, condition timers) (one char base for the character record keeps the stores in source order) */
#include "dice.h"
#define M000718e0_iO ((char *)&g_party)
extern int clock_game_ticks(void), member_base_strength(int); extern void member_add_strength(int, int);
#define g_member0_item_effects (*(int *)((char *)&g_party + 450)) /* STANDIN: view, g_party + 0x1c2 */
 extern int g_member0_item_timer0, g_member0_timer_1ee, g_member0_effect_timer0; 
#define CH(sym, k) (*(int *)((char *)&sym + (k) * 0x248))
#define CHJ(sym, k, j) (*(int *)((char *)&sym + (k) * 0x248 + (j) * 4))
void party_expire_effects(void)
{
    int now, k, j, r;
    now = clock_game_ticks();
    for (k = 0; k < 4; k++) {
        if (*(unsigned short *)(M000718e0_iO + k * 0x248 + 0x10) >= 0x4000) continue;
        if ((*(int *)(M000718e0_iO + (k) * 0x248 + 0x1c2))) {
            for (j = 0; j < 9; j++) {
                if ((*(int *)(M000718e0_iO + (k) * 0x248 + (j) * 4 + 0x1c6)) && (*(int *)(M000718e0_iO + (k) * 0x248 + (j) * 4 + 0x1c6)) <= now) {
                    (*(int *)(M000718e0_iO + (k) * 0x248 + 0x1c2)) ^= 1 << j;
                    (&g_portrait_dirty)[k] = 1;
                    (*(int *)(M000718e0_iO + (k) * 0x248 + (j) * 4 + 0x1c6)) = 0;
                    spell_item_expire(k, j);
                }
            }
        }
        if ((*(int *)(M000718e0_iO + (k) * 0x248 + 0x1ee)) && (*(int *)(M000718e0_iO + (k) * 0x248 + 0x1ee)) <= now) {
            member_add_strength(k, 1);
            (*(int *)(M000718e0_iO + (k) * 0x248 + 0x1ee)) = 0;
            if (member_base_strength(k) != *(unsigned char *)(M000718e0_iO + k * 0x248 + 0x32)) {
                r = FUN_0002c328(2, 4, 0, 0) * 0x2a30;
                (*(int *)(M000718e0_iO + (k) * 0x248 + 0x1ee)) = clock_game_ticks() + r;
            }
        }
        if ((*(int *)(M000718e0_iO + (k) * 0x248 + 0x132))) {
            for (j = 0; j < 0x1a; j++) {
                if ((*(int *)(M000718e0_iO + (k) * 0x248 + (j) * 4 + 0x136)) > 0 && (*(int *)(M000718e0_iO + (k) * 0x248 + (j) * 4 + 0x136)) <= now) spell_effect_expire(k, j);
            }
        }
    }
}

#undef M000718e0_iO
#undef CH
#undef CHJ
/* ---- from src/CODE2/f18a80.c */
#define CHR T3_CHR
/* MATCH (round 27): alone and in module 0x186c4. The sound bank pointer g_snd_base_combat is read as an int there (as in four other files), so the sum is an int add cast to char * at the call: the pointer-typed add made the 10.0a/2002 allocator keep EDX off its load (ECX given first, then the cell sum and the face took ECX too); the caster clear stores f14a before f15a */
/* Round 18 (module 0x186c4): 9 -> 4 lines: the caster clear stores the record fields first and the redraw flag g_portrait_dirty[who] last (as the listing does). Left: the sound-call register tie below; levers tried: m declared first, m in the inner block (no change). */
/* [2026-11-09: declaration order from an automatic sweep, 143 diff lines with -3s -ox -oe -oa -ot -w0] */
/* NEAR MISS (module 0x186a0.. is -oa, as spell_effect_expire), 1 register: under -3s -ox -oe -oa -ot everything matches except the sound call, where the original loads t into edx and g_snd_base_combat into eax (mov eax,[mem], 1 byte shorter), here the other way round. Operand orders, || grouping, declaration order tried */
/* missile_launch @ 00018a80: launch projectile type t from (x, y) in direction dir, cast by member who (0..3, or a creature): fill the next missile slot, play its sound when audible, step it out of the caster's square, and for a party caster clear the cast state */
#include <stdlib.h>
#include "world.h"
#define M000718e0_iO ((struct CHR *)&g_party)
union FX { int v; struct { unsigned short f; short i; } s; };
struct MS { int a, b, dir; unsigned short cell, type; short timer, w12; unsigned short unk_bit0 : 1, st : 2, face : 3, f6 : 4, unk_bit10 : 1, own : 3, b14 : 2; };
struct CELL { unsigned short lo : 6, seen : 1, rest : 9; };
struct CHR { char p0[0x132]; unsigned short st; char p134[0x16]; int f14a; char p14e[0xc]; int f15a; char rest[0xea]; };
extern struct MS g_missiles[]; extern struct CELL g_level_map[]; 
extern int g_missile_count, g_party_x, g_party_y, g_snd_base_combat; extern unsigned char g_world_active, g_portrait_dirty; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
extern void party_break_invisibility(int), snd_sfx_queue(char *, int, int, int), missile_step(struct MS *, int), clock_state_push(int), view_render_frame(void), hud_draw_view_frame(void), gfx_present_page(void), clock_state_pop(void);
extern int move_point_near_party(unsigned, unsigned);
void missile_launch(int t, int dir, int who, union FX x, union FX y)
{
    int snd[9] = { 27, 54, 43, 13, 29, 58, 56, 56, 27 }; struct MS *m;
    party_break_invisibility(who);
    if (g_missile_count < 0x96) {
        m = &g_missiles[g_missile_count];
        m->a = x.v;
        m->b = y.v;
        m->dir = dir;
        m->cell = x.s.i * B00075618_b1.width + y.s.i;
        m->type = t;
        m->timer = 0;
        m->f6 = 0;
        m->own = who;
        if (t == 8) m->w12 = ((unsigned)rand() * 10 >> 15) + 0x14;
        g_missile_count++;
        m->st = 0;
        if ((who >= 0 && who < 4) || g_level_map[m->cell].seen || (abs(m->a - g_party_y) < 10 && abs(m->b - g_party_x) < 10))
            snd_sfx_queue((char *)(g_snd_base_combat + snd[t]), 0xff, 0, 1);
        dir += 0x16;
        if (dir >= 0x168) dir -= 0x168;
        if (dir < 0) dir += 0x168;
        m->face = 8 - dir / 0x2d;
        if (t != 8) {
            while (move_point_near_party(m->a, m->b)) {
                missile_step(m, 0);
                if (m->st) break;
            }
        }
        if (m->st) {
            clock_state_push(0);
            dir = g_world_active;
            g_world_active = 0;
            view_render_frame();
            hud_draw_view_frame();
            gfx_present_page();
            g_world_active = dir;
            clock_state_pop();
        }
        if (who >= 0 && who < 4) {
            M000718e0_iO[who].f14a = 0; M000718e0_iO[who].f15a = 0; M000718e0_iO[who].st &= 0xfddf; (&g_portrait_dirty)[who] = 1;
        }
    }
}

#undef CHR
#undef M000718e0_iO
/* ---- from src/CODE2/f18c88.c */
#define M000748ec_bk ((struct SP *)g_missiles)
/* missile_remove @ 00018c88: unload spell slot i */
void *memmove(void *, const void *, unsigned);
extern void sys_fatal(const char *);
extern char *g_missile_unload_error; extern int g_missile_count;
struct SP { char b[0x16]; }; 
void missile_remove(int i)
{
    if (i >= g_missile_count) sys_fatal(g_missile_unload_error);
    memmove(&M000748ec_bk[i], &M000748ec_bk[i + 1], (g_missile_count - 1 - i) * 0x16);
    g_missile_count--;
}

#undef M000748ec_bk
/* ---- from src/CODE2/wip/f18cf4.c */
/* Round 46: 35 -> 9 instruction lines in module 0x186c4 (886/889 to the last ret: 2 bytes short). The class block `if (4 == cls[k]) mult = lvl[k]` read six per-field symbols (g_member0_class0/6/7, g_member0_level/2/4); as members of the one record `g_party[c]` (include/records.h struct party_member) the block and everything the round-45 note listed as slot differences is equal. The item (struct item_type *it) and monster-type (struct monster_type *t, .rad / .imm / .f3a) records are code-neutral here. Left, the tail only: after the roll the original moves the result (`mov edx,eax`), keeps d in edx and uses eax for p->type and the type index; ours keeps d in eax and uses edx. Tried: the tail value in hit / mult / c / xlo / type / yhi (19 / 50 / 39 / 27 / 9 / 9), a (short) cast on the hp read (9), declaration climb 42 + pair swaps 91 (all 9). */
/* Round 49 (1 compile, read): the 9 lines are the damage variable d of the dice branch: EDX in the original (`mov edx,eax` after FUN_0002c328, `movsx edx` for the hp override, `push edx`), EAX here, with p->type then in EDX; the monster-table reads are [edi + 0x14d8e] (offset register + table symbol) in the original. Not traced further this round. */
/* NEAR MISS (round 45, module 0x186c4 -oa, 35 instruction lines, 888/889): structure equal to the original (docs/data/r44/sd.py: 5 lines). Left: (1) in the last else branch the original copies the roll to edx at once (`mov edx,eax`) and tests p->type in eax; ours keeps the damage in eax and the type temp in edx; (2) frame slots: original [esp+4] mult, +8 r, +0xc ylo, +0x10 the stepped &g_monsters[i], +0x14 dice, +0x18 t; ours +4 the stepped address, +8 t, +0xc mult, +0x10 r, +0x14 ylo, +0x18 dice. Tried (14 compiles + a 42-order declaration climb, no gain): own variable for the tail damage at function scope (45 lines) and block scope (35), own variable for the radius (77, changes structure), operand swap of the 0x58 test, the two declaration orders read off the frame (44). protoscan: callees clean (dice.h in force). */
/* NEAR MISS (round 23, module 0x186c4 -oa, 91 worklist lines) a. first difference: frame 0x20 vs 0x1c and the record address: ours steps a pointer o (edi), the original multiplies i*0x16 at each use (imul ebx,ebp,0x16); decision: the stepped pointer o is not in the source - the calls take &g_monsters[i]. c. done (1 real): 91 -> 45 lines, size -25 -> -1; left: one extra register copy (mov edx,eax) and registers. 865/889 under -3s -oaimert -oe -s (module 0x186c4 is -oa; without -ol: the original multiplies i*0x16 at every use and keeps i in ebp, no strength reduction; under -ox -oe -oa -ot SHAPE 93/152 lines), SHAPE 27, 130 byte lines (was 903/889, SHAPE 74, 162 under -oimert). Structural round 2026-11-10, from the original: (1) the monster-type flag tests are test byte ptr [t + 0x32], k: the flags are an int (*(int *)(t + 0x32) & k, as in the matched spell_flame_strike; a uchar & k compiles to and/movzx/test) - fixed; (2) d = t[0x16] is read after the type test - fixed. Left: (a) cases 2 and 3 (both & 9) are two code blocks in the original (with eax/edx swapped), ours merges them into one (the 24 bytes); the operand order in case 3 does not separate them; (b) ((unsigned char *)g_item_types) + type * 0x41 is shl/add there, imul here (cost choice under register pressure; &((unsigned char *)g_item_types)[...] same); (c) frame slots of mult/r and register choice in the dice block. */
/* earlier note: 903/889, 461 lines (first draft, new candidate): flow from the listing (dice of the projectile type, thrower class multiplier, bounding box test with unsigned compares, per-type immunity switch 0..6, thrown item path); left: the original indexes g_monsters by i (ebp, imul i*0x16 each time) and keeps a separate walking pointer at [esp+0x10]; frame 7 slots (type*0x45 temp, mult, r, ylo, o, dice, t); here the loop is strength-reduced */
/* [2026-11-09: declaration order from an automatic sweep, 440 diff lines with -3s -oimelr -oe -s -w0] */
/* missile_hit_monsters @ 00018cf4: projectile p hits the monsters it overlaps: weapon damage (f != 0, rolled from the projectile's dice, multiplied for the thrower's class) or the item's damage; 0 when something was hit */
#include "world.h"
struct PRJ { int row, col; short c8, ca; unsigned short cell, type; short timer, w12; unsigned short lo : 11, owner : 3, st : 2; };
/* local O: struct monster */
extern struct monster g_monsters[100];  extern unsigned char *g_monster_types, g_missile_dice[];
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)

extern int FUN_0002c328(int, int, int, int), item_is_throwable(int); extern void combat_damage_monster(void *, unsigned char *, int, int, int);
#pragma aux FUN_0002c328 modify [ebx ecx edx];
/* Round 54 (10 compiles + trace + forced order): the tail is a tie t149 (the FUN_0002c328 result) / t115 (the p->type reload), both 802; forced t115 first the function matches (build/var/r54/ff.sh). tw.py: insert 803..1887 at 14 / 28 or <= 802 at 93 / 95 (between the named nodes type and dice). Tried: damage into its own variable (block: 9, function: 17), the radius in its own variable rd at eight declaration places (9-32). */
int missile_hit_monsters(struct PRJ *p, int f)
{
    int hit; int d; int xlo; struct monster_type *t; int yhi; struct item_type *it; int xhi; int type; int mult; int r; unsigned char *dice; int ylo; int i; int c;
    r = 1;
    if (f) {
        dice = g_missile_dice + p->type * 4;
        c = p->owner;
        if (c == 4) mult = 3;
        else {
            if (4 == M000718e0_iO[c].cls[0]) mult = M000718e0_iO[c].level[0];
            if (4 == M000718e0_iO[c].cls[1]) mult = M000718e0_iO[c].level[1];
            if (M000718e0_iO[c].cls[2] == 4) mult = M000718e0_iO[c].level[2];
        }
    }
    for (i = 0; i < B00075618_b1.n_monsters; i += 1) {
        if (g_monsters[i].dead) continue;
        yhi = g_monsters[i].col;
        xhi = g_monsters[i].row;
        ylo = yhi;
        xlo = xhi;
        type = g_monsters[i].type;
        t = &((struct monster_type *)g_monster_types)[type];
        if (type >= 0x22 && 0x50 != type) continue;
        d = t->radius;
        ylo -= d; yhi = yhi + d; xlo -= d; xhi = xhi + d;
        if ((unsigned)p->col < (unsigned)ylo || (unsigned)yhi < (unsigned)p->col || (unsigned)xlo > (unsigned)p->row || (unsigned)xhi < (unsigned)p->row) continue;
        if (f) {
            hit = 1;
            switch (p->type) {
            case 0: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 0x21) hit = 0; break;
            case 1: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 3) hit = 0; break;
            case 2: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 9) hit = 0; break;
            case 3: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 9) hit = 0; break;
            case 4: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 0x21) hit = 0; break;
            case 5: case 6: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 1) hit = 0; break;
            }
            if (hit) {
                d = FUN_0002c328(dice[0], dice[1], dice[2], 0);
                if (dice[3]) d *= mult;
                combat_damage_monster(&g_monsters[i], (unsigned char *)t, i, d, 0);
            }
            r = 0;
        } else {
            it = &ITEMS[p->type];
            r = 0;
            if (p->type == 0x5a) {
                d = FUN_0002c328(it->dmg_dice, it->dmg_sides, it->dmg_add, 0);
                combat_damage_monster(&g_monsters[i], (unsigned char *)t, i, d, 1);
                if (!(((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 3)) combat_damage_monster(&g_monsters[i], (unsigned char *)t, i, 0x14, 0);
                p->st = 1;
            } else if (item_is_throwable(p->type) && it->dmg_dice) {
                d = FUN_0002c328(it->dmg_dice, it->dmg_sides, it->dmg_add, it->enchantment);
                { int cq; cq = d; d = cq; } /* STANDIN: copy out and back, +savings on the roll web d so the p->type reload wins the 802 tie (EAX/EDX as in the original) */
                if (p->type == 0x58 && (((struct monster_type *)g_monster_types)[g_monsters[i].type].flags & 0x20)) {
                    p->st = 1;
                    d = g_monsters[i].hp;
                }
                combat_damage_monster(&g_monsters[i], (unsigned char *)t, i, d, 1);
            }
        }
    }
    return r;
}

#undef M000718e0_iO

/* ---- from src/CODE2/wip/f19070.c */
/* NEAR MISS (round 40: unchanged, 146 masked lines. Re-read: frame y0 [0], x0 [4], mult [8], flag [0xc], i [0x10]; x1 ebp, y1 ebx; the owner's class reads go through edx. The int flag word *(int *)(g_party + i * 0x248 + 0x132) & 0x80000 (the module's own view of the status word, recipe 43) gives the original's test byte ptr [ebp+0x134],8 but moves the slots (mult [0], i [4], x0 [8], y0 [0xc], flag [0x10]; 232 masked lines) - still not kept, apply with the slot fix. Declaration orders (6) and the orders of the four bound initialisers (6) do not move x0/y0/mult; tietrace on the int-flag form: class C, x1 (t10) ties with y1, t21, t24, t27 at savings 692 and takes edx after t21/t24 (the owner offsets) took ebp; no forced order of that group gives the original (best 230).) */
#define CHR T6_CHR
#define MS T6_MS
/* Structural round 2026-11-10 (module 0x186c4, -oa; same result under flags.csv): with registers and slots masked the only real difference is the fire-ward test, test byte ptr [ch + 0x134], 8 in the original: an int flag word (recipe 43), *(int *)(g_party + i * 0x248 + 0x132) & 0x80000. That form gives the original instruction (SHAPE 16 -> 13) but moves the bound variables to other frame slots (100 -> 108 byte lines, size +4 -> -5), so by the acceptance rule it is not kept; apply it together with the slot fix. The rest is the allocation of x0/y0/x1/y1/mult described below. */
/* NEAR MISS (733/730): logic and order right; left: register/stack allocation of the bounds (original: y0/x0 spilled to [esp]/[esp+4], mult [esp+8], x1/y1 in ebp/ebx; here x1/y1 in edx/esi and the slots permuted) and the class/level reads (original keeps the owner in eax and rereads through edx) */
/* Round 52: the resistance flag is bit 0x80000 of the int at +0x132 (the flag word combat_monster_attack tests with 0x4000): the original tests it as `test byte ptr [ebp + 0x71a14], 8` (an int & K narrowed, recipe 43), the char read gave mov al / and al,8 / movzx / test: 764 -> 756/730 (+2 filler), structural lines 35 -> 33. The rest of the gap is frame-slot encoding: y0 [esp] / mult [esp+8] in the original, mult [esp] here (declaration climb: no order moves it, recipe 170: weighted references), i a memory counter at [esp+0x10] in both. */
/* missile_hit_party @ 00019070: missile m reaches the party square: spell missiles (kind != 0) roll their dice (scaled by the caster level for level-based spells, weaker against fire resistance), thrown objects roll the item damage; Vladislav is never hit */
#include "world.h"
struct MS { unsigned a, b; int dir; unsigned short cell, type; short timer, w12; unsigned short unk_bit0 : 1, st : 2, face : 3, fr : 3, hit : 1, unk_bit10 : 1, own : 3, b14 : 2; };
struct DICE { unsigned char n, s, a, mul; };
struct CHR { char p0[0x10]; unsigned short st; char p12[3]; signed char cls[3]; char p18[8]; short lvl[3]; char p26[0x16]; short mem[0x7c]; };
  

#include "dice.h"
#define g_missile_dice ((struct DICE *)g_missile_dice)
#define M000718e0_iO ((char *)&g_party)
#define M000755d0_ao ((unsigned )g_party_x)
#define M000755d4_ak ((unsigned )g_party_y)
extern int party_find_npc(char *), party_wears_ring(int, int), combat_saving_throw_spell(int, int); extern void combat_damage_member(int, int);
#define CH(i) ((struct CHR *)(M000718e0_iO + (i) * 0x248))
#undef g_missile_dice
#undef M000718e0_iO
#define g_member0_effects_hi (*(int *)((char *)&g_party + 308)) /* STANDIN: view, g_party + 0x134 */
#define g_member0_flags (*(unsigned short (*)[])((char *)&g_party + 16)) /* STANDIN: view, g_party + 0x10 */
 
#define M000718e0_iO ((struct party_member *)&g_party)
void missile_hit_party(struct MS *p, int f)
{
    unsigned char *dice; int off; int c, mult, k, d, w;
    unsigned xlo, xhi, yhi, ylo;
    xlo = xhi = M000755d0_ao;
    ylo = yhi = M000755d4_ak;
    if (f) {
        c = p->type;
        dice = g_missile_dice + c * 4;
        c = p->own;
        if (c == 4) mult = 3;
        else if (c == 7) mult = 5;
        else {
            if (M000718e0_iO[c].cls[0] == 4) mult = M000718e0_iO[c].level[0];
            if (M000718e0_iO[c].cls[1] == 4) mult = M000718e0_iO[c].level[1];
            if (M000718e0_iO[c].cls[2] == 4) mult = M000718e0_iO[c].level[2];
        }
    } else if (p->type == 0x59 || p->type == 0x57) {
        p->hit = 0;
        return;
    }
    xlo -= 0x8fa0;
    ylo -= 0x8fa0;
    xhi += 0x8fa0;
    yhi += 0x8fa0;
    if (p->b < xlo || xhi < p->b || p->a < ylo || yhi < p->a) return;
    for (k = 0, off = 0; k < 4; k++, off += 0x248) {
        if (*(unsigned short *)((char *)&g_member0_flags + off) & 0xf240) continue;
        if (party_find_npc("VLADISLAV") == k) continue;
        if (f) {
            w = 0;
            d = FUN_0002c328(dice[0], dice[1], dice[2], 0);
            if (dice[3]) d = mult * d;
            if (p->type == 0) {
                if (party_wears_ring(k, 0x44) || (*(int *)((char *)&g_member0_effects_hi + off) & 8)) {
                    d = mult * FUN_0002c328(dice[0], dice[1] - 2, dice[2], 0);
                    w = 2;
                } else w = 0;
            } else if (p->type == 1) {
                if (*(short *)((char *)&g_member0_hand0 + off) == 0x67 || *(short *)((char *)&g_member0_hand1 + off) == 0x67) {
                    d = mult * FUN_0002c328(dice[0], dice[1] - 2, dice[2], 0);
                    w = 2;
                } else w = 0;
            }
            if (combat_saving_throw_spell(k, w)) d /= 2;
            if (d) combat_damage_member(k, d);
        } else {
            if (ITEMS[p->type].dmg_dice) d = FUN_0002c328(ITEMS[p->type].dmg_dice, ITEMS[p->type].dmg_sides, ITEMS[p->type].dmg_add, 0);
            else d = FUN_0002c328(1, 2, 0, 0);
            combat_damage_member(k, d);
            p->hit = 0;
        }
    }
}


#undef CHR
#undef g_missile_dice
#undef M000718e0_iO
#undef M000755d0_ao
#undef M000755d4_ak
#undef MS
#undef CH
/* ---- from src/CODE2/wip/f19368.c */
/* Round 63 (lane AH): MATCH in the module compile. The c19368 form of round 62 (struct MS of the module, party y via the int view, party x as the short scalar) plus one reused difference local d for the two abs() arguments (lane AF catalogue): one conflict node fewer, which puts the savings-6 group and the dx operands the original way. */
int abs(int);
#pragma intrinsic(abs)
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view, g_party_x + 0x2 */

void missile_play_sound(struct MS *m)
{
    int dy, dx, snd, d;
    { extern int g_view_param_a; int d; d = g_view_param_a; } /* STANDIN: dead reads of scalars this function does not use - zero-savings -oa memory nodes in the pass-1 conflict list, in place of the nodes the party cell words 0x755d2 / 0x755d6 had as globals of their own (they are views of the position ints) */

    d = ((short *)&m->a)[1] - ((short *)&g_party_y)[1]; /* STANDIN: one reused difference local d for both abs() arguments: one conflict node fewer (21 -> 20), decides the savings-6 / dx operand ties */
    dy = abs(d);
    d = ((short *)&m->b)[1] - g_party_col; /* STANDIN: second use of the reused difference local d (see above) */
    dx = abs(d);
    snd = -1;
    switch (m->type) {
    case 0: snd = 0x1c; break;
    case 1: snd = 0x37; break;
    case 4: snd = 0x1e; break;
    case 6: snd = 0x39; break;
    }
    if (m->own >= 4 && !g_level_map[m->cell].seen && (dy >= 10 || dx >= 10)) return;
    if (snd != -1) snd_sfx_queue((char *)(g_snd_base_combat + snd), 0xff, 1, 1);
}


/* ---- from src/CODE2/f19418.c */
/* spell_pick_direction @ 00019418: ask for a casting direction with the mouse */
extern void hud_msg_post(char *), hud_msg_draw(void), gfx_page_show_back(void), hud_msg_expire(void), ui_click_flush(void); extern int mouse_poll_buttons(void);
extern unsigned char g_opt_step_movement; extern char *g_cast_where_prompt; extern short g_mouse, g_mouse_col; extern int g_party_facing;
int spell_pick_direction(int mode)
{
    int x, y, r;
    if (g_opt_step_movement == 0) {
        hud_msg_post(g_cast_where_prompt);
        hud_msg_draw();
        gfx_page_show_back();
        do {
            while (mouse_poll_buttons()) ;
            while (!mouse_poll_buttons()) ;
            x = g_mouse;
            y = g_mouse_col;
        } while (x < 4 || x >= 0x104 || y < 0x20 || y >= 0x120);
        if (mode) {
            r = g_party_facing - (y - 0xa0) / 3;
            if (r < 0) r += 360;
            if (r >= 360) r -= 360;
        } else r = y - 0x20;
        hud_msg_expire();
        ui_click_flush();
    } else if (mode) r = g_party_facing;
    else r = 0x80;
    return r;
}

/* ---- from src/CODE2/f194e0.c */
/* Round 42: the scan loop indexes the button table by k (`+ k * 0x16`, recipe 127) instead of stepping an offset variable: the stepped register is the compiler's reduced induction, and the x / y parameter tie (round 28: class A at 958) falls the original way. Matches in module 0x186c4 (-oa). */
/* Round 37 (real 10.0a, module m186c4 -oa, 7 compiles): catalogue rewrites: b = BTN(page, off) reusing the loop's off (r109: n 34, 62 lines), a named page pg = g_draw_page ^ 1 (n 29, 88), nested if / continue for the button test, swapped x compares: 15 lines, n 35. */
/* NEAR MISS (round 22): 12 lines in module 0x186c4 (-oa), x/y parameter registers swapped (original x edi, y ebp). Tried: the module's struct monster for the entity kind (kept, same code). 1 real compile. */
/* Round 28 (real trace): class A. x (t1) and y (t3) tie at 958; forcing x first gives 0 lines (x EDI, y EBP). tiewhat: y's node created later (pre-sort 28 -> 0..14) or one node more at several positions. Real compiles: all declaration orders of n,k,off,b and a named p = g_draw_page ^ 1 (outside and inside the loop): no change (15) or worse. */
/* spell_monster_at_point near miss (221/221): only the registers of the two parameters are swapped (original x=EDI, y=EBP); declaration orders of the locals do not change it; 2026-11-09: all 32 comparison spellings in both x/y orders (y-first gives 6 lines), continue-style tests, param copies tried */
/* spell_monster_at_point @ 000194e0: find the topmost visible button of the current page under (x, y) */
extern int mon_type_is_hostile(int), view_sprite_screen_box(void *, int);
extern unsigned short g_view_draw_list;
#define g_draw_list0_order (*(unsigned short *)((char *)&g_view_draw_list + 10)) /* STANDIN: a name of its own in the original image, 10 bytes into g_view_draw_list */
extern int g_draw_page; extern unsigned short g_view_draw_count[], g_view_draw_list;
/* struct monster: defined above */
extern struct monster g_monsters[100];
#define BTN(page, off) ((char *)&g_view_draw_list + (page) * 0x2260 + (off))
int spell_monster_at_point(int x, int y)
{
    int n, k; char *b;
    for (n = g_view_draw_count[g_draw_page ^ 1] - 1; n >= 0; n--) {
        for (k = 0; k < g_view_draw_count[g_draw_page ^ 1]; k++) {
            if (*(unsigned short *)((char *)&g_draw_list0_order + (g_draw_page ^ 1) * 0x2260 + k * 0x16) == n) break;
        }
        b = BTN(g_draw_page ^ 1, k * 0x16);
        if (*(unsigned short *)(b + 8) == 0 && mon_type_is_hostile(g_monsters[*(unsigned short *)(b + 6)].type) && view_sprite_screen_box(b, 0)
            && x >= *(unsigned short *)(b + 0xe) && x < *(unsigned short *)(b + 0x10) && y >= *(unsigned short *)(b + 0x12) && y < *(unsigned short *)(b + 0x14))
            return *(unsigned short *)(b + 6);
    }
    return -1;
}

#undef BTN
/* ---- from src/CODE2/f195c0.c */
extern int spell_monster_at_point(int x, int y); /* module prototype */
#define MS T10_MS
/* Round 36 (spell_monster_at_point in module 0x186c4, real 10.0a, 8 compiles + replay): x / y tie at 958 (two compares each, as in the original); no single removal flips it; inserts at many places, or the cross-block temp t5 moved behind b; local declaration orders (120) do not. A return variable r (8 forms) changes the code (77-78 lines). */
/* spell_pick_monster @ 000195c0: let the player pick a visible creature with the mouse; -1 when none or cancelled (the mouse is struct MS at g_mouse, recipe 27: under the module's -oa separate shorts joined the conflict list and swapped x/y) */
extern void hud_msg_post(char *), hud_msg_draw(void), gfx_page_show_back(void), hud_msg_expire(void), ui_click_flush(void);
extern int mouse_poll_buttons(void), pf_key_peek(void);
#define g_draw_list0_kind (*(short *)((char *)&g_view_draw_list + 8)) /* STANDIN: a name of its own in the original image, 8 bytes into g_view_draw_list */
extern int g_draw_page; extern unsigned short g_view_draw_count[];  struct MS { short x, y, b; };
extern char *g_cast_no_monsters, *g_cast_pick_monster;
int spell_pick_monster(void)
{
    int k, off, r, done, x, y;
    for (k = 0, off = 0; k <= g_view_draw_count[g_draw_page ^ 1]; off += 0x16, k++) {
        if (*(short *)((char *)&g_draw_list0_kind + (g_draw_page ^ 1) * 0x2260 + off) == 0) break;
    }
    if (k == g_view_draw_count[g_draw_page ^ 1]) {
        hud_msg_post(g_cast_no_monsters);
        hud_msg_draw();
        return -1;
    }
    hud_msg_post(g_cast_pick_monster);
    r = -1;
    done = 0;
    hud_msg_draw();
    gfx_page_show_back();
    do {
        while (mouse_poll_buttons()) {
            if (pf_key_peek() == 0x1b) { done = 1; break; }
        }
        if (done) break;
        while (!mouse_poll_buttons()) {
            if (pf_key_peek() == 0x1b) { done = 1; break; }
        }
        if (done) break;
        if ((*(struct MS *)&g_mouse).b & 2) break;
        x = (*(struct MS *)&g_mouse).x;
        y = (*(struct MS *)&g_mouse).y;
        if (x >= 4 && x < 0x104 && y >= 0x20 && y < 0x120) {
            r = spell_monster_at_point(x, y - 0x20);
            if (r != -1) break;
        }
    } while (r == -1);
    hud_msg_expire();
    ui_click_flush();
    return r;
}

#undef MS
/* ---- from src/CODE2/f196e0.c */
/* party_give_item_or_drop @ 000196e0: give one of two items to party member i */
#include "chars.h"
extern void floor_item_drop(int, int, int, int, int, int, int);
extern int g_party_x, g_party_y;
#define SLOT(i,k) (*(short *)(CHAR_REC(i) + 0x40 + (k) * 2))
int party_give_item_or_drop(int a, int b, int c, int d, int flag, int i)
{
    int k, r;
    for (k = 0; k < 12; k++) {
        if (SLOT(i, k) == -1) {
            if (flag) { r = 0; SLOT(i, k) = a; }
            else { r = 1; SLOT(i, k) = b; }
            break;
        }
    }
    if (k == 12) {
        if (flag) { floor_item_drop(0x80, a, c, g_party_x, g_party_y, 1, 0); r = 0; }
        else { floor_item_drop(0x80, b, d, g_party_x, g_party_y, 1, 0); r = 1; }
    }
    return r;
}

#undef SLOT
/* ---- from src/CODE2/wip/f19790.c (round 66 lane BE) */
/* MATCH round 66 lane BE (module m186c4.c context, -3s -ox -oe -oa -ot -w0): 956/954 (the +2 is the alignment pad).
   Lane AU's pass-2 draft plus the frame-slot fix: the slot order of the memory locals h2 / ok2 / ret / c1 / c2 is the order of
   the last RoughSortTemps output (TempAllocBefore keeps 4-byte input order).  One copy out and back on ok2 raises its rough
   savings 9 -> 11 (= h2, h1; real 22 = h1 / h2: no register change); the tie is then decided by the temp ids, i.e. the
   declaration order: `int c1, c2, ok2, w, ok1, ret, y, y2` gives ok2, h2, ret, c1, c2 (searched with a replay of both rough
   sorts and of the pass-1 conflict sort over all 10! declaration orders, build/var/r66be/sim19*.py; 7 of 7 predicted orders
   MATCH in the real 10.0a).  Two copies (13) win ok2 a register (90 lines). */
/* spell_conjure_hand_item @ 00019790: party member i readies item `it` (a two-handed weapon 0x80, a shield 0xa5, else one hand): drop what the hands hold, set the hand slots, redraw both hand boxes and start the item's timer */
extern unsigned char party_slot_identified(int, int);
extern void party_set_slot_identified(int, int, int), hud_draw_hand_button(int, int, int);
extern struct open_container g_open_container[];
#define M000718e0_iO ((struct party_member *)&g_party)
int spell_conjure_hand_item(int it, int i, int snd, int bit, int k, int a, int b)
{
    unsigned h1, h2; int c1, c2, ok2, w, ok1, ret, y, y2; /* STANDIN: y / y2 name the two redraw x values (tail allocation order); ok2 declared after c2 and ahead of w / ok1 (ids: the h2 / ok2 rough-sort tie at 11 goes to ok2, h1 stays first in the pass-1 tie at 22) */

    h1 = M000718e0_iO[i].inv[14];
    h2 = M000718e0_iO[i].inv[15];
    c1 = party_slot_identified(i, 0xe);
    c2 = party_slot_identified(i, 0xf);
    if (bit != -1 && (M000718e0_iO[i].item_effects & bit)) return 0;
    ret = 1;
    ok2 = 1;
    ok1 = 1;
    w = 0;
    if (h1 >= 0x7e && h1 <= 0x86) ok1 = 0;
    { int c; c = ok1; ok1 = c; } /* STANDIN: copy out and back: +4 savings for ok1 (ties w, sorted ahead), no code */
    if (h2 >= 0x7e && h2 <= 0x86) ok2 = 0;
    { int c; c = ok2; ok2 = c; } /* STANDIN: copy out and back: ok2 rough savings 9 -> 11 (ties h2 in the last RoughSortTemps; real 18 -> 22 ties h1 / h2, no code change) */
    if (!ok1 && !ok2) return 0;
    if (it == 0xa5) {
        if (!ok1 || h1 == -1) ok1 = 0; /* STANDIN: the test split around the block (the two ok1 = 0 blocks merge after allocation) */
        else {
            struct item_type *p, *c; unsigned o; /* STANDIN: block locals for the class test */
            o = h1 * sizeof(struct item_type); /* STANDIN: offset named so the pointer load starts after it */
            p = ITEMS; c = p; p = c; /* STANDIN: copy out and back: pointer load savings 8 -> 12, allocated before the sum (EAX) */
            if (((struct item_type *)((char *)p + o))->cls != 0xd || h1 == it) ok1 = 0; /* STANDIN: ITEMS[h1].cls through p / o */
        }
        if (!ok2 || h2 == -1 || ITEMS[h2].cls != 0xd || h2 == it) ok2 = 0;
    } else if (it == 0x80) {
        if (!ok1 || !ok2) return 0;
        if (ok1 && h1 != -1) party_give_item_or_drop(h1, h2, c1, c2, 1, i);
        if (ok2 && h2 != -1) party_give_item_or_drop(h1, h2, c1, c2, 0, i);
        w = 1;
    } else if (h1 == -1) w = 0;
    else if (h2 == -1) w = 1;
    else w = party_give_item_or_drop(h1, h2, c1, c2, ok1, i);
    if (w == 1) {
        g_open_container[i].kind = -1;
        g_open_container[i].type = -1;
        g_open_container[i].state = -1;
        g_open_container[i].item = -1;
    }
    if (it == 0x80) {
        M000718e0_iO[i].inv[14] = it;
        M000718e0_iO[i].inv[15] = it;
        party_set_slot_identified(i, 0xe, 0);
        party_set_slot_identified(i, 0xf, 0);
    } else if (it == 0xa5) {
        if (!ok1 && !ok2) ret = 0;
        else {
            if (ok1) {
                M000718e0_iO[i].inv[14] = it;
                party_set_slot_identified(i, 0xe, 0);
            }
            if (ok2) {
                M000718e0_iO[i].inv[15] = it;
                party_set_slot_identified(i, 0xf, 0);
            }
        }
    } else {
        M000718e0_iO[i].inv[14 + w] = it;
        party_set_slot_identified(i, w + 0xe, 0);
        ret = 1;
    }
    hud_draw_hand_button(i, w, -1);
    hud_draw_hand_button(i, w ^ 1, -1);
    if (snd >= 0) {
        snd_sfx_queue((char *)(g_snd_base_combat + snd), 0xff, 0, 1);
        snd_sfx_flush_queue();
    }
    y = w * 33 + 4 + i % 2 * 0x35 + i / 2 * 0xd3;
    gfx_page_copy_region(g_draw_page, 0x114, y, 0x20, 0x10);
    y2 = (w ^ 1) * 33 + 4 + i % 2 * 0x35 + i / 2 * 0xd3;
    gfx_page_copy_region(g_draw_page, 0x114, y2, 0x20, 0x10);
    if (bit != -1) {
        M000718e0_iO[i].item_effects |= bit;
        M000718e0_iO[i].item_timer[k] = a * b + clock_game_ticks();
    }
    return ret;
}

#undef M000718e0_iO
/* ---- from src/CODE2/f19b4c.c */
#define FX T13_FX
/* spell_play_fx @ 00019b4c: play spell effect fx over the portrait of party member who, or over every standing member when all is set */
struct FX { int img, x, y; unsigned char n, fr[20]; };
extern void sys_frame_mark(void), hud_draw_party_panels(int), gfx_draw_res(int, int, int, int, int), gfx_page_copy_region(int, int, int, int, int), snd_sfx_flush_queue(void), sys_wait_ticks(unsigned, int);
extern struct FX g_spell_fx_anims[]; extern unsigned char g_portrait_dirty;  extern int g_res_base_hud, g_draw_page; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
void spell_play_fx(int who, int fx, int all)
{
    struct FX *e; unsigned char *f, *g, *h; int y, k, j, p;
    e = &g_spell_fx_anims[fx];
    f = e->fr;
    if (!all) {
        y = who % 2 * 0x35 + who / 2 * 0xd3;
        for (k = 0; k < e->n; k++) {
            sys_frame_mark();
            (&g_portrait_dirty)[who] = 1;
            hud_draw_party_panels(0);
            gfx_draw_res(*f, e->x, y + e->y, g_res_base_hud + e->img, 0);
            if (fx == 5) gfx_draw_res(*f, e->x, y + 0x21 + e->y, g_res_base_hud + e->img, 0);
            gfx_page_copy_region(g_draw_page, 0x113, y, 0x7d, 0x35);
            snd_sfx_flush_queue();
            f++;
            sys_wait_ticks(3, 0);
        }
    } else {
        for (j = 0, g = f; j < e->n; g++, j++) {
            sys_frame_mark();
            h = g;
            for (p = 0; p < 4; p++) {
                if (g_member0_flags[p * 0x124] < 0x4000) {
                    y = p % 2 * 0x35 + p / 2 * 0xd3;
                    (&g_portrait_dirty)[p] = 1;
                    hud_draw_party_panels(0);
                    gfx_draw_res(*h, e->x, y + e->y, g_res_base_hud + e->img, 0);
                    if (fx == 5) gfx_draw_res(*h, e->x, y + 0x21 + e->y, g_res_base_hud + e->img, 0);
                }
            }
            gfx_page_copy_region(g_draw_page, 0x113, 0, 0x7d, 0x140);
            snd_sfx_flush_queue();
            sys_wait_ticks(3, 0);
        }
    }
    (&g_portrait_dirty)[who] = 1;
    hud_draw_party_panels(0);
    gfx_page_copy_region(g_draw_page, 0x113, y, 0x7d, 0x35);
}

#undef FX
/* ---- from src/CODE2/wip/f19d90.c */
/* NEAR MISS Round 34: MATCH in module 0x186c4 (DOSBox modmerge 20 -> 21/32) with the volatile on hp removed (68 -> 0 lines: the workaround kept hp out of the conflict list). Earlier: (round 31): the static say stand-in written out (module 0x186c4 has no function with its body; a mid-file static leaves a copy): 15 -> 68 masked lines in module (the first "cannot be resurrected" block: name in eax, orig esi), module 19 -> 20/32 (spell_play_fx no longer holds the copy); volatile hp still a stand-in. Round 22: read only (three spots). */
#define PC T14_PC
#define M000718e0_iO ((struct PC *)&g_party)
int sprintf(char *, const char *, ...);
extern int FUN_0002c328(int, int, int, int), party_class_level(int, int);
extern void hud_msg_post(char *);
struct PC { char name[0x10]; unsigned short status; char p12[2]; unsigned char race; char p15[7]; short hp, hp_max, level[3]; char p26[0x10]; unsigned char b36, b37; char p38[0xfa]; unsigned int st132; char rest[0x248 - 0x136]; };

extern char g_text_buf[];
extern char *g_member_still_alive, *g_member_not_resurrectable, *g_member_resurrected, *g_no_resurrect_elf;
extern unsigned char g_portrait_dirty; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
#define FL1(p) (((unsigned char *)&M000718e0_iO[p].status)[1])
#pragma aux FUN_0002c328 modify [ebx ecx edx];
int spell_apply_cure(int spell, int m, int c)
{
    int r = 1;
    int hp;
    switch (spell) {
    case -1:
        FL1(m) &= 0xf3;
        M000718e0_iO[m].hp += FUN_0002c328(r, 4, 0, 8);
        if (M000718e0_iO[m].hp > M000718e0_iO[m].hp_max) M000718e0_iO[m].hp = M000718e0_iO[m].hp_max;
        break;
    case 0x7b:
        if (!(M000718e0_iO[m].status & 0x4000)) {
            sprintf(g_text_buf, g_member_still_alive, M000718e0_iO[m].name);
            r = 0;
            hud_msg_post(g_text_buf);
            break;
        }
        if (M000718e0_iO[m].status & 0x8000) break;
        if (M000718e0_iO[m].race != 5) {
            if (M000718e0_iO[m].level[0] == 0 || M000718e0_iO[m].level[1] == 0 || M000718e0_iO[m].level[2] == 0) {
                sprintf(g_text_buf, g_member_not_resurrectable, M000718e0_iO[m].name);
                hud_msg_post(g_text_buf);
                r = 0;
            } else if (M000718e0_iO[m].b37 && M000718e0_iO[m].b37 - M000718e0_iO[m].b36 < 5) {
                M000718e0_iO[m].hp = 1;
                FL1(m) &= 0xbf;
                (&g_portrait_dirty)[m] = 1;
                M000718e0_iO[m].b37--;
                sprintf(g_text_buf, g_member_resurrected, M000718e0_iO[m].name);
                r = 1;
                hud_msg_post(g_text_buf);
            } else {
                sprintf(g_text_buf, g_member_not_resurrectable, M000718e0_iO[m].name);
                r = 0;
                hud_msg_post(g_text_buf);
            }
        } else {
            hud_msg_post(g_no_resurrect_elf);
            r = 0;
        }
        break;
    case 0x51:
        hp = FUN_0002c328(r, 8, 0, 0);
        if (M000718e0_iO[c].st132 & 0x8000) {
            M000718e0_iO[c].st132 &= 0xffff7fff;
            hp = 8;
        }
        M000718e0_iO[m].hp += hp;
        if (M000718e0_iO[m].hp > M000718e0_iO[m].hp_max) M000718e0_iO[m].hp = M000718e0_iO[m].hp_max;
        break;
    case 0x6e:
        hp = FUN_0002c328(2, 8, 0, r);
        if (M000718e0_iO[c].st132 & 0x8000) {
            hp = 0x10;
            M000718e0_iO[c].st132 &= 0xffff7fff;
        }
        M000718e0_iO[m].hp += hp;
        if (M000718e0_iO[m].hp > M000718e0_iO[m].hp_max) M000718e0_iO[m].hp = M000718e0_iO[m].hp_max;
        break;
    case 0x78:
        hp = FUN_0002c328(3, 8, 0, 3);
        if (M000718e0_iO[c].st132 & 0x8000) {
            hp = 0x1b;
            M000718e0_iO[c].st132 &= 0xffff7fff;
        }
        M000718e0_iO[m].hp += hp;
        if (M000718e0_iO[m].hp > M000718e0_iO[m].hp_max) M000718e0_iO[m].hp = M000718e0_iO[m].hp_max;
        break;
    case 0x82:
        M000718e0_iO[m].status &= 0x1c0;
        (&g_portrait_dirty)[m] = 1;
        M000718e0_iO[m].hp = M000718e0_iO[m].hp_max;
        break;
    case 0x71:
        if (M000718e0_iO[m].status & 0x800) FL1(m) &= 0xf7;
        break;
    case 0x64:
        if (M000718e0_iO[m].status & 0x400) FL1(m) &= 0xfb;
        break;
    case 0x68:
        if (M000718e0_iO[m].status & 0x1000) FL1(m) &= 0xef;
        break;
    case 0x57:
        hp = party_class_level(r, c) * 2;
        M000718e0_iO[m].hp += hp;
        if (M000718e0_iO[m].hp > M000718e0_iO[m].hp_max) M000718e0_iO[m].hp = M000718e0_iO[m].hp_max;
        break;
    }
    return r;
}

#undef M000718e0_iO
#undef PC
#undef FL1
/* ---- from src/CODE2/f1a254.c (round 62 second blind rewrite) */
extern void spell_play_fx(int who, int fx, int all); /*-*/
extern int spell_apply_cure(int spell, int m, int c); /*-*/
#define MS T15_MS
/*-*/
/*-*/
/*-*/
/*-*/
/*-*/
extern void hud_draw_party_panels(int), hud_msg_post(char *), hud_msg_draw(void), hud_msg_expire(void), ui_click_flush(void);
#include "dice.h"
#define M000718e0_iO ((struct party_member *)&g_party)
#define snd_sfx_queue ((void (*)(int, int, int, int))snd_sfx_queue)
extern int mouse_poll_buttons(void), clock_game_ticks(void), party_class_level(int, int);
extern unsigned char g_portrait_dirty, g_spellpanel_open, g_spellpanel_open_1; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
extern char *g_cast_pick_member;
struct MS { short x, y, b; };

extern char g_click_boxes[];
extern int g_snd_base_combat;
#define g_click_boxes ((short (*)[4])g_click_boxes)
/*-*/
int spell_cast_on_member(int eff, int spell, int a, int dur, int snd, int lvl, int flag, int mul)
{
    int k, i, my, s1, done, s2, r, mx;

    (&g_portrait_dirty)[0] = 1;
    (&g_portrait_dirty)[1] = 1;
    (&g_portrait_dirty)[2] = 1;
    (&g_portrait_dirty)[3] = 1;
    s1 = g_spellpanel_open;
    g_spellpanel_open = 0;
    s2 = g_spellpanel_open_1;
    g_spellpanel_open_1 = 0;
    hud_draw_party_panels(1);
    hud_msg_post(g_cast_pick_member);
    hud_msg_draw();
    done = 0;
    r = 1;
    while (!done) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        if ((*(struct MS *)&g_mouse).b & 2) {
            r = 0;
            done = 1;
        } else {
            mx = (*(struct MS *)&g_mouse).x;
            my = (*(struct MS *)&g_mouse).y;
            for (k = 4; k <= 16; k += 4) {
                if (mx >= g_click_boxes[k][0] && mx <= g_click_boxes[k][2] && my >= g_click_boxes[k][1] && my <= g_click_boxes[k][3]) {
                    i = k / 4 - 1;
                    if (spell == 0x7b) {
                        if (M000718e0_iO[i].status & 0x8000) break;
                    } else if (spell == 0x68) {
                        if (!(M000718e0_iO[i].status & 0x1000)) break;
                    } else if (spell == 0x71) {
                        if (!(M000718e0_iO[i].status & 0x800)) break;
                    } else if (spell == 0x5d) {
                        if (!(M000718e0_iO[i].status & 0x800)) break;
                    } else if (spell == 0x64) {
                        if (!(M000718e0_iO[i].status & 0x400)) break;
                    } else if (M000718e0_iO[i].status >= 0x4000) break;
                    if (snd >= 0) snd_sfx_queue(g_snd_base_combat + snd, 0xff, 0, 1);
                    if (a >= 0) {
                        spell_play_fx(i, a, 0);
                        if (!flag) {
                            M000718e0_iO[i].effects |= eff;
                            if (dur) M000718e0_iO[i].effect_timer[spell] = clock_game_ticks() + dur * mul;
                            if (eff == 0x40) M000718e0_iO[i].unk_1f2 += FUN_0002c328(1, 4, 0, party_class_level(4, lvl) / 2);
                            if (eff == 0x800) M000718e0_iO[i].absorb_extra += FUN_0002c328(1, 8, 0, 0);
                        } else r = spell_apply_cure(spell, i, lvl);
                    } else r = spell_apply_cure(spell, i, lvl);
                    if (spell == 0) {
                        M000718e0_iO[i].effect_timer[0] = 0;
                        M000718e0_iO[i].armour_absorb = party_class_level(4, i) + 8;
                    }
                    done = 1;
                    break;
                }
            }
        }
    }
    hud_msg_expire();
    g_spellpanel_open = s1;
    g_spellpanel_open_1 = s2;
    (&g_portrait_dirty)[0] = 1;
    (&g_portrait_dirty)[1] = 1;
    (&g_portrait_dirty)[2] = 1;
    (&g_portrait_dirty)[3] = 1;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    hud_draw_party_panels(1);
    ui_click_flush();
    return r;
}

#undef M000718e0_iO
#undef snd_sfx_queue
#undef MS
#undef g_click_boxes
/* ---- from src/CODE2/f1a5bc.c */
/* ui_hide_side_panels @ 0001a5bc: mark the four portraits and remember/clear the two side panels, then redraw */
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right; extern void hud_draw_party_panels(int);
void ui_hide_side_panels(void)
{
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    g_ui_saved_panel_left = g_spellpanel_open;
    g_spellpanel_open = 0;
    g_ui_saved_panel_right = g_spellpanel_open_1;
    g_spellpanel_open_1 = 0;
    hud_draw_party_panels(1);
}

/* ---- from src/CODE2/f1a60c.c */
/* ui_restore_side_panels @ 0001a60c: restore the two side panels saved by ui_hide_side_panels and redraw */
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right; extern void hud_draw_party_panels(int);
void ui_restore_side_panels(void)
{
    g_spellpanel_open = g_ui_saved_panel_left;
    g_spellpanel_open_1 = g_ui_saved_panel_right;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    hud_draw_party_panels(1);
}

/* ---- from src/CODE2/f1a668.c */
extern void spell_play_fx(int who, int fx, int all); /* module prototype */
/* spell_party_buff @ 0001a668: camp overnight: fade, run the night, restore the party flags and set the wake-up timers */
extern void snd_sfx_queue(char *, int, int, int), hud_draw_party_panels(int); extern int party_class_level(int, int), clock_game_ticks(void);
#define g_member0_timer21 (*(int *)((char *)&g_party + 394)) /* STANDIN: view, g_party + 0x18a */
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right;
void spell_party_buff(int i)
{
    int k, off, t;
    snd_sfx_queue(((char *)g_snd_base_combat) + 0x3e, 0xff, 0, 1);
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    g_ui_saved_panel_left = g_spellpanel_open;
    g_spellpanel_open = 0;
    g_ui_saved_panel_right = g_spellpanel_open_1;
    g_spellpanel_open_1 = 0;
    hud_draw_party_panels(1);
    spell_play_fx(i, 2, 1);
    g_spellpanel_open = g_ui_saved_panel_left;
    g_spellpanel_open_1 = g_ui_saved_panel_right;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    hud_draw_party_panels(1);
    for (k = 0, off = 0; k < 4; k++, off += 0x248) {
        if (!(*(unsigned short *)((char *)&(*(unsigned short *)&g_member0_flags) + off) & 0x8000)) {
            (&g_portrait_dirty)[k] = 1;
            *(int *)((char *)&g_member0_effects_hi + off) |= 0x20;
            t = party_class_level(3, i) * 0x438;
            *(int *)((char *)&g_member0_timer21 + off) = clock_game_ticks() + t;
        }
    }
}

/* ---- from src/CODE2/f1a794.c */
extern void spell_play_fx(int who, int fx, int all); /* module prototype */
/* spell_invisibility @ 0001a794: rest/camp: run the two-phase screen fade with the party status flags set */
#include "chars.h"
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)
extern void hud_draw_party_panels(int);
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right;
void spell_invisibility(int i)
{
    int k, off;
    snd_sfx_queue(((char *)g_snd_base_combat) + 0x30, 0xff, 0, 1);
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    g_ui_saved_panel_left = g_spellpanel_open;
    g_spellpanel_open = 0;
    g_ui_saved_panel_right = g_spellpanel_open_1;
    g_spellpanel_open_1 = 0;
    hud_draw_party_panels(1);
    spell_play_fx(i, 2, 1);
    g_spellpanel_open = g_ui_saved_panel_left;
    g_spellpanel_open_1 = g_ui_saved_panel_right;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    hud_draw_party_panels(1);
    for (k = 0, off = 0; k < 4; k++, off += 0x248) {
        if (!(*(unsigned short *)((char *)&(*(unsigned short *)&g_member0_flags) + off) & 0x8000)) {
            (&g_portrait_dirty)[k] = 1;
            g_party[i].effects |= 0x20;
        }
    }
}

#undef snd_sfx_queue
/* ---- from src/CODE2/f1a8a0.c */
extern void spell_play_fx(int who, int fx, int all); /* module prototype */
#define member_add_strength ((int (*)(int, int))member_add_strength)
/* spell_pray_boost @ 0001a8a0: party member i prays/meditates: fade, run the time, set the next prayer time and memorise spells; 0 when already done (n = q; n++ keeps n in the register of the quotient as in the original under the module's -oa; n = q + 1 put it in a new one) */
extern void snd_sfx_queue(char *, int, int, int), hud_draw_party_panels(int); extern int party_class_level(int, int), clock_game_ticks(void);
#define g_member0_effects_byte1 (*(int *)((char *)&g_party + 307)) /* STANDIN: view, g_party + 0x133 */
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right;
#define CH(sym, i) (*(int *)((char *)&sym + (i) * 0x248))
#define CH8(sym, i) (*((unsigned char *)&sym + (i) * 0x248))
int spell_pray_boost(int i)
{
    int t, n, r;
    if (CH(g_member0_effects_byte1, i) & 0x10) {
        r = 0;
    } else {
        snd_sfx_queue(((char *)g_snd_base_combat) + 0x1a, 0xff, 0, 1);
        g_portrait_dirty = 1;
        g_portrait_dirty_1 = 1;
        g_portrait_dirty_2 = 1;
        g_portrait_dirty_3 = 1;
        g_ui_saved_panel_left = g_spellpanel_open;
        g_spellpanel_open = 0;
        g_ui_saved_panel_right = g_spellpanel_open_1;
        g_spellpanel_open_1 = 0;
        hud_draw_party_panels(1);
        spell_play_fx(i, 2, 0);
        g_spellpanel_open = g_ui_saved_panel_left;
        g_spellpanel_open_1 = g_ui_saved_panel_right;
        if (g_spellpanel_open) g_spellpanel_open = 2;
        if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
        g_portrait_dirty = 1;
        g_portrait_dirty_1 = 1;
        g_portrait_dirty_2 = 1;
        g_portrait_dirty_3 = 1;
        hud_draw_party_panels(1);
        CH(g_member0_effects_byte1, i) |= 0x10;
        t = party_class_level(3, i) * 0x438;
        CH(g_party[0].effect_timer[12], i) = clock_game_ticks() + t;
        n = party_class_level(3, i) / 3;
        n++;
        if (CH8(g_party[0].race, i) == 2) {
            if (CH8(g_party[0].ability[0][0], i) + n > 0x11) n = 0x11 - CH8(g_party[0].ability[0][0], i);
        } else {
            if (CH8(g_party[0].ability[0][0], i) + n > 0x12) n = 0x12 - CH8(g_party[0].ability[0][0], i);
        }
        CH(g_party[0].strength_boost, i) = member_add_strength(i, n);
        r = 1;
    }
    return r;
}

#undef member_add_strength
#undef CH
#undef CH8
/* ---- from src/CODE2/f1aa30.c */
extern void spell_play_fx(int who, int fx, int all); /* module prototype */
/* spell_study_boost @ 0001aa30: party member i studies the spell book: fade, run the time, set the next study time and learn spells; 0 when already done */
extern void snd_sfx_queue(char *, int, int, int), hud_draw_party_panels(int); extern int party_class_level(int, int), clock_game_ticks(void);
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right;
#define CH(sym, i) (*(int *)((char *)&sym + (i) * 0x248))
#define CH8(sym, i) (*((unsigned char *)&sym + (i) * 0x248))
int spell_study_boost(int i)
{
    int t, n, r;
    if (CH(g_member0_effects_byte1, i) & 0x20) {
        r = 0;
    } else {
        snd_sfx_queue(((char *)g_snd_base_combat) + 0x19, 0xff, 0, 1);
        g_portrait_dirty = 1;
        g_portrait_dirty_1 = 1;
        g_portrait_dirty_2 = 1;
        g_portrait_dirty_3 = 1;
        g_ui_saved_panel_left = g_spellpanel_open;
        g_spellpanel_open = 0;
        g_ui_saved_panel_right = g_spellpanel_open_1;
        g_spellpanel_open_1 = 0;
        hud_draw_party_panels(1);
        spell_play_fx(i, 2, 0);
        g_spellpanel_open = g_ui_saved_panel_left;
        g_spellpanel_open_1 = g_ui_saved_panel_right;
        if (g_spellpanel_open) g_spellpanel_open = 2;
        if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
        g_portrait_dirty = 1;
        g_portrait_dirty_1 = 1;
        g_portrait_dirty_2 = 1;
        g_portrait_dirty_3 = 1;
        hud_draw_party_panels(1);
        CH(g_member0_effects_byte1, i) |= 0x20;
        t = party_class_level(3, i) * 0x438;
        CH(g_party[0].effect_timer[13], i) = clock_game_ticks() + t;
        n = party_class_level(3, i) / 3 + 1;
        if (CH8(g_party[0].race, i) == 2 || CH8(g_party[0].race, i) == 5) {
            if (CH8(g_party[0].ability[1][1], i) + n > 0x13) n = 0x13 - CH8(g_party[0].ability[1][1], i);
        } else {
            if (CH8(g_party[0].ability[1][1], i) + n > 0x12) n = 0x12 - CH8(g_party[0].ability[1][1], i);
        }
        CH(g_party[0].dex_boost, i) = n;
        CH8(g_party[0].ability[1][1], i) += n;
        r = 1;
    }
    return r;
}

#undef CH
#undef CH8
/* ---- from src/CODE2/f1abc4.c */
/* spell_lock_door @ 0001abc4 */
#include "world.h"
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)
 extern unsigned char *level_find_cell_object(int, int);
#include "records.h"
extern struct view_column g_view_columns[256];

void spell_lock_door(int i)
{
    int pos = g_view_columns[i].cell;
    int x, y;
    unsigned char *p;
    x = pos % B00075618_b1.width;
    y = pos % B00075618_b1.height;
    snd_sfx_queue(((char *)g_snd_base_combat) + 0x49, 0xff, 0, 1);
    p = level_find_cell_object(x, y);
    if (p && p[0] == 1) *(int *)(p + 1) |= 0x40;
}

#undef snd_sfx_queue
/* ---- from src/CODE2/f1ac2c.c */
/* spell_knock @ 0001ac2c: use the object in front of entity i (door toggle / lever); compiled with its module's
   -oa, where the natural declaration order x, y gives the original registers (without -oa it needed y before x) */
#include "world.h"
#define level_find_cell_object ((struct OBJ *(*)(int, int))level_find_cell_object)
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)
struct OBJ { unsigned char kind; unsigned char f0 : 2, open : 1, f3 : 3, b6 : 1, b7 : 1; signed char c2; unsigned char p3, p4, p5, c6; };
extern void script_run_trigger(int), hud_party_say(int, int);  extern int door_try_toggle(int, int, struct OBJ *), interact_lock_key_pickable(int), party_random_able_member(void);

void spell_knock(int i)
{
    int pos = g_view_columns[i].cell;
    int x, y, saved; struct OBJ *p;
    x = pos % B00075618_b1.width;
    y = pos % B00075618_b1.height;
    snd_sfx_queue(((char *)g_snd_base_combat) + 0x32, 0xff, 0, 1);
    p = level_find_cell_object(x, y);
    if (p) {
        if (p->kind == 1) {
            if (*(int *)((char *)p + 1) & 0x40) *(int *)((char *)p + 1) &= ~0x40;
            else if (p->c6) {
                saved = p->open;
                p->open = 1;
                door_try_toggle(x, y, p);
                p->open = saved;
            }
        } else if (p->kind == 4) {
            if (interact_lock_key_pickable(p->c6)) {
                script_run_trigger(p->c2);
                *(int *)((char *)p + 1) &= ~4;
                return;
            }
            hud_party_say(party_random_able_member(), 0x320);
        }
    }
}

#undef level_find_cell_object
#undef snd_sfx_queue
/* ---- from src/CODE2/f1ad24.c */
extern void spell_item_expire(int i, int k); /* module prototype */
extern void spell_effect_expire(int who, unsigned e); /* module prototype */
extern void party_expire_effects(void); /* module prototype */
/* spell_dispel_magic @ 0001ad24: end the timed effects of party member who (-1: all four): first the 26 condition bits, then the 9 spell-effect slots */

 extern unsigned char g_portrait_dirty; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
#define CH(k, a) (*(int *)((char *)&a + (k) * 0x248))
void spell_dispel_magic(int who)
{
    int lo, hi, k, j;
    if (who == -1) { lo = 0; hi = 4; }
    else { lo = who; hi = who + 1; }
    for (k = lo; k < hi; k++) {
        if (!(*(unsigned short *)((char *)&(*(unsigned short *)&g_member0_flags) + k * 0x248) & 0x8000))
            for (j = 0; j < 0x1a; j++) if (CH(k, g_party[0].effects) & (1 << j)) spell_effect_expire(k, j);
    }
    for (k = lo; k < hi; k++) {
        if (!(*(unsigned short *)((char *)&(*(unsigned short *)&g_member0_flags) + k * 0x248) & 0x8000))
            for (j = 0; j < 9; j++) {
                if (CH(k, g_party[0].item_effects) & (1 << j)) {
                    CH(k, g_party[0].item_effects) ^= 1 << j;
                    (&g_portrait_dirty)[k] = 1;
                    *(int *)((char *)&g_member0_item_effects + k * 0x248 + 4 + j * 4) = 0;
                    spell_item_expire(k, j);
                }
            }
    }
    party_expire_effects();
}

#undef CH
/* ---- from src/CODE2/f1ae30.c */
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)
/* spell_wizard_eye @ 0001ae30: fly a missile along the view direction until it hits something (the step is an int d[2] array: d[0] = dy, d[1] = dx) */
extern void move_step_vector(int *, int *, int, int), view_render_frame(void), gfx_present_page(void); extern short move_can_stand_at(int, int, int);
extern int g_party_x, g_party_y, g_party_facing;
void spell_wizard_eye(void)
{
    int x, y, d[2];
    x = g_party_x;
    y = g_party_y;
    snd_sfx_queue((*(char **)&g_snd_base_combat) + 0x48, 0xff, 0, 1);
    while (1) {
        move_step_vector(&d[1], &d[0], 0x5000, g_party_facing);
        g_party_x += d[1];
        g_party_y += d[0];
        if (move_can_stand_at(g_party_y, g_party_x, -2) == 0) break;
        view_render_frame();
        gfx_present_page();
    }
    g_party_x = x;
    g_party_y = y;
    view_render_frame();
    gfx_present_page();
}

#undef snd_sfx_queue
/* ---- from src/CODE2/f1aed8.c (round 62 second blind rewrite) */
#include "world.h"
#define M00064d80_ay ((struct ENT *)g_monsters)
struct ENT { int row, col; unsigned lo : 24, fb0 : 1, dead : 1, fb2 : 2, st : 2, fb6 : 2;
    unsigned short cell, type; short timer, hp; unsigned short unk_14; };
struct MT { char name[0x16]; unsigned short radius; char p18[0x16]; unsigned f2e : 31, nokill : 1; int immunity; char p36[0xf]; };
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view, g_party_y + 0x2 */
  extern unsigned char *g_monster_types;
void spell_death_spell(int who)
{
    int i, j, k, x, y, x0, y0, n, cell;
    { extern int g_view_param_a, g_ray_column_base; int d; d = g_view_param_a; d = g_ray_column_base; } /* STANDIN: dead reads of scalars this function does not use - zero-savings -oa memory nodes in the pass-1 conflict list, in place of the nodes the party cell words 0x755d2 / 0x755d6 had as globals of their own (they are views of the position ints) */

    n = FUN_0002c328(4, 20, 0, 0);
    x0 = g_party_col - 1;
    y0 = g_party_row - 1;
    snd_sfx_queue((char *)(g_snd_base_combat + 0x12), 0xff, 0, 1);
    for (j = 0; j < 2; j++) {
        if (y0 + j >= 0 && y0 + j < B00075618_b1.height) {
            y = y0 + j;
            for (k = 0; k < 2; k++) {
                x = x0 + k;
                if (x >= 0 && x < B00075618_b1.width) {
                    cell = B00075618_b1.width * y + x;
                    for (i = 0; i < B00075618_b1.n_monsters; i++) {
                        if (!M00064d80_ay[i].dead && mon_type_is_hostile(M00064d80_ay[i].type) && M00064d80_ay[i].type != 8 && M00064d80_ay[i].cell == cell) {
                            if (n <= 0) return;
                            if (!((struct MT *)(g_monster_types + M00064d80_ay[i].type * 0x45))->nokill) {
                                n--;
                                combat_damage_monster(&M00064d80_ay[i], g_monster_types + M00064d80_ay[i].type * 0x45, i, M00064d80_ay[i].hp + 1, 0);
                            }
                        }
                    }
                }
            }
        }
    }
}

#undef M00064d80_ay
/* ---- from src/CODE2/wip/f1b02c.c (round 66 lane BG) */
/* MATCH round 66 lane BG (module m186c4.c context, -3s -ox -oe -oa -ot -w0): 996/994 (the +2 is the alignment pad).
   (a) do-loop zero EBP -> EDI: the a-loop as `for (a = a0; ; a++) { if (a > a1) break; ... }` (no guard twist from
   the for condition) puts the do-loop after the a-loop in the interval block order, so the a-loop zero's
   `MOV 0 => EBP` is no longer inside the do-loop zero's range (CountRegMoves): EDI wins; the rest of the code is unchanged.
   (b) frame slots: y must stay a scalar (a record member is memory at ExpandOps: the mem-mem ops get early needs_one EAX/AX
   temps, GivenRegisters then flips the mark-loop ties, and the stores use EAX where the original has EBX).  So the ray step
   is two address-taken scalars dx / dy (4-byte, like y / hit), and the TempAllocBefore ShellSort perturbation
   decides the order: replayed offline (rough sorts + slot sort, build/var/r66bg/dsim*.py, 6/6 lever predictions exact),
   searched over declaration orders and copy-out-and-back levers (+2 depth 0, +40 a-loop, +800 r-loop rough savings):
   r +800 (one copy in the r-loop), save +1640 (two in the r-loop, one in the a-loop) and the declaration order below
   give bits, x, r, a, save, dx, dy, y, hit as in the original.  No register changes. */
/* spell_ray_fan @ 0001b02c: a fan of rays from the party; every cell a ray reaches gets an effect record of the given kind, entities standing there are hit */
struct SPX { union FX a, b; int dir; unsigned short cell, type; short timer, w12; unsigned short b0 : 1, st : 2, face : 3, fr : 3, rest : 7; };
struct EFL { int row, col; int fl; unsigned short cell, type; short timer, hp; unsigned short unk_14; };
struct MCELL { unsigned short lo : 6, seen : 1, door : 1, rest : 8; };
#define M000748ec_bk ((struct SPX *)g_missiles)
#define M00064d80_ay ((struct EFL *)g_monsters)
#define M000698e0_b7 ((struct MCELL *)g_level_map)
extern int g_snd_base_world;
extern short level_door_open_state(int);
void spell_ray_fan(int a0, int a1, int range, int dmg, int mask, int mark, int kind, int snd, int px, int py)
{
    union FX x; int r; int a; int cell; int save; int dx; int done; int i; int dy; int k; unsigned char *t; int rr; int ang; /* STANDIN: ray step as two scalars dx = d[1], dy = d[0]; declaration order searched (frame slot order) */

    save = g_opt_step_movement;
    g_opt_step_movement = 0;
    for (a = a0; ; a++) { if (a > a1) break; { /* STANDIN: exit test as a break (block order: do-loop zero in EDI) */
        int hit; union FX y; /* STANDIN: block-scoped (late ids: slot order) */
        rr = rand(); /* STANDIN: rr built in two statements: the hoisted (rr & 7) << 6 is computed in rr's register */
        rr = (unsigned)rr * 3 >> 15;
        ang = g_party_facing + a;
        while (ang < 0) ang += 360;
        while (ang >= 360) ang -= 360;
        move_step_vector(&dx, &dy, 0xa000, ang);
        y.v = py;
        x.v = px;
        while (move_point_near_party(y.v, x.v)) {
            y.v += dy;
            x.v += dx;
        }
        if (y.s.i > B00075618_b1.height || x.s.i > B00075618_b1.width) {
            g_opt_step_movement = save;
            return;
        }
        hit = 0;
        { int c; c = save; save = c; } /* STANDIN: copy out and back (frame slot order) */
        for (r = 0; r <= range; r++) {
            { int c; c = save; save = c; } /* STANDIN: copy out and back (frame slot order) */
            { int c; c = save; save = c; } /* STANDIN: copy out and back (frame slot order) */
            { int c; c = r; r = c; } /* STANDIN: copy out and back (frame slot order) */
            y.v += dy;
            x.v += dx;
            if (y.s.i >= B00075618_b1.height || x.s.i >= B00075618_b1.width) continue;
            cell = y.s.i * B00075618_b1.width + x.s.i;
            if (M000698e0_b7[cell].door) {
                if (level_door_open_state(cell)) hit = 1;
            } else if (M000698e0_b7[cell].lo) hit = 1;
            if (hit) break;
            if (mark) {
                for (i = 0; i < g_missile_count; i++)
                    if (M000748ec_bk[i].cell == cell) break;
            } else i = g_missile_count;
            if (i == g_missile_count) {
                M000748ec_bk[i].b.v = x.v;
                M000748ec_bk[i].a.v = y.v;
                if (mark) {
                    M000748ec_bk[i].b.s.f = 0x8000;
                    M000748ec_bk[i].a.s.f = 0x8000;
                }
                M000748ec_bk[i].cell = cell;
                M000748ec_bk[i].type = kind;
                M000748ec_bk[i].fr = rr;
                if (kind == 8) M000748ec_bk[i].fr = (unsigned)rand() * 3 >> 15;
                g_missile_count++;
                for (k = 0; k <= B00075618_b1.n_monsters; k++) {
                    if (!(M00064d80_ay[k].fl & 0x2000000) && M00064d80_ay[k].cell == cell && (M00064d80_ay[k].fl & 0x10000000) && M00064d80_ay[k].hp != 0) {
                        if (kind == 0xb) {
                            if (M00064d80_ay[k].type == 8 && M00064d80_ay[k].hp <= 10) {
                                M00064d80_ay[k].hp -= 2;
                                combat_damage_monster(&M00064d80_ay[k], g_monster_types + M00064d80_ay[k].type * 0x45, k, 0, 0);
                            }
                        } else {
                            t = g_monster_types + M00064d80_ay[k].type * 0x45;
                            if (!(*(int *)(t + 0x31) & mask)) combat_damage_monster(&M00064d80_ay[k], t, k, dmg, 0);
                        }
                    }
                }
            }
        }
    }} /* STANDIN: closes the break-form a-loop */
    if (kind == 8 || kind == 0) snd_sfx_queue((char *)(g_snd_base_world + 0x19), 0xff, 0, 1);
    else snd_sfx_queue((char *)(g_snd_base_combat + snd), 0xff, 0, 1);
    view_render_frame();
    gfx_present_page();
    snd_sfx_flush_queue();
    view_render_frame();
    gfx_present_page();
    view_render_frame();
    gfx_present_page();
    view_render_frame();
    gfx_present_page();
    done = 0;
    do {
        for (i = 0; i < g_missile_count; i++) {
            if (M000748ec_bk[i].type == kind) {
                missile_remove(i);
                break;
            }
        }
        if (i == g_missile_count) done = 1;
    } while (!done);
    g_opt_step_movement = save;
}

#undef M000748ec_bk
#undef M00064d80_ay
#undef M000698e0_b7

/* ---- from src/CODE2/f1b410.c */
extern void missile_remove(int i); /* module prototype */
/* spell_flame_strike @ 0001b410: a monster dies: record the corpse, spawn loot, play the death animation */
#include "dice.h"
#define g_monster_types ((char *)g_monster_types)
#define combat_damage_monster ((void (*)(void *, int, int, int, int))combat_damage_monster)
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)
extern void view_render_frame(void), gfx_present_page(void), snd_sfx_flush_queue(void);
#define g_monster0_cell (*(unsigned short *)((char *)&g_monsters + 12)) /* STANDIN: view, g_monsters + 0xc */
#define g_monster0_type (*(unsigned short *)((char *)&g_monsters + 14)) /* STANDIN: view, g_monsters + 0xe */
#define g_monster0_col_frac (*(int *)((char *)&g_monsters + 4)) /* STANDIN: view, g_monsters + 0x4 */
extern int g_missile_count; 
#define CORPSE(o) ((char *)&g_missiles + g_missile_count * 0x16 + (o))
void spell_flame_strike(int i)
{
    int r, v; char *mon;
    v = *(int *)((char *)&g_monster0_col_frac + i * 0x16);
    *(short *)CORPSE(0xe) = 10;
    *(int *)CORPSE(4) = v;
    *(int *)CORPSE(0) = *(int *)((char *)&(*(int *)&g_monsters) + i * 0x16);
    *(unsigned short *)CORPSE(0xc) = *(unsigned short *)((char *)&g_monster0_cell + i * 0x16);
    g_missile_count++;
    r = FUN_0002c328(6, 8, 0, 0);
    mon = g_monster_types + *(unsigned short *)((char *)&g_monster0_type + i * 0x16) * 0x45;
    if (!(*(int *)(mon + 0x32) & 0x21)) combat_damage_monster((char *)&(*(int *)&g_monsters) + i * 0x16, (int)mon, i, r, 0);
    snd_sfx_queue(((char *)g_snd_base_combat) + 0x20, 0xff, 0, 1);
    view_render_frame();
    gfx_present_page();
    snd_sfx_flush_queue();
    view_render_frame();
    gfx_present_page();
    snd_sfx_queue(((char *)g_snd_base_combat) + 0x21, 0xff, 0, 1);
    snd_sfx_flush_queue();
    view_render_frame();
    gfx_present_page();
    snd_sfx_flush_queue();
    view_render_frame();
    gfx_present_page();
    snd_sfx_flush_queue();
    missile_remove(g_missile_count - 1);
}

#undef g_monster_types
#undef combat_damage_monster
#undef snd_sfx_queue
#undef CORPSE
/* ---- from src/CODE2/wip/f1b518.c */
/* NEAR MISS (round 23, module 0x186c4 -oa, 17 worklist lines) a. first differences: roll/lv/k frame slots rotated, then the two party distances: the original computes both differences (eax = y - e[0], ebp = x - e[4]) before the first abs test; decision: the source keeps both differences in variables ahead of the two tests (ours computes each inside its test). b. read from the listing: dy, dx assigned, then if (abs(dy) >= K) continue; if (abs(dx) >= K) continue. c. both differences in variables first: 17 -> 12 lines (STRUCT -> REG; 3 real; size +3 from the register encodings, was -1 with the other shape). Left: dx in ebx (orig ebp, which later holds hd: dx as hd gives the same), and the roll/lv/k slot rotation (declaration order roll, lv, k: no change). Earlier: 58 instr (3 bytes): plain indexed loop gives the right frame; the three spilled scalars land in rotated slots (orig roll 0x1c, lv 0x18, k 0x14; declaration order has no effect with the cnt[5] array) and the monster record pointer is ebx instead of edx */
/* Round 28 (real trace): class D. Slots k -4, roll -8, lv -12, cnt -32; forcing roll,lv,k gives 3 lines (from 12), so slots plus another difference. The slot input order is not the declaration order: 1008 declaration placements of roll/lv/k (cnt first or last) all 12 lines (k keeps -4 with the lowest id). */
/* spell_turn_undead @ 0001b518: party member i turns undead (evil: command); every visible undead within 10 cells is checked against the turning table */
#include <stdlib.h>
#include "dice.h"
#include "world.h"
#define M00064d80_ay ((char *)g_monsters)
#define M000718e0_iO ((char *)&g_party)
#define g_monster_types ((char *)g_monster_types)
#define combat_damage_monster ((void (*)(char *, char *, int, int, int))combat_damage_monster)
void *memset(void *, int, unsigned);
extern int party_class_level(int, int); 
  extern int g_party_y, g_party_x; extern signed char g_turn_undead_table[];
#define EI(k, o) (*(int *)(M00064d80_ay + (k) + (o)))
#define EU(k, o) (*(unsigned short *)(M00064d80_ay + (k) + (o)))
/* Round 54 (8 compiles + trace): slots k / roll / lv rotated (here k, roll, lv top-down; original roll, lv, k) and dy in EBX (original EBP); sw.py: only an inserted size-1/2 temp at input 12 .. 59 (or t85 moved). Byte views of the int flag tests change the code (test dword stays in 10.0a: 17-23), byte |= 0x10 (13), k += 1 / k = 0 before the for / nent > k (13). */
#undef M00064d80_ay
#undef M000718e0_iO
#undef g_monster_types
#undef combat_damage_monster
#pragma pack(1)
struct E61 { int row, col; int fl; unsigned short cell, type; short timer, hp; unsigned short unk_14; };
struct MT61 { char name[0x16]; unsigned short radius; char p18[5]; unsigned char hd; char p1e[0x13]; int f31; char p35[5]; int flags; char p3e[7]; };
/* local PC61: struct party_member */
#pragma pack()
#define M00064d80_ay ((struct E61 *)g_monsters)
#define g_monster_types ((struct MT61 *)g_monster_types)
#define M000718e0_iO ((struct party_member *)&g_party)
#define combat_damage_monster ((void (*)(struct E61 *, struct MT61 *, int, int, int))combat_damage_monster)
void spell_turn_undead(int i, int evil)
{
    int left[5];
    int k, lvl, roll, n, t, r, dy, dx;
    if (M000718e0_iO[i].effects & 0x200) return;
    memset(left, 0, sizeof(left));
    roll = FUN_0002c328(1, 0x14, 0, 0);
    if (evil) lvl = party_class_level(i, 1) - 2;
    else lvl = party_class_level(i, 3);
    n = FUN_0002c328(2, 6, 0, 0);
    for (k = 0; k < B00075618_b1.n_monsters; k++) {
        if (!g_level_map[M00064d80_ay[k].cell].seen) continue;
        if (!(g_monster_types[M00064d80_ay[k].type].flags & 0x20)) continue;
        dx = g_party_x - M00064d80_ay[k].col;
        dy = g_party_y - M00064d80_ay[k].row;
        if (abs(dy) >= 0xa0000 || abs(dx) >= 0xa0000) continue;
        t = g_monster_types[M00064d80_ay[k].type].hd;
        r = 12 - t + lvl;
        if (n || (t < 6 && left[t - 1])) {
            if (g_turn_undead_table[r] < 0) {
                n--;
                combat_damage_monster(&M00064d80_ay[k], &g_monster_types[M00064d80_ay[k].type], k, M00064d80_ay[k].hp, 0);
                if (g_turn_undead_table[r] == -2) left[t - 1] = FUN_0002c328(2, 4, 0, 0);
            } else {
                if (g_monster_types[M00064d80_ay[k].type].f31 & 4) roll -= 4;
                if (g_turn_undead_table[r] <= roll) {
                    n--;
                    M00064d80_ay[k].fl |= 0x10;
                }
            }
        }
    }
}


#undef M00064d80_ay
#undef M000698e0_b7
#undef M000718e0_iO
#undef g_monster_types
#undef combat_damage_monster
#undef EI
#undef EU
/* ---- from src/CODE2/f1b6f4.c */
/* spell_mark_undead_visible @ 0001b6f4: mark every visible entity whose kind has flag 0x20.
   Round 61 (blind rewrite): the entity record's +8..+0xb is one int flag word (the original writes +8 as a dword in mon_respawn_random_cell and
   level_enter too); the word-sized OR constant is the conflict node the byte form (f9 |= 2) lacked. */
struct MF { int row, col; int fl; unsigned short cell, type; short timer, hp; unsigned short unk_14; };
#define M00064d80_ay ((struct MF *)g_monsters)
void spell_mark_undead_visible(void)
{
    int i;
    for (i = 0; i < B00075618_b1.n_monsters; i++)
        if (!(M00064d80_ay[i].fl & 0x2000000) && (((struct monster_type *)g_monster_types)[M00064d80_ay[i].type].flags & 0x20))
            M00064d80_ay[i].fl |= 0x200;
}
#undef M00064d80_ay

/* ---- from src/CODE2/wip/f1b950.c */
/* Round 64 lane AM: MATCH in module context (realcc). */
/* NEAR MISS (round 23, module 0x186c4 -oa, 27 worklist lines) a. first difference: case 4, f13a = clock_game_ticks() + party_class_level(4, who) * 0x2a30: the multiply temp is edi in ours (orig edx, product into edi only at the end); the same at the next (x+0xa)*7 product; decision: registers of the expanded multiply whose result lives across the call (allocation), not structural; no compile spent. Earlier: 3466/3463 under -3s -ox -oe -ot (module 0x1b950 is this function alone; -ol puts who/r in the original ebx/esi, -oimert swapped them in every case: flags.csv now has the plain module set of the 0x1c6e0 neighbour), SHAPE 110, 271 byte lines (was 3472/3463, 484 lines). Structural round 2026-11-10: (1) case 0x4 adds 0x34 to g_snd_base_combat (global first, like every other case) - fixed; (2) case 0x5c had the t == -1 test reversed, so it got its own cmp eax,eax failure stub; in the original it jumps to the stub shared with 0x1a/0x19/0x29 - fixed (same form as the others). Left (allocation): case 0x1 temp in ebx there, edi here; case 0x1a spills the party_class_level result to the frame slot there, keeps it in ebx here; case 0x4 multiply by 0x2a30 uses edi as the scratch there (4 bytes longer); MASK's imul writes eax there, edx here (MASK written as kind * 0x45 + base and as a struct KT array: no change). */
extern void missile_launch(int t, int dir, int who, union FX x, union FX y); /* module prototype */
extern int spell_pick_direction(int mode); /* module prototype */
extern int spell_pick_monster(void); /* module prototype */
extern int spell_conjure_hand_item(int it, int i, int snd, int bit, int k, int a, int b); /* module prototype */
extern void spell_play_fx(int who, int fx, int all); /* module prototype */
extern int spell_cast_on_member(int eff, int spell, int a, int dur, int snd, int lvl, int flag, int mul); /* module prototype */
extern void spell_party_buff(int i); /* module prototype */
extern void spell_invisibility(int i); /* module prototype */
extern int spell_pray_boost(int i); /* module prototype */
extern int spell_study_boost(int i); /* module prototype */
extern void spell_lock_door(int i); /* module prototype */
extern void spell_knock(int i); /* module prototype */
extern void spell_dispel_magic(int who); /* module prototype */
extern void spell_wizard_eye(void); /* module prototype */
extern void spell_death_spell(int who); /* module prototype */
extern void spell_ray_fan(int a0, int a1, int range, int dmg, int mask, int mark, int kind, int snd, int px, int py); /* module prototype */
extern void spell_flame_strike(int i); /* module prototype */
extern void spell_turn_undead(int i, int evil); /* module prototype */
/* earlier note (under -oimert): 3466/3463, normalised sdiff 25: spell effect switch. Failure path of the target-picking cases needs the odd else { if (t == -1) r = -1; else r = 0; } (reproduces the original cmp eax,eax stub). Left: (1) the original keeps who live in ebx to the end of the function (returning r + who reproduces cases 0x1 and 0x1a exactly, i.e. some use of who after the switch is missing); (2) case 0x4 multiply-by-0x2a30 register choice (+4 bytes). */
/* Round 52 (7 compiles): the +14 is the three party_class_level(..) * 0x2a30 sites: the multiply-by-constant expansion copies the call result into EDI here (mov edi,eax ... lea eax,[eax*4]; sub eax,edi; mov edi,eax) where the original copies it into EDX and builds the product in EDI (lea edi,[eax*4]; sub edi,eax); constant first, the product held in t, either site alone: code identical. Allocation of the expansion temps, not reached. */
extern int g_party_x, g_party_y, g_party_facing, g_snd_base_combat, g_light_boost, g_see_illusions_count, g_ui_saved_panel_left, g_ui_saved_panel_right;
extern unsigned char g_world_active, g_portrait_dirty, g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern short g_detect_undead_count, g_detect_magic_count; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
extern void clock_state_push(int), clock_state_pop(void), party_break_invisibility(int);
extern void shade_set_boost(int), hud_draw_party_panels(int), party_set_slot_identified(int, int, int);
extern void hud_party_say(int, int);
#include "dice.h"
#define g_monster_types ((char *)g_monster_types)
#define missile_launch ((void (*)(int, int, int, int, int))missile_launch)
#define snd_sfx_queue ((void (*)(int, int, int, int))snd_sfx_queue)
extern int party_class_level(int, int), clock_game_ticks(void);
#undef M00064d80_ay
#undef M000718e0_iO
#undef g_monster_types
#undef MASK
#define M000718e0_iO ((struct party_member *)&g_party)
#define M00064d80_ay ((struct MF *)g_monsters)
#define MTF(t, o) (*(int *)(g_monster_types + M00064d80_ay[t].type * 0x45 + (o)))
#define PF ((unsigned char *)g_click_boxes - 0x72a) /* STANDIN: the portrait flags g_portrait_dirty[] addressed through the neighbouring array g_click_boxes, so that this function takes no address of g_portrait_dirty: the scalar store of the inlined ui_restore_side_panels keeps its -oa memory node (pass-1 list as with the old alias) */
/* spell_cast @ 0001b950: cast spell sp for character who */
int spell_cast(unsigned sp, int who)
{
    int r, d, t, k;
    r = 1;
    clock_state_push(0);
    g_world_active = 0;
    switch (sp) {
    case 1:
        party_break_invisibility(who);
        spell_ray_fan(-0x3c, 0x3c, 7, 2 * (d = party_class_level(4, who)) + FUN_0002c328(1, 3, 0, 0), 0x2100, 1, 8, 7, g_party_x, g_party_y); /* STANDIN: level named in the argument (adds a conflict node in case 1: the 0x2a30 / 0x45 / 0x248 temp ties) */
        break;
    case 10:
        d = spell_pick_direction(1);
        party_break_invisibility(who);
        spell_ray_fan(d - g_party_facing, d - g_party_facing, 0x14, FUN_0002c328(3, 6, 0, 0), 0x2100, 0, 8, 0, g_party_x, g_party_y);
        break;
    case 0x7a:
        t = spell_pick_monster();
        if (t != -1) spell_flame_strike(t);
        else r = 0;
        break;
    case 0x35:
        d = spell_pick_direction(1);
        party_break_invisibility(who);
        spell_ray_fan(d - g_party_facing, d - g_party_facing, 0x14, FUN_0002c328(3, 6, 0, 0), 0x900, 0, 9, 0x3d, g_party_x, g_party_y);
        break;
    case 0x1f:
        t = spell_pick_monster();
        if (t != -1) {
            party_break_invisibility(who);
            spell_ray_fan(-0xb4, 0xb4, 7, FUN_0002c328(3, 0xa, 0, 0), 0x900, 1, 9, 0x2c, M00064d80_ay[t].col, M00064d80_ay[t].row);
        } else r = 0;
        break;
    case 0:
        r = spell_cast_on_member(1, 0, 0, 0, 3, who, 0, 0x438);
        break;
    case 4:
        M000718e0_iO[who].effects |= 2;
        t = party_class_level(4, who);
        t *= 0x2a30;
        d = t; /* STANDIN: the product copied to a local for the sum (sum in a fresh register, lea edx,[eax+edi]) */
        M000718e0_iO[who].effect_timer[1] = clock_game_ticks() + d;
        PF[who] = 1; /* STANDIN: PF view */
        snd_sfx_queue(g_snd_base_combat + 0x34, 0xff, 0, 1);
        shade_set_boost(g_light_boost);
        break;
    case 0x55:
        M000718e0_iO[who].effects |= 0x400;
        t = party_class_level(3, who) + 10;
        t *= 0x2a30;
        M000718e0_iO[who].effect_timer[10] = t + clock_game_ticks();
        PF[who] = 1; /* STANDIN: PF view */
        snd_sfx_queue(g_snd_base_combat + 0x35, 0xff, 0, 1);
        shade_set_boost(g_light_boost);
        break;
    case 3:
        M000718e0_iO[who].effects |= 0x40000;
        M000718e0_iO[who].effect_timer[18] = clock_game_ticks() + 0x438;
        g_detect_undead_count++;
        PF[who] = 1; /* STANDIN: PF view */
        snd_sfx_queue(g_snd_base_combat + 0x14, 0xff, 0, 1);
        break;
    case 0x70:
        M000718e0_iO[who].effects |= 0x8000;
        PF[who] = 1; /* STANDIN: PF view */
        snd_sfx_queue(g_snd_base_combat + 0x22, 0xff, 0, 1);
        break;
    case 6:
        r = spell_cast_on_member(4, 2, 0, party_class_level(4, who) * 5, 0x42, who, 0, 0x438);
        break;
    case 0xb:
        r = spell_cast_on_member(8, 3, 1, party_class_level(4, who) + 3, 6, who, 0, 0x438);
        break;
    case 0x17:
        r = spell_cast_on_member(0x10, 4, 1, party_class_level(4, who) + 3, 0x25, who, 0, 0x438);
        break;
    case 0x37:
        r = spell_cast_on_member(0x80, 7, 0, party_class_level(4, who) * 10, 0x18, who, 0, 0x2a30);
        break;
    case 0x20:
        r = spell_cast_on_member(0x40, 6, 0, 0, 0x45, who, 0, 0x438);
        break;
    case 0x50:
        r = spell_cast_on_member(0x100, 8, 2, 6, 5, who, 0, 0x438);
        break;
    case 0x54:
        r = spell_cast_on_member(0x200, 9, 1, 6, 0x30, who, 0, 0x438);
        break;
    case 0x1b:
        spell_invisibility(who);
        break;
    case 0x5d:
        r = spell_cast_on_member(0x10000, 0x10, 4, party_class_level(3, who), 0x44, who, 0, 0x438);
        break;
    case 0x5a:
        r = spell_cast_on_member(0x800, 0xb, 3, party_class_level(3, who) + 1, 2, who, 0, 0x438);
        break;
    case 0xc:
        snd_sfx_queue(g_snd_base_combat + 0x2d, 0xff, 0, 1);
        PF[0] = 1; /* STANDIN: PF view */
        PF[1] = 1; /* STANDIN: PF view */
        PF[2] = 1; /* STANDIN: PF view */
        PF[3] = 1; /* STANDIN: PF view */
        g_ui_saved_panel_left = g_spellpanel_open;
        g_ui_saved_panel_right = g_spellpanel_open_1;
        g_spellpanel_open = g_spellpanel_open_1 = 0;
        hud_draw_party_panels(1);
        spell_play_fx(who, 5, 0);
        ui_restore_side_panels();
        for (k = 0; k < 0x15; k++) party_set_slot_identified(who, k, 1);
        PF[who] = 1; /* STANDIN: PF view */
        r = 1;
        break;
    case 0x51:
        r = spell_cast_on_member(-1, 0x51, 3, -1, 0x10, who, 1, 0);
        break;
    case 0x6e:
        r = spell_cast_on_member(-1, 0x6e, 3, -1, 0x11, who, 1, 0);
        break;
    case 0x78:
        r = spell_cast_on_member(-1, 0x78, 3, -1, 0xe, who, 1, 0);
        break;
    case 0x64:
        r = spell_cast_on_member(-1, 0x64, 4, -1, 0xf, who, 1, 0);
        break;
    case 0x71:
        r = spell_cast_on_member(-1, 0x71, 4, -1, 0x3c, who, 1, 0);
        break;
    case 0x68:
        r = spell_cast_on_member(-1, 0x68, 4, -1, 0x41, who, 1, 0);
        break;
    case 0x82:
        r = spell_cast_on_member(-1, 0x82, 3, -1, 0x26, who, 1, 0);
        break;
    case 2:
        r = spell_conjure_hand_item(0x7e, who, 0xa, 1, 0, party_class_level(4, who) + 3, 0x438);
        break;
    case 0x1d:
        r = spell_conjure_hand_item(0x7f, who, 0x47, 2, 1, 1, 0x2a30);
        break;
    case 0x32:
        r = spell_conjure_hand_item(0x80, who, 0xb, 4, 2, party_class_level(4, who), 0x438);
        break;
    case 0x52:
        r = spell_conjure_hand_item(0x81, who, -1, -1, -1, -1, -1);
        break;
    case 0x6f:
        r = spell_conjure_hand_item(0x82, who, 8, -1, -1, -1, -1);
        break;
    case 0x79:
        r = spell_conjure_hand_item(0x83, who, 8, -1, -1, -1, -1);
        break;
    case 0x83:
        r = spell_conjure_hand_item(0x84, who, 0x23, -1, -1, -1, -1);
        break;
    case 0x5b:
        r = spell_conjure_hand_item(0x85, who, 0x1f, 0x80, 7, party_class_level(3, who) / 2 + 4, 0x438);
        break;
    case 0x34:
        r = spell_conjure_hand_item(0x86, who, 0x33, 0x100, 8, party_class_level(4, who), 0x438);
        break;
    case 0x18:
        t = spell_pick_monster();
        if (t != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x43, 0xff, 0, 1);
            if (!(MTF(t, 0x32) & 1)) M00064d80_ay[t].fl |= 0x80;
        } else {
            if (t == -1) r = -1; else r = 0; /* STANDIN: a second test of t on the shared t == -1 path - the dead cmp eax,eax / jne the original keeps there */
        }
        break;
    case 0x1a:
        t = spell_pick_monster();
        if (t != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x2a, 0xff, 0, 1);
            if (!(MTF(t, 0x31) & 0x102)) {
                M00064d80_ay[t].fl |= 8;
                M00064d80_ay[t].timer = (party_class_level(4, who) + FUN_0002c328(1, 4, 0, 0)) * 0x438;
            }
        } else {
            if (t == -1) r = -1; else r = 0; /* STANDIN: a second test of t on the shared t == -1 path - the dead cmp eax,eax / jne the original keeps there */
        }
        break;
    case 0x19:
        t = spell_pick_monster();
        if (t != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x27, 0xff, 0, 1);
            if (!(MTF(t, 0x31) & 0x108)) {
                M00064d80_ay[t].fl |= 8;
                M00064d80_ay[t].timer = party_class_level(4, who) * 0x870;
            }
        } else {
            if (t == -1) r = -1; else r = 0; /* STANDIN: a second test of t on the shared t == -1 path - the dead cmp eax,eax / jne the original keeps there */
        }
        break;
    case 0x5c:
        t = spell_pick_monster();
        if (t != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x28, 0xff, 0, 1);
            if (!(MTF(t, 0x31) & 0x108)) {
                M00064d80_ay[t].fl |= 8;
                M00064d80_ay[t].timer = party_class_level(3, who) * 0x870;
            }
        } else {
            if (t == -1) r = -1; else r = 0; /* STANDIN: a second test of t on the shared t == -1 path - the dead cmp eax,eax / jne the original keeps there */
        }
        break;
    case 0x29:
        t = spell_pick_monster();
        if (t != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x29, 0xff, 0, 1);
            if (!(MTF(t, 0x31) & 0x110)) {
                M00064d80_ay[t].fl |= 8;
                M00064d80_ay[t].timer = party_class_level(4, who) * 0x438;
            }
        } else {
            if (t == -1) r = -1; else r = 0; /* STANDIN: a second test of t on the shared t == -1 path - the dead cmp eax,eax / jne the original keeps there */
        }
        break;
    case 0x67:
        spell_party_buff(who);
        PF[who] = 1; /* STANDIN: PF view */
        break;
    case 0x1c:
        d = spell_pick_direction(1);
        missile_launch(1, d, who, g_party_y, g_party_x);
        break;
    case 0x15:
        d = spell_pick_direction(1);
        missile_launch(0, d, who, g_party_y, g_party_x);
        break;
    case 0xf:
        d = spell_pick_direction(1);
        missile_launch(2, d, who, g_party_y, g_party_x);
        break;
    case 0x28:
        d = spell_pick_direction(1);
        missile_launch(3, d, who, g_party_y, g_party_x);
        break;
    case 0x16:
        d = spell_pick_direction(1);
        missile_launch(4, d, who, g_party_y, g_party_x);
        break;
    case 0x56:
        r = spell_conjure_hand_item(0xa5, who, 0x38, -1, -1, -1, -1);
        break;
    case 5:
        d = spell_pick_direction(1);
        missile_launch(6, d, who, g_party_y, g_party_x);
        break;
    case 0x66:
        snd_sfx_queue(g_snd_base_combat + 0x3b, 0xff, 0, 1);
        r = spell_cast_on_member(0x4000, 0xe, 2, 0, 0x42, who, 0, 0);
        break;
    case 0x7b:
        snd_sfx_queue(g_snd_base_combat + 0x3f, 0xff, 0, 1);
        r = spell_cast_on_member(0x7b, 0x7b, 1, 0, 0x42, who, 1, 0);
        break;
    case 0xe:
        spell_lock_door(spell_pick_direction(0));
        break;
    case 0xd:
        spell_knock(spell_pick_direction(0));
        break;
    case 0x14:
        snd_sfx_queue(g_snd_base_combat + 0x16, 0xff, 0, 1);
        spell_dispel_magic(-1);
        break;
    case 0x65:
        t = g_snd_base_combat; /* STANDIN: sound number built in a local */
        t += 0x17; /* STANDIN: (with the line above) lifts the sum temp's savings; flips the case-0x18 type*0x45 / base tie */
        snd_sfx_queue(t, 0xff, 0, 1);
        spell_dispel_magic(-1);
        break;
    case 0x57:
        r = spell_cast_on_member(-1, 0x57, 3, -1, 0x10, who, 1, 0);
        break;
    case 0x36:
        if (!(M000718e0_iO[who].effects & 0x20000)) g_see_illusions_count++;
        snd_sfx_queue(g_snd_base_combat + 0x46, 0xff, 0, 1);
        M000718e0_iO[who].effects |= 0x20000;
        t = party_class_level(3, who) * 0x438;
        M000718e0_iO[who].effect_timer[17] = clock_game_ticks() + t;
        PF[who] = 1; /* STANDIN: PF view */
        break;
    case 0x21:
        spell_wizard_eye();
        break;
    case 0x33:
        spell_death_spell(who);
        break;
    case 0x1e:
        snd_sfx_queue(g_snd_base_combat + 0x15, 0xff, 0, 1);
        hud_party_say(who, 0x31d);
        break;
    case 0x53:
        if (!(M000718e0_iO[who].effects & 0x100000)) g_detect_magic_count++;
        snd_sfx_queue(g_snd_base_combat + 0x13, 0xff, 0, 1);
        M000718e0_iO[who].effects |= 0x100000;
        M000718e0_iO[who].effect_timer[20] = clock_game_ticks() + 0x2a30;
        PF[0] = 1; /* STANDIN: PF view */
        PF[1] = 1; /* STANDIN: PF view */
        PF[2] = 1; /* STANDIN: PF view */
        PF[3] = 1; /* STANDIN: PF view */
        break;
    case 0x58:
        if (M000718e0_iO[who].cls[0] == 1) spell_turn_undead(who, 1);
        else spell_turn_undead(who, 0);
        r = -2;
        break;
    case 0x5e:
        r = spell_pray_boost(who);
        break;
    case 0x5f:
        r = spell_study_boost(who);
        break;
    }
    clock_state_pop();
    g_world_active = 1;
    return r;
}

#undef PF
#undef MTF
#undef M00064d80_ay
#undef M00064d80_ay
#undef M000718e0_iO
#undef g_monster_types
#undef missile_launch
#undef snd_sfx_queue
#undef MTF

/* ---- module data _DATA 0005669c-000567dc (docs/data/dataown.CODE2.csv: inferred), generated by tools/data2c.py */
char *g_effect_possessive_fmt = "%s's ";
char *g_effect_wears_off = " wears off.";
char *g_missile_unload_error = "error unloading spell.";
char *g_cast_where_prompt = "where do you wish to cast the spell?";
char *g_cast_no_monsters = "no visible creatures upon which to cast this spell.";
char *g_cast_pick_monster = "upon which creature is the spell to be cast? (esc aborts)";
char *g_member_resurrected = "%s is resurrected.";
char *g_member_not_resurrectable = "%s cannot be resurrected.";
char *g_no_resurrect_elf = "you cannot resurrect an elf.";
char *g_cast_pick_member = "cast spell on which character?";
char *g_member_still_alive = "%s is still alive.";
unsigned char g_missile_dice[36] = { 1, 6, 0, 1, 1, 6, 0, 1, 2, 4, 0, 0, 1, 4, 1, 1, 4, 6, 0, 0, 1, 4, 0, 1, 1, 4, 0, 1, 1, 4, 0, 1, 1, 2 };
struct T13_FX g_spell_fx_anims[6] = {
    0x42, 0x138, 4, 0xf, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 1, 5, 0, 0, 0, 0, 0,
    0x43, 0x138, 4, 0x11, 0, 1, 2, 3, 2, 4, 2, 3, 2, 4, 2, 3, 2, 4, 2, 1, 0, 0, 0, 0,
    0x44, 0x138, 4, 0x11, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 1, 0, 0, 0, 0,
    0x45, 0x138, 4, 0x11, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 1, 0, 0, 0, 0,
    0x46, 0x138, 4, 0x11, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 1, 0, 0, 0, 0,
    0x47, 0x114, 4, 8, 0, 1, 2, 3, 4, 5, 6, 7
};
signed char g_turn_undead_table[24] = {
    0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x14, 0x13, 0x10, 0xd, 10, 7, 4, 0,
    0, -1, -1, -2, -2, -2, -2, -2
};
short g_spell_item_ids[9] = { 0x7e, 0x7f, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86 };
/* ---- end of module data _DATA */
