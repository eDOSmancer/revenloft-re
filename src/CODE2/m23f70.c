#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
short g_handover_items[22];
int g_handover_ident_bits;
struct TM g_dialogue_timers[5];
int g_piece_count;
unsigned char g_dialogue_script[4096];
unsigned char g_dialogue_answer_text[1024];
/* BSS end */
/* Module: dialogue_load_script, gfx_draw_text_wrapped, dialogue_expand_alternatives, dialogue_load_answers, dialogue_draw_answers, dialogue_select_variant, snd_play_voice,
   dialogue_say_line, party_load_npc_template, party_find_npc, npc_leave_farewell, npc_store_template, party_drop_pack, dialogue_choose_member_to_drop,
   party_receive_handed_items, party_npc_join, party_give_item, item_drop_at_party, dialogue_add_answer, dialogue_remove_answer, dialogue_hide_monsters,
   dialogue_draw_frame_corners, item_count_in_container, party_has_all_item_pieces, script_step, dialogue_call_script, dialogue_goto_script, dialogue_speak_answer,
   dialogue_draw_party_panel, dialogue_run_timers, dialogue_answer_menu, story_dissolve_fixture_4e, dialogue_play, dialogue_draw_screen_frame, dialogue_start_encounter
   Verified module (2026-11-17; was a module file from tools/modfile.py, round 61). */
/* names inside g_container_types (tools/dataview.py): views of the object its module defines */
extern unsigned char g_container_types;
#define g_container_type0_slots_p (*(short * *)((char *)&g_container_types + 0x5))
/* ---- from src/CODE2/f23f70.c */
/* dialogue_load_script @ 00023f70: load a script block */
extern int res_group_file(int); extern void pf_file_seek_entry(int, int); extern int pf_file_read(void *, unsigned, int);
extern int g_res_base_dialogue, g_dialogue_script_base, g_dialogue_pc; extern unsigned char g_dialogue_script[4096];
void dialogue_load_script(int a)
{
    int n, h;
    h = res_group_file(9);
    n = 0;
    pf_file_seek_entry(g_res_base_dialogue + a + g_dialogue_script_base, h);
    pf_file_read(&n, 2, h);
    pf_file_read(g_dialogue_script, n * 2, h);
    g_dialogue_pc = 0;
}

/* ---- from src/CODE2/f23fd4.c */
/* Round 53 (module 0x23f70 -oa, 2 compiles + 1 scheduler trace with operands, wcctrace h_sched_pick now prints opcode/operands): the block 0x2405c.. is pre-scheduled as step-load(41) add x(42, height 4) brk=0(43, height 2) sp=0(44) e-load(45, height 6: eax anti-dependence on the add) ...; ScheduleIns (bottom-up) has add and brk ready after the e-load and takes the higher one (add), so brk fills the load slot. For the original order brk must not be ready before the add: brk's store must DEPEND on the add (height 6), and no tie-break (stall cost 0 both, stallable add 2 > brk 0) gives it otherwise. redefby.c: a store to v+4 (N_TEMP alias of v) and a store to the parameter x (N_TEMP) are dependent only if one is volatile, both DeAlias to one temp, or one is N_INDEXED with no base and the other USE_ADDRESS. So in the original either x had its address taken (and brk was stored through a free index) or x and brk were one aggregate - x is the parameter slot [esp+0x2c], so neither reading is a C form we know; volatile is a device. Most likely untested cause: brk (or the whole sp/brk/cnt record) accessed through a pointer the optimiser folded back to the frame (N_INDEXED kept), with x address-taken by the centring call's prototype. */
/* (gfx_draw_text_wrapped is compiled for its neighbour: the next function's exit jumps into its epilogue) */
/* Round 52 (6 compiles + scheduler trace): `v.brk = v.sp = 0` / `v.sp = v.brk = 0` / `x = step + x` / brk before the add / a comma expression: all unchanged (the store fills the load slot of `add [x],eax`). Reading of inssched.c: two stores to different temps are independent unless one result is N_INDEXED and the other operand has USE_ADDRESS (redefby.c ZapsTemp), so the original had a dependency here that ours lacks (x address-taken, or brk stored through an index form); no natural source for either found. */
/* Round 51 (module 0x23f70 -oa, real 10.0a, ~30 compiles): SIZE EXACT (322), 2 lines left. Regions of the +18: (a) brk's dead reset and frame slot (+30 when split): sp, brk, cnt are one 12-byte local struct (frame [0]/[4]/[8] in member order; a struct temp has aliases, so SplitVars leaves it whole and InsDead keeps the reset; 8-byte structs and the 16-byte one with e are scalarised and fail); (b) the shared `brk = 1` block after the sp path (-2): the inner for(;;) exits are `e--; break;` / `e = p; break;` and `brk = 1;` follows the loop; CloneCode copies that 13-byte block into the near jump of the e = p exit, not into the short jump of the e-- exit; (c) the str copy (+2): the parameter str is the walking pointer itself (no local s); (d) `*e = c; str = e + 1;` (+2: e loaded once, lea). Left: the scheduler fills the load-use slot of `x += step` with `brk = 0` (original: no fill; every source order of the five statements tried: 2-7 lines). dialogue_expand_alternatives now matches (build). */
/* NEAR MISS Round 38 (module 0x23f70 -oa, real 10.0a, 3 compiles): the round-31 form (inner for(;;), exits `e--; brk = 1; break;` / `e = p; brk = 1; break;`, x += step before the brk reset) with `volatile int brk` gives 64 lines and 324/322 bytes (draft 66, 340/322; non-volatile 64, 292): what is left is the str copy (mov eax,[str]; mov ebp,eax instead of loading ebp) and the cnt/brk slots exchanged ([4]/[8]). So the original's brk is a memory variable whose dead reset is kept; volatile is a device and is not applied. Open: a natural reason for brk to stay in memory (address taken, aggregate member). */
/* Round 50 (dialogue_expand_alternatives, 1 module compile, compare report): dialogue_expand_alternatives's own code equals the original; matchlib fails it on one byte, the je displacement into gfx_draw_text_wrapped's `pop esi; pop ebx; ret`. That displacement depends only on gfx_draw_text_wrapped's epilogue shape and its end alignment (size mod 4: the filler before 0x24118 is 2 bytes in the original, 322 = 2 mod 4; ours is 340 = 0 mod 4 with 3 filler bytes after the ret), not on its exact size: any gfx_draw_text_wrapped of the same epilogue with size = 2 mod 4 makes dialogue_expand_alternatives match in place. */
/* Round 49 (read, OW1 cg insdead.c / splitvar.c, no compile): why brk stays in memory with its dead reset. InsDead keeps every store to a temp that has a useful read anywhere (it works per name, not per web), so the reset survives exactly when brk is NOT split into webs: SplitVars skips a name only when it has aliases (op->t.alias != op), and InitVisitedTemps keeps USE_ADDRESS / VAR_VOLATILE names. The non-volatile draft is split (the reset web has no read and is freed, the test web goes to EAX and the optimiser threads the brk = 1 / test pair: 292 bytes). So the original's brk had its address taken, was volatile, or was accessed through another type (an alias); the listing shows no &brk use, so the open lever is an alias view (a union / cast access of brk) or an address taken in code that generates nothing. dialogue_expand_alternatives still waits on this function's size (its je into the epilogue). */
/* NEAR MISS (round 31, gfx_draw_text_wrapped in module 0x23f70 -oa, 9 real compiles): the original's control flow is an inner for(;;) whose two exits store brk = 1 and jump straight to the outer `if (brk)` (no inner brk test; the space path jumps to the body top). That form (exits `e--; brk = 1; break;` / `e = p; brk = 1; break;`) gives the original jumps and 64 lines but 292/322 bytes: our brk splits into a web without the reset `brk = 0` (dead) and lives in EAX, while the original keeps the dead reset and brk in a frame slot (5 slots: sp, brk, cnt, e, lw; s in EBP). Tested: do-while(!brk), else-if chain, continue form, goto into the body (304-348 bytes, 63-115 lines). Most likely untested cause: a read of brk on a path from the reset that leaves no code. Not applied (size further from the original). */
/* Round 18: dialogue_expand_alternatives (6 lines): the `]` skip loop runs on a copy in eax in the original (split live range of s). `s++; while (*s++ != ']');` moves s and d to other registers (31 lines); p = s / p = s + 1 / `while (*s++ != '|') *d++ = s[-1]` forms stay at 6-8. Round 27 (dialogue_expand_alternatives, module 0x23f70 -oa, 2 real): the original computes s+1 once at the loop top (lea eax,[esi+1]) and s then alternates between eax and esi in the inner loops; the final skip copies esi to eax, loops on eax and copies back (p not coalesced with s+1); ours coalesces p with esi. Instrument gate STRUCTURE (no trace). Tested: q in an inner block (same 26), an index k (95). Most likely untested cause: p live beyond s = p in the original (s and p both used afterwards, e.g. the outer loop continued through p). */
/* NEAR MISS (round 23, module 0x23f70 -oa, 38 worklist lines: a. first difference: a counter kept in ebp in the original lives in [esp+0x10] here, and the copies around it; allocation, no compile spent) ~35 instr (register choice): signed chars, `while (!brk)` inner loop and a local copy of the string give the original frame (5 slots, brk in memory). Remaining: the original keeps the string pointer s in ebp and the line end e in a stack slot; here e gets ebp and s is spilled. Declaration order has no effect */
/* gfx_draw_text_wrapped @ 00023fd4: print s word-wrapped to width w in font f, one line per step; mode 1 centres each line; returns the line count */
extern void text_draw_centred(int, int, int, char *, int), text_draw_at(int, int, char *, int); extern int text_char_width(char, int);
int gfx_draw_text_wrapped(int center, int x, int y, int step, int maxw, char *s, int font)
{
    int lines, sp, len, w;
    volatile int brk; /* STANDIN: volatile keeps brk a memory name (no SplitVars web), so its dead reset brk = 0 and its frame slot stay as in the original */
    char *e, *p, c;
    lines = 0; brk = 0; sp = 0;
    if (*s) {
        e = s;
        for (;;) {
            if (brk) {
                c = *e;
                *e = 0;
                if (center == 1) text_draw_centred(x, 0, 0x140, s, font);
                else text_draw_at(x, y, s, font);
                lines++;
                if (c == 0) break;
                x += step;
                brk = 0;
                sp = 0;
                *e = c;
                s = e + 1;
                while (*s == ' ') s++;
            }
            len = w = 0;
            p = s;
            for (;;) {
                len += w;
                e = p;
                w = sp;
                while (*p != ' ' && *p != 0 && *p != 1) w += text_char_width(*p++, font);
                if (len + w > maxw) {
                    e--;
                    break;
                }
                if (*p == 0 || *p == 1) {
                    e = p;
                    break;
                }
                sp = text_char_width(' ', font);
                p++;
            }
            brk = 1;
        }
    }
    return lines;
}

extern void text_draw_centred(int, int, int, char *, int), text_draw_at(int, int, char *, int); extern int text_char_width(char, int);

/* Round 29 (real 10.0a in module 0x23f70 -oa, 9 variants; DOSBox match.py agrees): the ']' skip written
   `while (*p != ']') p++; s = p + 1;` gives the original's copy (mov eax,esi; loop on eax; mov esi,eax): 9 -> 1 line.
   The one line left is `je` at 0x40 into the preceding function's epilogue (rel8 -5 in the original, -6 here):
   gfx_draw_text_wrapped compiles to 340 bytes instead of 322, so the alignment ahead of this function differs. Blocked by
   predecessor gfx_draw_text_wrapped; solve that first, then this one should match without change. */
/* + dialogue_expand_alternatives (same module: its exit jumps into this function's epilogue): NEAR MISS 5 instr, the last ']' skip loop runs on a temporary in eax (mov eax,esi; loop; mov esi,eax) in the original, here directly on s. Tried p/c temporaries, do-while, a p for the whole parse */
void *memset(void *, int, unsigned);
#include "chars.h"
#define g_member0_flags (g_party[0].status)

/* dialogue_expand_alternatives @ 00024118: copy s to d, keeping the first alternative of each [b | a] group when several members are alive, the second when one is */
void dialogue_expand_alternatives(unsigned char *s, unsigned char *d, int n)
{
    int k; int cnt; unsigned char *p;
    memset(d, 0, n);
    cnt = 0;
    for (k = 0;4 > k; k += 1) if (!(*(unsigned short *)((char *)&g_member0_flags + k * 0x248) & 0xc000)) cnt++;
    while (*s) {
        if (*s == '[') {
            s += 1;
            if (cnt == 1) {
                while (*s++ != '|') ;
                while (*s != ']') *d++ = *s++;
                s++;
            } else {
                while (*s != '|') *d++ = *s++;
                p = 1 + s;
                while (*p != ']') p++;
                s = p + 1;
            }
        } else *d++ = *s++;
    }
}

/* ---- from src/CODE2/f241b8.c */
extern void dialogue_expand_alternatives(unsigned char *s, unsigned char *d, int n); /* module prototype */
/* dialogue_load_answers @ 000241b8 */
struct PX { unsigned short id, pad; };
extern void res_string_get(void *, int); 
extern int g_dialogue_answer_count, g_dialogue_text_base; extern struct PX g_dialogue_answers[4]; extern unsigned char g_text_buf[], g_dialogue_answer_text[1024];
void dialogue_load_answers(void)
{
    int k; unsigned char *buf;
    g_dialogue_answer_count = 0;
    buf = g_dialogue_answer_text;
    for (k = 0; k < 4; k++, buf += 0x100) {
        if (g_dialogue_answers[k].id != 0xffff) {
            g_dialogue_answer_count++;
            res_string_get(g_text_buf, g_dialogue_answers[k].id + g_dialogue_text_base);
            dialogue_expand_alternatives(g_text_buf, buf, 0x100);
        }
    }
}

/* ---- from src/CODE2/f24218.c */
extern int gfx_draw_text_wrapped(int mode, int x, int y, int step, int w, char *str, int f); /* module prototype */
/* dialogue_draw_answers @ 00024218: draw the four script picture slots (names and portraits) */
/* struct PX: defined above */
extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), text_set_colour(int), text_draw_at(int, int, char *, int), text_draw_char(int, int); extern char *str_int_to_dec(int);
extern int g_draw_page, g_res_base_dialogue; extern struct PX g_dialogue_answers[4]; extern char g_dialogue_text_remap[]; extern unsigned char g_dialogue_answer_text[1024];
void dialogue_draw_answers(int sel, int all)
{
    int k;
    gfx_set_draw_page(g_draw_page);
    if (sel == -1) gfx_draw_resource_picture(0x1e, 0xac, g_res_base_dialogue + 3, 9);
    gfx_draw_resource_picture(0xdc, 0, g_res_base_dialogue + 2, 9);
    for (k = 0; k < 4; k++) {
        if (g_dialogue_answers[k].id != 0xffff) {
            if (k == sel) text_set_colour((int)g_dialogue_text_remap);
            else text_set_colour(0);
            if (k == sel || all) {
                text_draw_at(0xdd + k * 0x16, 0x17, str_int_to_dec(k + 1), 1);
                text_draw_char(0x3a, 1);
                gfx_draw_text_wrapped(0, 0xdd + k * 0x16, 0x1f, 10, 0x10a, g_dialogue_answer_text + k * 0x100, 1);
            }
        }
    }
    text_set_colour(0);
}

/* ---- from src/CODE2/f2430c.c */
#define M00063020_bP ((unsigned short *)g_dialogue_script)
#define M000718e0_iO ((unsigned char *)&g_party)
/* Round 53 (module 0x23f70 -oa, 2 compiles): the walk as `for (;; g_dialogue_pc += 2) { p = &g_dialogue_script[g_dialogue_pc]; ...}` (one more 2/4 constant in the loop): 173 lines; without p (table at each use): compiler error exit. The constant tie (1 / 4 / 2 at eight uses) stands; one more use of 2 or 4 or one fewer of 1 in the loop decides it (found = 1 is the extra use of 1 here). */
/* dialogue_select_variant @ 0002430c: evaluate the current script condition list against the active character; -oa without loop optimisation (-ol would cache the constant 1 in ebp) */
/* Round 49 (2 compiles, 1 trace): the replay on a new trace agrees with round 47 (constants 1 / 4 / 2 tie at 322 for EBP in pass 2; 4 or 2 first needs one INSERTED node: savings 0..283 at pre-sort 0 (for 4) / 1 (for 2), or 323..363 at 4, 6, 9, ...; no removal). The character record as struct party_member (c->alignment, c->race, c->cls[k], c->ab[k]) compiles to the same 4 lines: neutral, not kept. Most likely untested cause unchanged: one more value in the loop in the original (a constant or a cross-block local). */
/* In module 0x23f70 (-ox -oe -oa -ot, round of 2026-11-10): the only difference is -ol: the loop optimiser puts the
   constant of `found = 1` into ebp before the loop (`mov ebp,1` ... `mov ecx,ebp`); the original has `mov ecx,1`.
   Q1 no clobber; Q2 the extra value is the hoisted constant, live over the whole loop; Q3 -; Q4 the original never
   creates that value. Matches under the module flags without -ol (-oaimr -s -oe -ot); the other module functions
   need -ol. Tried: found/tgt assignment order, the loop as while + goto, a local copy of g_dialogue_pc (no -oa):
   the constant stays. Blocked. */
extern int g_dialogue_pc, g_dialogue_speaker;


/* Round 47 (module 0x23f70, -ol in force; 4 lines: push / pop ebp, mov ebp,1, mov ecx,ebp): the difference is NOT the flag but a three-way tie.
   Under -ol the loop's constants are CONST_TEMPs; 1, 4 and 2 have eight uses each (savings 322) and the first of them in the pass-2
   sort takes the free EBP. Ours: 1 first, and `found = 1` becomes `mov ecx,ebp`. The original must have had 4 or 2 first: neither
   has a MOV use (compares and adds keep their immediates), so EBP is never touched and 1 stays an immediate - that is the
   original's code. Replay (build/var/r47/tw.py on the real trace, equals the real sort): only an inserted node gives it (savings
   <= 283 at pre-sort 0, or >= 323 at 4, 6, 9, ...); no removal. Tried (4 compiles): p = &g_dialogue_script[g_dialogue_pc] at the loop
   top (173 lines), no p (1088 bytes), tgt before found = 1 (same). Most likely untested cause: one more constant in the loop in
   the original source (a ninth use of 2 or 4, or a constant the optimiser later folds away). */
int dialogue_select_variant(void)
{
    int found, tgt, one; /* STANDIN: one = the constant 1 through a local (see below) */
    unsigned short *p;
    unsigned char *c;
    one = 1; /* STANDIN: copy-propagated back to an immediate; the loop CONST_TEMP for 1 is then created after those for 2 and 4 (pass-2 pre-sort position 3 instead of 1), so 2 wins the 322-savings tie for EBP; 2 has no MOV use, EBP stays untouched and found = 1 stays mov ecx,1 as in the original */
    c = M000718e0_iO + g_dialogue_speaker * 0x248;
    found = 0;
    for (p = &M00063020_bP[g_dialogue_pc];; p += 2, g_dialogue_pc += 2) {
        if (*p == 0x21) break;
        if (*p == 0 && c[0x1a] == 0) goto hit;
        if (*p == 1 && c[0x1a] == 2) goto hit;
        if (*p == 2 && c[0x1a] == 4) goto hit;
        if (*p == 3 && c[0x1a] == 1) goto hit;
        if (*p == 4 && c[0x1a] == 3) goto hit;
        if (*p == 5 && c[0x1a] == 5) goto hit;
        if (*p == 6 && c[0x3d] > 0x10) goto hit;
        if (*p == 7 && c[0x3d] < 10) goto hit;
        if (*p == 8 && c[0x33] > 0x10) goto hit;
        if (*p == 9 && c[0x33] < 10) goto hit;
        if (*p == 0xa && c[0x39] > 0x10) goto hit;
        if (*p == 0xb && c[0x39] < 10) goto hit;
        if (*p == 0xc && c[0x35] > 0x10) goto hit;
        if (*p == 0xd && c[0x35] < 10) goto hit;
        if (*p == 0xe && c[0x37] > 0x10) goto hit;
        if (*p == 0xf && c[0x37] < 10) goto hit;
        if (*p == 0x10 && c[0x3b] > 0x10) goto hit;
        if (*p == 0x11 && c[0x3b] < 10) goto hit;
        if (*p == 0x12 && c[0x14] == 0) goto hit;
        if (*p == 0x13 && c[0x14] == 5) goto hit;
        if (*p == 0x14 && c[0x14] == 1) goto hit;
        if (*p == 0x15 && c[0x14] == 4) goto hit;
        if (*p == 0x16 && c[0x14] == 3) goto hit;
        if (*p == 0x17 && c[0x14] == 2) goto hit;
        if (*p == 0x12 && c[0x14] == 0) goto hit;
        if (*p == 0x18 && (c[0x14] == 5 || c[0x14] == 4 || c[0x14] == 3 || c[0x14] == 2)) goto hit;
        if (*p == 0x19 && (c[0x15] == 0 || c[0x16] == 0 || c[0x17] == 0)) goto hit;
        if (*p == 0x1a && ((signed char)c[0x15] == 2 || (signed char)c[0x16] == 2 || (signed char)c[0x17] == 2)) goto hit;
        if (*p == 0x1b && ((signed char)c[0x15] == 1 || (signed char)c[0x16] == 1 || (signed char)c[0x17] == 1)) goto hit;
        if (*p == 0x1c && ((signed char)c[0x15] == 4 || (signed char)c[0x16] == 4 || (signed char)c[0x17] == 4)) goto hit;
        if (*p == 0x1d && ((signed char)c[0x15] == 3 || (signed char)c[0x16] == 3 || (signed char)c[0x17] == 3)) goto hit;
        if (*p == 0x1e && ((signed char)c[0x15] == 5 || (signed char)c[0x16] == 5 || (signed char)c[0x17] == 5)) goto hit;
        if (*p == 0x1f && c[0x13] == 0) goto hit;
        if (*p == 0x20 && c[0x13] == 1) goto hit;
        continue;
    hit:
        if (!found) {
            found = one; /* STANDIN: found = 1 written through one (code: mov ecx,1) */
            tgt = p[1];
        }
    }
    if (!found) tgt = p[1];
    g_dialogue_pc += 2;
    return tgt;
}

#undef M00063020_bP
#undef M000718e0_iO
/* ---- from src/CODE2/f246b8.c */
/* snd_play_voice @ 000246b8 */
extern void snd_sfx_set_res_type(int); extern void snd_sfx_play(int);
void snd_play_voice(int a) { snd_sfx_set_res_type(10); snd_sfx_play(a); snd_sfx_set_res_type(6); }

/* ---- from src/CODE2/f246dc.c */
extern int gfx_draw_text_wrapped(int mode, int x, int y, int step, int w, char *str, int f); /* module prototype */
extern int dialogue_select_variant(void); /* module prototype */
extern void dialogue_run_timers(void); /* module prototype */
/* dialogue_say_line @ 000246dc: show the next dialogue line, play its voice sample (and the reply sample) and wait for a click */
#include "snd.h"
#define res_string_get ((void (*)(unsigned char *, int))res_string_get)
extern int mouse_poll_buttons(void); extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), gfx_page_copy_region(int, int, int, int, int);
#define g_dialogue_script_word_m1 ((unsigned short *)((char *)&g_dialogue_script - 2)) /* STANDIN: view, g_dialogue_script - 2 (element -1 of the table: the code indexes from 1) */
extern int g_dialogue_pc, g_res_base_dialogue, g_dialogue_text_base, g_draw_page, g_snd_base_dialogue, g_dialogue_voice_base, g_dialogue_id;  extern unsigned char g_text_buf[], g_opt_sound;
void dialogue_say_line(void)
{
    int n, r, snd; unsigned short v, v2;
    n = g_dialogue_pc + 1;
    v = g_dialogue_script_word_m1[n];
    g_dialogue_pc = n;
    r = dialogue_select_variant();
    gfx_set_draw_page(g_draw_page);
    gfx_draw_resource_picture(0x1e, 0xac, g_res_base_dialogue + 3, 9);
    res_string_get(g_text_buf, r + g_dialogue_text_base);
    gfx_draw_text_wrapped(0, 0x20, 0xaf, 0xc, 0x7b, g_text_buf, 1);
    if (v != 0xffff && g_opt_sound != 0 && g_snd_sfx_ready != 0) {
        snd = g_snd_base_dialogue + g_dialogue_voice_base + v;
        snd_sfx_set_res_type(10);
        snd_sfx_play(snd);
        snd_sfx_set_res_type(6);
        gfx_page_copy_region(g_draw_page, 8, 0xa0, 0xd2, 0xa0);
        while (mouse_poll_buttons()) dialogue_run_timers();
        while (!mouse_poll_buttons() && snd_sfx_is_playing()) dialogue_run_timers();
        snd_sfx_stop();
        if (g_dialogue_id == 9) {
            if (v == 2) v2 = 10;
            else v2 = 0xffff;
        } else if (g_dialogue_id == 0x17 && v == 0) {
            v2 = 2;
        } else {
            v2 = 0xffff;
        }
        if (v2 != 0xffff) {
            snd = g_snd_base_dialogue + g_dialogue_voice_base + v2;
            snd_sfx_set_res_type(10);
            snd_sfx_play(snd);
            snd_sfx_set_res_type(6);
            while (mouse_poll_buttons()) dialogue_run_timers();
            while (!mouse_poll_buttons() && snd_sfx_is_playing()) dialogue_run_timers();
            snd_sfx_stop();
        }
    } else {
        gfx_page_copy_region(g_draw_page, 8, 0xa0, 0xd2, 0xa0);
        while (mouse_poll_buttons()) dialogue_run_timers();
        while (!mouse_poll_buttons()) dialogue_run_timers();
    }
    gfx_page_copy_region(g_draw_page, 8, 0xa0, 0xd2, 0xa0);
}

#undef res_string_get
/* ---- from src/CODE2/f248f0.c */
/* party_load_npc_template @ 000248f0: fill party slot who from the next pregenerated character template, reset the run-time part, set up spells */
void *memmove(void *, const void *, unsigned); void *memset(void *, int, unsigned);
extern int advance_thac0(int); extern void spellbook_init_paladin(int, int), spellbook_init_cleric(int, int);
extern int g_dialogue_pc; 
#include "records.h"
#define M00063020_bP ((unsigned short *)g_dialogue_script)
#define M000718e0_iO ((struct party_member *)&g_party)
extern struct party_member g_npc_member_templates[];
void party_load_npc_template(int who)
{
    int t = M00063020_bP[g_dialogue_pc++];
    memmove(&M000718e0_iO[who], (void *)(t * 0x248 + (int)g_npc_member_templates), sizeof(struct party_member));
    memset((char *)M000718e0_iO[who].hand_cooldown, 0, (char *)&M000718e0_iO[who + 1] - (char *)M000718e0_iO[who].hand_cooldown);
    M000718e0_iO[who].thac0 = advance_thac0(who);
    M000718e0_iO[who].caster = 0;
    if (M000718e0_iO[who].cls[0] == 1) {
        M000718e0_iO[who].caster |= 4;
        spellbook_init_paladin(who, M000718e0_iO[who].level[0]);
    }
    if (M000718e0_iO[who].cls[0] == 4 || M000718e0_iO[who].cls[1] == 4 || M000718e0_iO[who].cls[2] == 4) {
        M000718e0_iO[who].inv[0] = 0xa6;
        M000718e0_iO[who].caster |= 2;
    }
    if (M000718e0_iO[who].cls[0] == 3) {
        M000718e0_iO[who].caster |= 1;
        spellbook_init_cleric(who, M000718e0_iO[who].level[0]);
    }
    if (M000718e0_iO[who].cls[1] == 3) {
        M000718e0_iO[who].caster |= 1;
        spellbook_init_cleric(who, M000718e0_iO[who].level[1]);
    }
    if (M000718e0_iO[who].cls[2] == 3) {
        M000718e0_iO[who].caster |= 1;
        spellbook_init_cleric(who, M000718e0_iO[who].level[2]);
    }
    M000718e0_iO[who].status |= 0x80;
}

#undef M00063020_bP
#undef M000718e0_iO
/* ---- from src/CODE2/f24a60.c */
/* party_find_npc: index of the party record named name whose flag word (+0x10) has bit 7 set, -1 if none */
/* Round 47: matches in module 0x23f70 under the module flags (-ox -oe -oa -ot, loop optimisation on) written as the plain index
   loop over the record table: `g_party[i].name` / `g_party[i].status` (struct party_member, include/records.h). The name address
   becomes the stepped register and the flag read keeps `imul edi,ebx,0x248` in every iteration, as the original. The earlier
   form (a stepped char pointer p beside o = i * 0x248) had the product reduced under -ol and matched only without it; the
   "module needs -ol, this function not" contradiction of recipe 41 is gone for this function. */
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)
int strcmp(const char *, const char *);

int party_find_npc(const char *name)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (strcmp(M000718e0_iO[i].name, name) == 0 && (M000718e0_iO[i].status & 0x80)) return i;
    }
    return -1;
}

#undef M000718e0_iO
/* ---- from src/CODE2/f24adc.c */
#define M000718e0_iO ((char *)&g_party)
/* npc_leave_farewell @ 00024adc: when character c is one of the named NPCs, show its portrait/voice and play its greeting */
int strcmp(const char *, const char *);
struct N { char *name; int pic, voice; };
extern struct N g_named_npc_table[10];
 extern int g_speech_voice;
extern void hud_party_say(int, int), quest_flag_clear(int), quest_flag_set(int);
void npc_leave_farewell(int c)
{
    int i;
    for (i = 0; i < 10; i++) {
        if (strcmp(g_named_npc_table[i].name, M000718e0_iO + c * 0x248) == 0) {
            if (!(*(unsigned short *)(M000718e0_iO + c * 0x248 + 0x10) & 0x4000)) {
                g_speech_voice = g_named_npc_table[i].voice;
                hud_party_say(c, g_named_npc_table[i].pic);
            }
            quest_flag_clear(i + 4);
            if (*(unsigned short *)(M000718e0_iO + c * 0x248 + 0x10) & 0x4000) quest_flag_set(i + 0xf);
            switch (i) {
            case 0: quest_flag_set(0x19); return;
            case 1: quest_flag_set(0x1c); return;
            case 2: quest_flag_set(0x11); return;
            case 3: quest_flag_set(0x21); return;
            case 6: quest_flag_set(0x23); return;
            case 9: quest_flag_set(0xe); return;
            }
            return;
        }
    }
}

#undef M000718e0_iO
/* ---- from src/CODE2/f24be0.c */
/* npc_store_template @ 00024be0: store a party member back into the NPC template it came from */
#include "chars.h"
#define g_npc_member_templates ((char *)g_npc_member_templates)
int strcmp(const char *, const char *); void *memmove(void *, const void *, unsigned); void *memset(void *, int, unsigned);

void npc_store_template(int i)
{
    int k; char *p = g_npc_member_templates;
    for (k = 0; k < 10; k++, p += 0x248) {
        if (strcmp(p, CHAR_REC(i)) == 0) {
            memmove(p, CHAR_REC(i), 0x248);
            memset(p + 0x40, -1, 0x2a);
            return;
        }
    }
}

#undef g_npc_member_templates
/* ---- from src/CODE2/f24c40.c */
/* party_drop_pack @ 00024c40 */
#include "chars.h"
extern unsigned char party_slot_identified(int, int); extern void floor_item_drop(int, int, int, int, int, int, int);
extern int g_party_x, g_party_y;
#define SLOT(i,k) (*(short *)(CHAR_REC(i) + 0x40 + (k) * 2))
void party_drop_pack(int i)
{
    int k;
    for (k = 0; k < 21; k++) {
        if (SLOT(i,k) != -1 && SLOT(i,k) != 0xa6)
            floor_item_drop(0x80, SLOT(i,k), party_slot_identified(i, k), g_party_x, g_party_y, 1, 0);
    }
}

#undef SLOT
/* ---- from src/CODE2/f24ca4.c */
extern int gfx_draw_text_wrapped(int mode, int x, int y, int step, int w, char *str, int f); /* module prototype */
extern int party_find_npc(const char *name); /* module prototype */
extern void npc_leave_farewell(int c); /* module prototype */
extern void npc_store_template(int i); /* module prototype */
extern void dialogue_draw_party_panel(void); /* module prototype */
/* MATCH (round 47, module 0x23f70 -oa): (1) the eligibility test is two statements with their own store (`if (fl & 0x140) e[k] = 1; else if (!(fl & 0x80) && !(fl & 0x4000)) e[k] = 1;`): same code (the compiler merges the stores), but the constant 1 then has three uses in the loop and ties with the table-address constant at 122 for EDI; (2) the mouse position and buttons are one record (`struct mouse_state g_mouse`, .x / .y / .b; include/records.h): three -oa memory nodes fewer, which lets the constant 1 win that tie (mov edi,1) and puts the two reduced inductions in edx / eax as the original. Either change alone leaves the 11 lines. */
/* Round 41: 17 -> 11 instruction lines in module 0x23f70 (504/501): declaration order `k, x, m, ...` (hill climb, real compiler, 80 variants) gives x in ecx / y in esi as the original. Left: the eligibility loop's two reduced inductions (k * 0x248 in eax, k * 4 in edx; the original edx / eax) and the constant 1 the original caches in edi; struct / table / cast spellings of the flag word and the store (5 variants) compile identically. */
/* NEAR MISS (round 23, module 0x23f70 -oa, 17 worklist lines) a. first difference: in the eligibility loop the record offset k*0x248 is in eax and k*4 in edx (orig edx / eax) and the constant 1 is not cached in edi; decision: the tie of the two reduced inductions (loopopts: newest temp to the first add in instruction order) and ConstToTemp for the constant 1. b. orig: done=0 in ebp doubles as memset 0, k ebx, m esi; loop edx=rec, eax=k*4, edi=1, increments rec first. c. tried (2 real, in module): the store through a stepped int *e (rec still eax, 17), the k == m test first as if/else (23, other code). Left: the induction/const-temp tie. Earlier: 51 instr (2 bytes): top = k * 0x50 + 0xd inside the loop is closest; the original caches the constant 1 in edi for the eligibility stores (edi is already saved for top + 0x20 in the click loop), keeps done in ebp and only who on the stack. Tried: top as a second loop variable (strength-reduced top + 0x20, worse), inline k * 0x50 forms */
/* dialogue_choose_member_to_drop @ 00024ca4: ask the player to pick a party member (ineligible members greyed out); copy the member's items for the hand-over and return the member */
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
extern int mouse_poll_buttons(void);
extern void gfx_page_show_back(void), ui_draw_stone_frame(int, int, int, int, int), gfx_page_show(int), ui_click_flush(void);
extern char *g_drop_member_prompt; extern int g_dialogue_member_greyed[], g_dialogue_id, g_draw_page, g_handover_ident_bits;
#include "records.h"
#define M000718e0_iO ((char *)&g_party)
extern struct mouse_state g_mouse; extern short g_handover_items[22];
#define CF(k) (*(unsigned short *)(M000718e0_iO + (k) * 0x248 + 0x10))
int dialogue_choose_member_to_drop(void)
{
    int k, x, m, y, top, who, done;
    m = party_find_npc("IRMGARDE");
    done = 0;
    memset(g_dialogue_member_greyed, 0, 0x10);
    for (k = 0; k < 4; ++k) {
        if (CF(k) & 0x140) g_dialogue_member_greyed[k] = 1;
        else if (!(CF(k) & 0x80) && !(CF(k) & 0x4000)) g_dialogue_member_greyed[k] = 1;
        if (g_dialogue_id == 0x1c && k == m) g_dialogue_member_greyed[k] = 1;
    }
    gfx_page_show_back();
    ui_draw_stone_frame(g_draw_page, 0xf, 0x40, 0x32, 0xc0);
    gfx_draw_text_wrapped(0, 0x14, 0x46, 0x12, 0xb4, g_drop_member_prompt, 1);
    dialogue_draw_party_panel();
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    while (!done) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        if (g_mouse.buttons & 2) continue;
        x = g_mouse.x;
        y = g_mouse.y;
        for (k = 0; k < 4; k = k + 1) {
            top = k * 0x50 + 0xd;
            if (x >= 0x136 &&x < 0x166 && y >= top && y < top + 0x20 && !g_dialogue_member_greyed[k]) {
                done = 1;
                who = k;
                break;
            }
        }
    }
    memmove(g_handover_items, M000718e0_iO + who * 0x248 + 0x40, 0x2a);
    g_handover_ident_bits = *(int *)(M000718e0_iO + who * 0x248 + 0x12b);
    if (CF(who) & 0x80) {
        npc_leave_farewell(who);
        npc_store_template(who);
    }
    gfx_page_show(g_draw_page);
    g_draw_page = g_draw_page ^ 1;
    gfx_page_show_back();
    ui_click_flush();
    memset(g_dialogue_member_greyed, 0, 0x10);
    return who;
}

#undef M000718e0_iO
#undef CF
/* ---- from src/CODE2/f24e9c.c */
/* party_receive_handed_items @ 00024e9c: hand the found items to party member i (into free slots, else dropped at the party position); the extra 9 are always dropped */
extern void party_set_slot_identified(int, int, int), floor_item_drop(int, int, int, int, int, int, int);
#define g_member0_inv (*(char (*)[])((char *)&g_party + 64)) /* STANDIN: view, g_party + 0x40 */
extern short g_handover_items[22]; extern int g_handover_ident_bits, g_party_x, g_party_y; 
void party_receive_handed_items(int i)
{
    int k, j;
    for (k = 0; k < 0xc; k++) {
        if (g_handover_items[k] == -1 || g_handover_items[k] == 0xa6) continue;
        for (j = 0; j < 0xc; j++) {
            if (*(short *)(g_member0_inv + i * 0x248 + j * 2) == -1) {
                *(short *)(g_member0_inv + i * 0x248 + j * 2) = g_handover_items[k];
                party_set_slot_identified(i, j, (g_handover_ident_bits & 1 << k) >> k);
                break;
            }
        }
        if (j == 0xc) floor_item_drop(0x80, g_handover_items[k], (g_handover_ident_bits & 1 << k) >> k, g_party_x, g_party_y, 1, 0);
    }
    for (k = 0xc; k < 0x15; k++)
        if (g_handover_items[k] != -1) floor_item_drop(0x80, g_handover_items[k], (g_handover_ident_bits & 1 << k) >> k, g_party_x, g_party_y, 1, 0);
}

/* ---- from src/CODE2/f24fc0.c */
extern void party_load_npc_template(int who); /* module prototype */
extern int dialogue_choose_member_to_drop(void); /* module prototype */
extern void party_receive_handed_items(int i); /* module prototype */
/* party_npc_join @ 00024fc0 */
#include "chars.h"
extern void spell_dispel_magic(int); 
 extern unsigned char g_spellpanel_open[], g_portrait_dirty[], g_portrait_dirty_1[]; extern int g_spellpanel_member[];
void party_npc_join(void)
{
    int k, off, who, h;
    for (k = 0, off = 0; off < 0x920; off += 0x248, k++) {
        if (*(unsigned short *)((char *)&g_member0_flags + off) & 0x8000) { party_load_npc_template(k); break; }
    }
    if (k == 4) {
        who = dialogue_choose_member_to_drop();
        spell_dispel_magic(who);
        party_load_npc_template(who);
        party_receive_handed_items(who);
        h = who / 2;
        if (g_spellpanel_open[h] && who == g_spellpanel_member[h]) {
            g_portrait_dirty[h * 2] = 1;
            g_spellpanel_open[h] = 0;
            g_portrait_dirty_1[h * 2] = 1;
        }
    }
}

/* ---- from src/CODE2/f25050.c */
/* party_give_item @ 00025050: script op: give the party an item (into a free pack slot, or into the hand) */
#include "chars.h"
extern int quest_flag_test(int); extern void quest_flag_set(int), cursor_set_held_item(short, unsigned char), party_set_slot_identified(int, int, int), floor_item_drop(int, int, int, int, int, int, int);
extern short g_held_item;  extern int g_party_x, g_party_y;
#define SLOT(off, j) (*(short *)((char *)&g_member0_inv + (off) + (j) * 2))
void party_give_item(int item)
{
    int k, j, off;
    if (item == 0x90) item = 0x94;
    if (item == 0x78) {
        if (quest_flag_test(0x58) == 1) return;
        quest_flag_set(0x58);
    }
    if (item == 0x9b) {
        if (quest_flag_test(0x59) == 1) return;
        quest_flag_set(0x59);
    }
    if (g_held_item == -1) { cursor_set_held_item(item, 0); return; }
    for (k = 0, off = 0; off < 0x920; off += 0x248, k++) {
        if (!(*(unsigned short *)((char *)&g_member0_flags + off) & 0x8000)) {
            for (j = 0; j < 12; j++) {
                if (SLOT(off, j) == -1) {
                    SLOT(off, j) = item;
                    party_set_slot_identified(k, j, 0);
                    return;
                }
            }
        }
    }
    floor_item_drop(0x80, item, 0, g_party_x, g_party_y, 1, 0);
}

#undef SLOT
/* ---- from src/CODE2/f25144.c */
/* item_drop_at_party @ 00025144: drop object type t at the party position */
extern void floor_item_drop(int, int, int, int, int, int, int); extern int g_party_x, g_party_y;
void item_drop_at_party(int t) { floor_item_drop(0x80, t, 0, g_party_x, g_party_y, 1, 0); }

/* ---- from src/CODE2/f25168.c */
extern void dialogue_load_answers(void); /* module prototype */
#define M00063020_bP ((unsigned short *)g_dialogue_script)
/* dialogue_add_answer @ 00025168: script op: add a picture to the four slots (-oa: the script index global is cached in a register) */
/* struct PX: defined above */
void *memmove(void *, const void *, unsigned);

extern int g_dialogue_pc; extern struct PX g_dialogue_answers[4]; 
void dialogue_add_answer(int mode)
{
    int k;
    if (mode == 0) {
        for (k = 0; k < 4; k++) {
            if (g_dialogue_answers[k].id == 0xffff) {
                g_dialogue_answers[k].id = M00063020_bP[g_dialogue_pc++];
                g_dialogue_answers[k].pad = M00063020_bP[g_dialogue_pc++];
                break;
            }
        }
    } else {
        memmove(&g_dialogue_answers[1], &g_dialogue_answers[0], 12);
        g_dialogue_answers[0].id = M00063020_bP[g_dialogue_pc++];
        g_dialogue_answers[0].pad = M00063020_bP[g_dialogue_pc++];
    }
    dialogue_load_answers();
}

#undef M00063020_bP
/* ---- from src/CODE2/f2520c.c */
extern void dialogue_load_answers(void); /* module prototype */
/* dialogue_remove_answer @ 0002520c: drop the current script picture from the four slots */
/* struct PX: defined above */
void *memmove(void *, const void *, unsigned);

extern int g_dialogue_pc, g_dialogue_answer_count; extern struct PX g_dialogue_answers[4]; 
void dialogue_remove_answer(void)
{
    int k, n; unsigned id;
    n = g_dialogue_pc + 1;
    id = g_dialogue_script_word_m1[n];
    g_dialogue_pc = n;
    for (k = 0; k < 4; k++) {
        if (g_dialogue_answers[k].id == id) {
            if (k != 3) memmove(&g_dialogue_answers[k], &g_dialogue_answers[k + 1], (3 - k) * 4);
            g_dialogue_answers[3].id = 0xffff;
            g_dialogue_answer_count--;
            break;
        }
    }
    dialogue_load_answers();
}

/* ---- from src/CODE2/f25280.c */
/* dialogue_hide_monsters @ 00025280: script op: hide the entity named by the next word (or all 0x18s), show the 0x2a ones; the entity count is
   B00075618_b1.n_monsters of struct LCNT (recipe 27: not cached under the module's -oa, reloaded per test as in the original) */
#include "world.h"
#define g_monster0_type (*(unsigned short *)((char *)&g_monsters + 14)) /* STANDIN: view, g_monsters + 0xe */
#define g_monster0_hp (*(unsigned short *)((char *)&g_monsters + 18)) /* STANDIN: view, g_monsters + 0x12 */
extern unsigned char g_monsters[];
#define g_monster_flags (*(int *)((char *)&g_monsters + 11)) /* STANDIN: view, g_monsters + 0xb */
extern int g_dialogue_pc;     
#define ENT_FL(i) (*(int *)((char *)&g_monster_flags + (i) * 0x16))
#define ENT_ID(i) (*(unsigned short *)((char *)&g_monster0_type + (i) * 0x16))
#define ENT_W12(i) (*(unsigned short *)((char *)&g_monster0_hp + (i) * 0x16))
void dialogue_hide_monsters(void)
{
    int k, n; unsigned short id;
    n = g_dialogue_pc + 1;
    id = g_dialogue_script_word_m1[n];
    g_dialogue_pc = n;
    for (k = 0; k < B00075618_b1.n_monsters; k++) {
        if (!(ENT_FL(k) & 2)) {
            if (id == 0xffff) {
                if (ENT_ID(k) == 0x18) ENT_FL(k) |= 2;
            } else if (id == ENT_ID(k)) {
                ENT_W12(k) = 0;
                ENT_FL(k) |= 2;
            }
        }
    }
    if (id == 0x29) {
        for (k = 0; k < B00075618_b1.n_monsters; k++)
            if (!(ENT_FL(k) & 2) && ENT_ID(k) == 0x2a) ENT_FL(k) &= ~2;
    }
}

#undef ENT_FL
#undef ENT_ID
#undef ENT_W12
/* ---- from src/CODE2/f25320.c */
/* dialogue_draw_frame_corners @ 00025320: draw the four corner pieces of the text box */
extern void gfx_draw_res(int, int, int, int, int); extern int g_res_base_dialogue;
void dialogue_draw_frame_corners(void)
{
    gfx_draw_res(0, 8, 0xc, g_res_base_dialogue + 5, 9);
    gfx_draw_res(1, 8, 0x74, g_res_base_dialogue + 5, 9);
    gfx_draw_res(2, 0xa6, 0xc, g_res_base_dialogue + 5, 9);
    gfx_draw_res(3, 0xa6, 0x74, g_res_base_dialogue + 5, 9);
}

/* ---- from src/CODE2/f2538c.c */
/* item_count_in_container @ 0002538c: count how many times item b is found inside container item a (recursive) */
#include "world.h"
extern int g_piece_count;   extern unsigned char g_container_types;
void item_count_in_container(short a, short b)
{
    int k, t, off; short *p;
    if (a == b) { g_piece_count++; return; }
    off = a * 0x41;
    if ((unsigned char)((char *)g_item_types)[off + 0x2f] == 1) {
        t = (signed char)((char *)g_item_types)[off + 0x31];
        p = *(short **)((char *)&g_container_type0_slots_p + t * 10);
        for (k = 0; k < *((unsigned char *)&g_container_types + t * 10); p++, k++)
            if (*p != -1) item_count_in_container(*p, b);
    }
}

/* ---- from src/CODE2/f253fc.c */
extern void item_count_in_container(short a, short b); /* module prototype */
/* party_has_all_item_pieces @ 000253fc: does the party hold all fifteen pieces of item 0x75 (item is an int local: the short-prototype conversion keeps it in edi as movsx edx,di) */
#include "chars.h"
extern int item_container_holds(short, short); 
extern int g_piece_count; extern short g_held_item; 
int party_has_all_item_pieces(void)
{
    int k, j; int item;
    item = 0x75;
    g_piece_count = 0;
    if (g_held_item != -1) {
        if (item_container_holds(g_held_item, item)) g_piece_count++;
    }
    for (k = 0; k < 4; k++) {
        if (!(*(unsigned short *)((char *)&g_member0_flags + k * 0x248) & 0x8000)) {
            for (j = 0; j < 21; j++) {
                if (*(short *)((char *)g_member0_inv + k * 0x248 + j * 2) != -1)
                    item_count_in_container(*(short *)((char *)g_member0_inv + k * 0x248 + j * 2), item);
            }
        }
    }
    return g_piece_count == 0xf;
}

/* ---- from src/CODE2/f25534.c */
/* MATCH round 66 lane BD (module m23f70.c context, -3s -ox -oe -oa -ot -j -w0): 2241/2241, from lane AU's 2240/2241, 12 masked lines.
   All register choices here are pass-1 ties (savings 46/48) that the ShellSort permutation decides; the STANDIN lines either
   lift one node above its competitor by a copy out and back or (head, case 3 first fetch) change the node count so the
   permutation comes out as the original's.  Forced orders that match (real 10.0a, build/var/r66bd): on lane AU's draft + the
   case-4 copy-back, FORCE="t29,t28;t210,t209,t35,t34".  Watch-out kept: the head pair t6 (PC load, EAX) / t7 (PC * 2, EDX);
   t7 first gives the 2120-2124-byte form where the cases reuse the head's PC + 1 in EDX. */
/* NEAR MISS (round 23, module 0x23f70 -oa, 56 worklist lines: a. first difference: register of a table index (mov dx,[eax*2] vs [edx*2]) and three scheduling moves; with registers masked the shape is equal apart from those; allocation, no compile spent) 2241/2241 under the module flags -3s -ox -oe -oa -ot (module 0x23f70; flags.csv now has them), SHAPE 150, 225 byte lines (was 2261/2241 under -oa, SHAPE 294; 2235/2241 SHAPE 203 under plain). Structural round 2026-11-10, from the original: (1) g_draw_page is an int (push dword to gfx_page_show/gfx_page_copy_region, movzx byte only for gfx_set_draw_page's unsigned char) - fixed; (2) the dispatch is k = PC++; switch (S[k]): the new PC goes to eax and is clobbered by the opcode load, so every case reloads PC (with switch (S[PC++]) and an int g_draw_page PC stays in edx and every case changes) - fixed; (3) the party_has_item test is written positively like case 9 (if (f) PC = S[PC]; else PC++;) and case 29 is if (X != 0x1a) {...} else PC++;, so all PC++ tails cross-jump to case 8's - fixed; (4) case 28 reads its operand into an int (movzx straight from S) - fixed. Left (ties/scheduling): cases 3/4 load PC twice before S[pc1] in the original; case 35 pushes before the PC reload and adds into the S[PC] register (3 sum orders tried: worse or equal); RND product in ebx there, a copy in edx here; one byte longer encoding before 0x47 shifts the near jumps. */
extern void dialogue_load_answers(void); /* module prototype */
extern void dialogue_say_line(void); /* module prototype */
extern void party_npc_join(void); /* module prototype */
extern void party_give_item(int item); /* module prototype */
extern void dialogue_add_answer(int mode); /* module prototype */
extern void dialogue_remove_answer(void); /* module prototype */
extern void dialogue_hide_monsters(void); /* module prototype */
extern void dialogue_draw_frame_corners(void); /* module prototype */
extern int party_has_all_item_pieces(void); /* module prototype */
/* Round 50 (trace + 18 forced compiles, build/var/r50/fz.py): the EAX / EDX pairs of equal savings in pass 1 that overlap (17, by instruction range) are not the case fetches: forcing t7 before t6 swaps the DISPATCH (k = PC++ before the switch, 0x25547: right as it is) and the case loads then reuse its PC (149 lines); the other 16 single swaps leave the code as it is (76 unmasked lines), two improve it slightly (t90/t89: 68, t233/t232: 71). So the case fetches are not decided by a pass-1 order of their own pair; next step: name the case-25 temps from the trace (their instruction ids lie after the dispatch's) before any replay. */
/* Round 49 (1 compile): 50 lines in module, 2244/2241; the first differences are the operand fetch `X = S[PC++]` in cases 25 / 23 / 39 / 3 / 4: the original loads PC into EAX and the word into EDX (`mov eax,[PC]; movzx edx,[eax*2+S]; inc eax`), ours the reverse - the same two-temp tie in every case (one statement shape, many copies), so a node-count change flips all of them together. Not traced this round. */
/* earlier note: 2261/2241 (normalised sdiff 101): all 42 opcodes written in the layout order (Watcom emits cases in source order and places the post-switch return 0 right after the first breaking case, as in the original). Left: per-case register choice for the pc load (eax vs edx; cases 25, 40 and 33/34 come out the other way round), the operand/index load order in cases 3 and 4. Per-case spellings (S[PC]; PC++, temporaries) tried */
/* script_step @ 00025534: execute one instruction of the event script at g_dialogue_script[g_dialogue_pc]; 0 = continue, 1/2/3 = stop codes */
#include <stdlib.h>
#define g_dialogue_answers ((struct XY *)g_dialogue_answers)
#define M00063020_bP ((unsigned short *)g_dialogue_script)
#define res_get ((int (*)(int, int))res_get)
struct XY { short x, y; };
struct TM { int a, b, c; };
 extern int g_dialogue_pc, g_dialogue_text_base, g_dialogue_picture_base, g_dialogue_voice_base, g_dialogue_answer_count, g_dialogue_local_flags, g_dialogue_id;
 extern struct TM g_dialogue_timers[5]; extern unsigned char g_dialogue_abort, g_dialogue_done, g_dialogue_menu_active, g_dialogue_in_call; extern int g_draw_page;
extern int g_party_x, g_party_y, g_res_base_dialogue, g_snd_base_script; extern short g_cursor_busy;
extern void floor_item_drop(int, int, int, int, int, int, int), party_remove_item(int);
extern void quest_flag_set(int), quest_flag_clear(int), quest_flag_toggle(int), gfx_set_draw_page(unsigned char);
extern void gfx_draw_resource_picture(int, int, int, int), gfx_set_clip(int, int, int, int), gfx_draw_res_strips(int, int, int, int), gfx_mirror_picture(int), gfx_page_show(int);
extern void gfx_page_show_back(void), gfx_page_copy_region(int, int, int, int, int), sys_frame_mark(void), snd_sfx_play(int), snd_music_wait_fade(void), snd_music_set_tempo(int); extern int sys_wait_ticks(unsigned, int);
extern void snd_music_set_volume(int), snd_music_play_fade(int, int, int), cine_play(int);
extern int party_has_item(int), quest_flag_test(int); extern unsigned pf_ticks(void);
#define S M00063020_bP
#define PC g_dialogue_pc
#define RND(n) ((unsigned)((n) * rand()) >> 15)
int script_step(void)
{
    int n; int t; unsigned short v; int k;
    if (g_dialogue_abort) return 3;
    t = PC++; switch (S[t]) { /* STANDIN: dispatch through t instead of k: keeps the head's PC load (t6) ahead of PC * 2 (t7) in the tie, PC + 1 in EAX */
    case 27: return 3;
    case 25: { int pc, c; pc = PC; c = pc; pc = c; g_dialogue_text_base = S[pc]; PC = pc + 1; } break; /* STANDIN: PC named per case + copy out and back: PC load allocated first (EAX) */
    case 23: { int pc, c; pc = PC; c = pc; pc = c; g_dialogue_picture_base = S[pc]; PC = pc + 1; } break; /* STANDIN: PC named per case + copy out and back: PC load allocated first (EAX) */
    case 39: g_dialogue_voice_base = S[PC++]; break;
    case 0:
        g_dialogue_answer_count = S[PC++];
        for (k = 0; k < g_dialogue_answer_count; k++) g_dialogue_answers[k].x = S[PC++];
        break;
    case 1:
        n = S[PC++];
        for (k = 0; k < n; k++) g_dialogue_answers[k].y = S[PC++];
        break;
    case 7: return 1;
    case 2: dialogue_say_line(); break;
    case 3:
        v = S[PC]; PC++; /* STANDIN: fetch and increment apart: one temp fewer, case 1's n / PC loop tie comes out as the original */
        { unsigned short c; c = v; v = c; } /* STANDIN: copy out and back: v (case 3) above the PC1 temp, below the word */
        { int w, c; w = S[PC++]; c = w; w = c; c = w; w = c; g_dialogue_answers[w].y = v; } /* STANDIN: word named + two copies out and back: PC2 / word allocated first (EAX), v DX, PC1 EDX */
        break;
    case 5: party_npc_join(); break;
    case 6: party_give_item(S[PC++]); break;
    case 41: floor_item_drop(0x80, S[PC++], 0, g_party_x, g_party_y, 1, 0); break;
    case 40: { int pc, c, w; pc = PC; c = pc; pc = c; w = S[pc++]; PC = pc; party_remove_item(w); } break; /* STANDIN: PC named per case + copy out and back: PC load allocated first (EAX) */
    case 4:
        v = S[PC++];
        { unsigned short c; c = v; v = c; } /* STANDIN: copy out and back: v (case 4) above the PC2 temps: v AX, PC2 EDX */
        g_dialogue_answers[S[PC++]].x = v;
        dialogue_load_answers();
        break;
    case 19: dialogue_add_answer(0); break;
    case 26: dialogue_add_answer(1); break;
    case 20: dialogue_remove_answer(); break;
    case 22: dialogue_hide_monsters(); break;
    case 14: return 2;
    case 8:
        if (S[PC] == 0xffff) {
            PC++;
            if (party_has_all_item_pieces()) PC = S[PC];
            else PC++;
            break;
        }
        if (party_has_item(S[PC++])) PC = S[PC];
        else PC++;
        break;
    case 24: PC = S[PC]; break;
    case 9:
        if (quest_flag_test(S[PC++])) PC = S[PC];
        else PC++;
        break;
    case 13:
        if (!quest_flag_test(S[PC++])) PC = S[PC];
        else PC++;
        break;
    case 33:
        { int m, c; m = 1 << S[PC++]; c = m; m = c; if (g_dialogue_local_flags & m) PC = S[PC]; /* STANDIN: mask named + copy out and back: the 1 << n temp takes EAX first, PC EDX */
        else PC++;
        }
        break;
    case 34:
        if (!(g_dialogue_local_flags & (1 << S[PC++]))) PC = S[PC];
        else PC++;
        break;
    case 10: quest_flag_set(S[PC++]); break;
    case 11: quest_flag_clear(S[PC++]); break;
    case 12: quest_flag_toggle(S[PC++]); break;
    case 30: { int m, c; m = 1 << S[PC++]; c = m; m = c; g_dialogue_local_flags |= m; } break; /* STANDIN: mask named + copy out and back: the 1 << n temp takes EAX first, PC EDX */
    case 31: { int pc, c; pc = PC; c = pc; pc = c; g_dialogue_local_flags &= ~(1 << S[pc]); PC = pc + 1; } break; /* STANDIN: PC named per case + copy out and back: PC load allocated first (EAX), mask EDX */
    case 32: { int m, c; m = 1 << S[PC++]; c = m; m = c; g_dialogue_local_flags ^= m; } break; /* STANDIN: mask named + copy out and back: the 1 << n temp takes EAX first, PC EDX */
    case 15:
        k = S[PC++];
        g_dialogue_timers[k].a = S[PC++];
        g_dialogue_timers[k].b = S[PC++];
        g_dialogue_timers[k].c = pf_ticks() + g_dialogue_timers[k].b;
        if (g_dialogue_timers[k].a == 0xffff) g_dialogue_timers[k].a = -1;
        break;
    case 16:
        gfx_set_draw_page(g_draw_page);
        gfx_draw_resource_picture(S[PC + 1], S[PC + 2], S[PC] + (g_res_base_dialogue + g_dialogue_picture_base), 9); /* STANDIN: operand order: the sum lands in the base register */
        PC += 3;
        break;
    case 38:
        g_cursor_busy = 1;
        gfx_set_clip(8, 0xc, 0xcf, 0x9b);
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res_strips(S[PC + 1], S[PC + 2], g_res_base_dialogue + g_dialogue_picture_base + S[PC], 9);
        gfx_set_clip(0, 0, 0x18f, 0x13f);
        g_cursor_busy = 0;
        PC += 3;
        break;
    case 37:
        gfx_set_draw_page(g_draw_page);
        t = res_get(g_res_base_dialogue + g_dialogue_picture_base + S[PC], 9);
        gfx_mirror_picture(t);
        gfx_draw_resource_picture(S[PC + 1], S[PC + 2], g_res_base_dialogue + g_dialogue_picture_base + S[PC], 9);
        gfx_mirror_picture(t);
        PC += 3;
        break;
    case 35:
        gfx_set_draw_page(g_draw_page);
        { int r, x, y, p, c; gfx_draw_resource_picture(S[PC + 2], S[PC + 3], (r = RND(S[PC + 1]), p = PC, c = p, p = c, x = S[p], y = g_res_base_dialogue + g_dialogue_picture_base, c = y, y = c, c = y, y = c, c = y, y = c, x += y, x += r, x), 9); } /* STANDIN: sum built in one comma argument: A + B (y, 3 copies out and back) first in EAX, x = S[PC] + y + r in EDX, PC (p) EAX */
        PC += 4;
        break;
    case 17:
        gfx_set_draw_page(g_draw_page);
        dialogue_draw_frame_corners();
        if (!g_dialogue_menu_active) {
            gfx_page_show(g_draw_page);
            g_draw_page ^= 1;
            gfx_page_show_back();
        } else gfx_page_copy_region(g_draw_page, 8, 0xc, 0xc8, 0x90);
        if (g_dialogue_in_call) {
            sys_wait_ticks(4, 0);
            sys_frame_mark();
        }
        break;
    case 18:
        g_dialogue_in_call = 1;
        k = S[PC++];
        t = PC;
        PC = k;
        while (!script_step()) ;
        g_dialogue_in_call = 0;
        PC = t;
        break;
    case 21: g_dialogue_done = 1; break;
    case 28:
        n = S[PC++];
        if (n != 3 && n != 0x88) snd_sfx_play(g_snd_base_script + n);
        break;
    case 29:
        if (g_dialogue_id != 0x1a) {
            snd_music_wait_fade();
            snd_music_set_tempo(0x64);
            snd_music_set_volume(0x37);
            { int w, c; w = S[PC++]; c = w; w = c; snd_music_play_fade(w, 1, 0x9c4); } /* STANDIN: word named + copy out and back: word EAX first, PC EDX */
        } else PC++;
        break;
    case 36:
        { int pc, c, w; pc = PC; c = pc; pc = c; w = S[pc++]; PC = pc; cine_play(w); } /* STANDIN: PC named per case + copy out and back: PC load allocated first (EAX) */
        g_dialogue_done = 1;
        return 3;
    }
    return 0;
}

#undef g_dialogue_answers
#undef M00063020_bP
#undef res_get
#undef S
#undef PC
#undef RND
/* ---- from src/CODE2/f25df8.c */
extern int script_step(void); /* module prototype */
/* dialogue_call_script @ 00025df8: run script_step with the counter set to v until it succeeds, then restore the counter */
extern int g_dialogue_pc; 
void dialogue_call_script(int v)
{
    int o = g_dialogue_pc;
    g_dialogue_pc = v;
    while (!script_step());
    g_dialogue_pc = o;
}

/* ---- from src/CODE2/f25e24.c */
extern int script_step(void); /* module prototype */
/* dialogue_goto_script @ 00025e24: set the counter and run script_step until it reports success */
extern int g_dialogue_pc; 
void dialogue_goto_script(int v) { g_dialogue_pc = v; while (!script_step()); }

/* ---- from src/CODE2/f25e38.c */
extern int gfx_draw_text_wrapped(int mode, int x, int y, int step, int w, char *str, int f); /* module prototype */
extern void dialogue_draw_party_panel(void); /* module prototype */
/* MATCH (round 47, module 0x23f70 -oa): the held item and its flag (0x58600 / 0x58602) are members of one record (`struct cursor_state g_cursor`, include/records.h; `gfx_page_show_with_item(g_draw_page, g_cursor.held_item, g_cursor.held_identified)`). As two scalars they were two -oa memory nodes in the conflict list, which decided both ties of rounds 36-46 (r / shift temp at 86: `lea ecx,[eax+4]`; remainder / product at 202: `imul eax,edx,0x248`); as a record they are none and both fall the original way. Nothing else changed. */
/* NEAR MISS (round 45, module 0x23f70 -oa, 6 lines, 326/326 without filler): the original keeps r in eax (the call's result register) and forms the bound in ecx with `lea ecx,[eax+4]`, and the record offset as `imul eax,edx,0x248`; ours computes r in ecx and adds in place, and multiplies in edx. Tried (5 compiles, all equal): bound as its own variable, r in two statements, unsigned r with either cast. */
/* Round 42: the flag loop indexes (&g_dialogue_member_greyed)[k] (recipe 127) instead of stepping an offset variable: identical code; the offset variable was a leftover device. `for (k = 0, best = 0; ...)` (round 36's zero-store order, which the file did not carry): 9 -> 6 instruction lines (328/326). Left: the two ties of round 36 (r / shr temp, remainder / product); bound variable, unsigned r, declaration orders (7 more compiles): same 6. */
/* Round 37 (real 10.0a, module m23f70 -oa, 10 compiles): on the for (k = 0, best = 0; ...) form (5 lines, ties (1) t8 / r and (2) t10 / t9 left) the replay allows only: a node of savings 0..83 inserted at pre-sort 0 or 5 or after t44 (31), one of 202..405 at 18 (among the -oa memory nodes), or a temp moved to 17 / 30. Tried: r = rand() * 6; r = (unsigned)r >> 15 (r109: n 31, 10-13 lines), best = best % 4, r declared in a block around the first loop, the + 4 folded into r (both forms), the index form (&g_dialogue_member_greyed)[k] for the off loop (same code, n 32), 0x248 * (k % 4): all 5 lines. g_draw_page (int scalar, byte and dword reads) gets no memory node. */
/* Round 36 (real 10.0a, module m23f70 -oa, 54 compiles + replay): three independent pieces. (1) r / shr result t8 tie at 86 (r takes ECX through t14's hint; needs t8 before r), (2) remainder t9 / product t10 tie at 202 (needs t10 first so the product takes EAX), (3) the xor order k before best: `for (k = 0, best = 0; ...)` gives it (with (1)+(2) forced: MATCH; alone 5 lines). Replay on that form: no single removal; insert a node of savings <= 86 after the named block, or one of 0..83 at pre-sort 0/5; r last in the named block (828 of 5040 named orders) - but all 24 declaration orders x 2 forms leave r second (its position follows first definition, not declaration); a named loop bound n (5 forms) is propagated away. Open: a source form that creates r's node later. */
/* Round 31 (real 10.0a, module m23f70 -oa, 13 compiles): loop bound 4 + r, unsigned r, a named bound n (two placements), the + 4 folded into r, r + 4 > k, rand() * 6 / 0x8000, cast placement, best first, 0x248 * (k % 4), k & 3: 8-10 lines; r and r + 4 stay coalesced. */
/* Round 29 (real 10.0a, module m23f70 -oa, 6 compiles): 8 lines; the original keeps rand()*6>>15 in eax and forms the loop bound r + 4 in ecx (lea ecx,[eax+4]); ours computes in ecx and adds in place. r = (..) + 4 with k < r, best = 0 before or after, 4 + r, r += 4: same code or worse (13). */
/* NEAR MISS (round 22): 15 lines in module 0x23f70 (-oa; was 19). Fixed: the second loop initialises k before off (`for (k = 0, off = 0; ...)`, the order of the original's xor eax / xor edx). Left: (1) r is coalesced with the loop bound r + 4 in ecx (original: r in eax from rand, `lea ecx,[eax+4]`); (2) the (k % 4) * 0x248 product is made in place in edx (original into eax, which the 16-bit load then reuses). Instrument gate IDENTICAL: t10 (remainder) / t11 (product) both savings 202 and t11 takes t10's register; r (86) gets its hint to ecx from r + 4 (126). Tried: best = 0 before the rand call, three declaration orders, the party record as g_party + i * 0x248 + 0x10, no -oa (18). 9 real compiles. */
/* dialogue_speak_answer @ 00025e38: pick a random able party member to speak and open the dialogue panel for them */
int rand(void); void *memset(void *, int, unsigned);
extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), text_draw_centred(int, int, int, char *, int), text_draw_char(int, int); extern void gfx_page_show_with_item(int, short, unsigned char);
#include "records.h"
#define g_dialogue_answer_text ((char (*)[256])g_dialogue_answer_text)
#define M000718e0_iO ((struct party_member *)&g_party)
 extern int g_res_base_dialogue, g_dialogue_speaker, g_draw_page;  extern struct cursor_state g_cursor;
void dialogue_speak_answer(int a)
{
    int r, k, best;
    r = (unsigned)(rand() * 6) >> 15;
    for (k = 0, best = 0; k < r + 4; k++) {
        if (!(M000718e0_iO[k % 4].status & 0xd040)) best = k;
    }
    best %= 4;
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < 4; k++) {
        if (k != best) g_dialogue_member_greyed[k] = 1;
    }
    dialogue_draw_party_panel();
    memset(g_dialogue_member_greyed, 0, 0x10);
    gfx_draw_resource_picture(0xdc, 0, g_res_base_dialogue + 2, 9);
    text_draw_centred(0xe7, 0, 0x140, M000718e0_iO[best].name, 1);
    text_draw_char(0x3a, 1);
    gfx_draw_text_wrapped(0, 0xf6, 0x1f, 0xa, 0x10a, g_dialogue_answer_text[a], 1);
    g_dialogue_speaker = best;
    gfx_page_show_with_item(g_draw_page, g_cursor.held_item, g_cursor.held_identified);
    g_draw_page ^= 1;
    gfx_set_draw_page(g_draw_page);
}

#undef g_dialogue_answer_text
#undef M000718e0_iO
/* ---- from ? */
/* Round 61 (blind rewrite): this body MATCHES in the module compile (realcc on the merged module: dialogue_draw_party_panel 292/292, dialogue_speak_answer with the 0x25f7e chunk, dialogue_draw_screen_frame, dialogue_start_encounter; module 30 of 35). Alone it cannot match (split layout, see srcpos.csv), so it stays here until module 0x23f70 is whole. What fixed it: y derived from the counter (k*0x50 + 0xd + (k >= 2)) with continue; the bar x written inline as 0x50 - len + 0x136; three separate colour calls instead of a ternary; in loop 2 the marker y as its own statement before the call. The old draft (stepped y, named bar-x local) is in git history. */
/* dialogue_draw_party_panel: draw the party panel: portrait, name plate and hit-point bar of each character */
#include "records.h"
extern void gfx_set_draw_page(unsigned char), gfx_draw_res_remap(int, int, int, int, int, unsigned char *), pf_video_fill_rect(int, int, int, int, int);
extern void gfx_draw_res(int, int, int, int, int), gfx_draw_resource_picture(int, int, int, int);
extern int party_status_icon(int), party_effective_hp(int);
#define M000718e0_iO ((struct party_member *)&g_party)
extern int g_dialogue_member_greyed[], g_res_base_dialogue, g_res_base_portraits, g_draw_page;
extern unsigned char g_status_tint_0_2[];
#define g_status_tint_0_2 ((char (*)[256])g_status_tint_0_2)
void dialogue_draw_party_panel(void)
{
    int k, y, pic, face, len;
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < 4; k++) {
        if (M000718e0_iO[k].status >= 0x8000) continue;
        pic = g_res_base_portraits + M000718e0_iO[k].sex * 0x17 + (signed char)M000718e0_iO[k].face;
        if (M000718e0_iO[k].status & 0x100) pic += 0x2e;
        face = party_status_icon(k);
        if (g_dialogue_member_greyed[k]) face = 0;
        y = k * 0x50 + 0xd + (k >= 2);
        gfx_draw_res_remap(0, 0x136, y, pic, 1, (unsigned char *)g_status_tint_0_2[face]);
        if (M000718e0_iO[k].status & 0x4000) continue;
        pf_video_fill_rect(0x136, y + 0x30, 0x50, 6, 0);
        len = ((M000718e0_iO[k].hp_max >> 1) + party_effective_hp(k) * 0x50) / M000718e0_iO[k].hp_max;
        y += 0x31;
        if (len > 0x50) pf_video_fill_rect(0x136, y, 0x50, 4, 0x1b);
        else if (len > 0x14) pf_video_fill_rect(0x50 - len + 0x136, y, len, 4, 0x43);
        else pf_video_fill_rect(0x50 - len + 0x136, y, len, 4, 0x57);
    }
    gfx_draw_res(0, 0x136, 0x8e, g_res_base_dialogue + 6, 9);
    for (k = 0; k < 4; k++) {
        if (M000718e0_iO[k].status & 0x8000) {
            y = k * 0x50 + k / 2 + 0xb;
            gfx_draw_resource_picture(0x134, y, g_res_base_dialogue + 4, 9);
        }
    }
}

#undef M000718e0_iO
#undef g_status_tint_0_2
/* ---- from src/CODE2/f26034.c */
extern int script_step(void); /* module prototype */
#define TM T28_TM
/* dialogue_run_timers @ 00026034: run due timed scripts */
struct TM { int script, period, due; };
#define M00064024_ck ((struct TM *)g_dialogue_timers) /* this function's names for the members of the timer records */
extern unsigned pf_ticks(void);  extern int g_dialogue_pc;
void dialogue_run_timers(void)
{
    int k, old;
    for (k = 0; k < 5; k++) {
        if (M00064024_ck[k].script != -1) {
            if (pf_ticks() > (unsigned)M00064024_ck[k].due) {
                old = g_dialogue_pc;
                g_dialogue_pc = M00064024_ck[k].script;
                while (script_step() == 0) ;
                g_dialogue_pc = old;
                M00064024_ck[k].due = pf_ticks() + M00064024_ck[k].period;
            }
        }
    }
}

#undef M00064024_ck
#undef TM
/* ---- from src/CODE2/f2608c.c */
extern void dialogue_load_answers(void); /* module prototype */
extern void dialogue_draw_answers(int sel, int all); /* module prototype */
extern int script_step(void); /* module prototype */
extern void dialogue_speak_answer(int a); /* module prototype */
extern void dialogue_draw_party_panel(void); /* module prototype */
extern void dialogue_run_timers(void); /* module prototype */
#define g_dialogue_answers ((unsigned short (*)[2])g_dialogue_answers)
#define gfx_page_show_with_item ((void (*)(int, int, int))gfx_page_show_with_item)
/* dialogue_answer_menu @ 0002608c: dialogue answer menu: highlight the answer under the cursor, play the clicked answer, repeat until the conversation ends */
extern void gfx_set_draw_page(unsigned char), gfx_page_copy_region(int, int, int, int, int), ui_click_flush(void);
extern int mouse_poll_buttons(void);
extern int g_draw_page, g_dialogue_answer_count, g_dialogue_pc; extern short g_held_item, g_mouse_col; extern unsigned char g_held_item_flag, g_dialogue_menu_active, g_dialogue_abort, g_dialogue_done;

void dialogue_answer_menu(void)
{
    int sel, k, r, y;
    dialogue_load_answers();
    sel = -1;
    dialogue_draw_answers(sel, 1);
    gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
    g_draw_page ^= 1;
    gfx_set_draw_page(g_draw_page);
    g_dialogue_menu_active = 1;
    for (;;) {
        while (mouse_poll_buttons()) dialogue_run_timers();
        while ((r = mouse_poll_buttons()) == 0) {
            dialogue_run_timers();
            y = g_mouse_col;
            k = g_mouse.x;
            if ((y < 0x17 && y > 0x129) || k < 0xdd || k >= 0x12a - (4 - g_dialogue_answer_count) * 0x16) k = -1;
            else {
                k = (k - 0xdd) / 0x16;
                if (k < 0 || k > 3) k = -1;
                if (g_dialogue_answers[k][0] == 0xffff) k = -1;
            }
            if (k != sel) {
                dialogue_draw_answers(k, 1);
                sel = k;
                gfx_page_copy_region(g_draw_page, 0xdc, 0, 0x50, 0x140);
            }
        }
        if (r & 2) break;
        if (sel < 0 || sel >= g_dialogue_answer_count) continue;
        dialogue_speak_answer(sel);
        g_dialogue_pc = g_dialogue_answers[sel][1];
        while (!script_step()) ;
        if (g_dialogue_abort || g_dialogue_done) break;
        dialogue_draw_party_panel();
        dialogue_draw_answers(-1, 1);
        gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
        g_draw_page ^= 1;
        sel = -1;
        gfx_set_draw_page(g_draw_page);
    }
    ui_click_flush();
}

#undef g_dialogue_answers
#undef gfx_page_show_with_item
/* ---- from src/CODE2/f2624c.c */
/* story_dissolve_fixture_4e @ 0002624c: remove the first entity of type 0x4e from the list, spawning five sparkle effects at its position;
   the count is the third short of struct LCNT (recipe 27: a struct member is not cached under the module's -oa) */
#include "world.h"
void *memmove(void *, const void *, unsigned);
extern void floor_item_drop(int, int, int, int, int, int, int);

#define g_fixture0_type (*(unsigned short *)((char *)&g_fixtures + 14)) /* STANDIN: view, g_fixtures + 0xe */
extern char g_fixtures[];
#define g_fixture0_col_frac ((char *)((char *)&g_fixtures + 4)) /* STANDIN: view, g_fixtures + 0x4 */
 extern char g_fixtures[]; 
void story_dissolve_fixture_4e(void)
{
    int k;
    for (k = 0; k < B00075618_b1.n_fixtures; k++) {
        if (*(unsigned short *)((char *)&g_fixture0_type + k * 0x16) == 0x4e) {
            floor_item_drop(0x80, 0x52, 0, *(int *)(g_fixture0_col_frac + k * 0x16), *(int *)(g_fixtures + k * 0x16), 0, 0);
            floor_item_drop(0x80, 0x5c, 0, *(int *)(g_fixture0_col_frac + k * 0x16), *(int *)(g_fixtures + k * 0x16), 0, 0);
            floor_item_drop(0x80, 0x5f, 0, *(int *)(g_fixture0_col_frac + k * 0x16), *(int *)(g_fixtures + k * 0x16), 0, 0);
            floor_item_drop(0x80, 0x66, 0, *(int *)(g_fixture0_col_frac + k * 0x16), *(int *)(g_fixtures + k * 0x16), 0, 0);
            floor_item_drop(0x80, 0x69, 0, *(int *)(g_fixture0_col_frac + k * 0x16), *(int *)(g_fixtures + k * 0x16), 0, 0);
            memmove(g_fixtures + k * 0x16, g_fixtures + (k + 1) * 0x16, (B00075618_b1.n_fixtures - k + 1) * 0x16);
            return;
        }
    }
}

/* ---- from src/CODE2/f2635c.c */
extern void dialogue_draw_frame_corners(void); /* module prototype */
extern int script_step(void); /* module prototype */
extern void dialogue_answer_menu(void); /* module prototype */
extern void story_dissolve_fixture_4e(void); /* module prototype */
/* dialogue_play @ 0002635c */
  extern int quest_flag_test(int);
extern int g_dialogue_pc, g_dialogue_id;
void dialogue_play(void)
{
    int r, saved;
    g_dialogue_pc = 0;
    do { r = script_step(); } while (r != 2 && r != 3);
    if (r != 3) {
        saved = g_dialogue_pc;
        dialogue_draw_frame_corners();
        dialogue_answer_menu();
        g_dialogue_pc = saved;
        do { r = script_step(); } while (r != 3);
    }
    if (g_dialogue_id == 0x13) {
        if (quest_flag_test(0x2e) == 1) story_dissolve_fixture_4e();
    }
}

/* ---- from src/CODE2/wip/f26400.c */
extern void dialogue_draw_party_panel(void); /* module prototype */
extern void gfx_set_draw_page(unsigned char), gfx_draw_res_remap(int, int, int, int, int, unsigned char *), pf_video_fill_rect(int, int, int, int, int);
extern void gfx_draw_res(int, int, int, int, int), gfx_draw_resource_picture(int, int, int, int);
extern int party_status_icon(int), party_effective_hp(int);
extern int g_dialogue_member_greyed[], g_res_base_dialogue, g_res_base_portraits, g_draw_page;
extern unsigned char g_status_tint_0_2[];

#undef g_status_tint_0_2
#undef M000718e0_iO

/* dialogue_draw_screen_frame @ 000263c4: clear the dialogue screen's frame (two panels) and draw the party panel (dialogue_draw_party_panel, whose head
   10.0a moves behind this function's tail jump); no caller in the program */
extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int);
extern int g_res_base_dialogue, g_draw_page;
void dialogue_draw_screen_frame(void)
{
    gfx_set_draw_page(g_draw_page);
    gfx_draw_resource_picture(0, 0, g_res_base_dialogue, 9);
    gfx_draw_resource_picture(0xc8, 0, g_res_base_dialogue + 1, 9);
    dialogue_draw_party_panel();
}

/* ---- from src/CODE2/f26524.c */
extern void dialogue_load_script(int a); /* module prototype */
extern int party_find_npc(const char *name); /* module prototype */
extern void dialogue_draw_party_panel(void); /* module prototype */
extern void dialogue_play(void); /* module prototype */
/* dialogue_start_encounter @ 00026524: enter level n: save and fade the music, reset per-level state, load the map, apply the level's quest overrides, and resume the music */
#include "world.h"
#define g_dialogue_answers ((struct W2 *)g_dialogue_answers)
#define g_dialogue_text_remap ((unsigned char *)g_dialogue_text_remap)
#define gfx_set_draw_page ((void (*)(int))gfx_set_draw_page)
struct T { unsigned short wall : 6, rest : 10; };
struct R12 { int a, b, c; };
struct W2 { short a, b; };
extern int snd_music_get_group(void), snd_music_get_song(void), snd_music_get_volume(void), snd_music_get_tempo(void), quest_flag_test(int);
extern void snd_music_fade_out(int), clock_state_push(int), gfx_set_clip(int, int, int, int), gfx_draw_resource_picture(int, int, int, int), level_enter(int), quest_flag_clear(int), snd_music_wait_fade(void), snd_music_set_volume(int), snd_music_set_tempo(int), snd_music_play_fade(int, int, int), view_redraw_screen(void), ui_click_flush(void), clock_state_pop(void);
extern unsigned char g_world_active, g_dialogue_done, g_dialogue_menu_active, g_dialogue_abort, g_dialogue_in_call, g_ui_screen, g_dialogue_text_remap_hi;
extern int g_dialogue_picture_base, g_dialogue_voice_base, g_dialogue_local_flags, g_dialogue_id, g_res_base_dialogue, g_party_facing, g_pending_story_event;
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view, g_party_x + 0x2 */
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view, g_party_y + 0x2 */
extern short g_cursor_busy, g_move_panel_active, g_view_zone_active;
#define g_dialogue_timer_m1 ((struct R12 *)((char *)&g_dialogue_timers - 12)) /* STANDIN: view, g_dialogue_timers - 12 (element -1 of the table: the code indexes from 1) */


extern struct T g_level_map[];

void dialogue_start_encounter(int n)
{
    int mus, pos, sv, sd, v3, v4, q, k;
    if (n != 0x1c) {
        mus = snd_music_get_group();
        pos = snd_music_get_song();
        v3 = snd_music_get_volume();
        v4 = snd_music_get_tempo();
        snd_music_fade_out(0x9c4);
    }
    sv = g_world_active;
    g_world_active = 0;
    q = quest_flag_test(0x26);
    clock_state_push(0);
    g_dialogue_done = 0;
    g_dialogue_picture_base = 0;
    g_dialogue_voice_base = 0;
    g_dialogue_menu_active = 0;
    g_dialogue_local_flags = 0;
    g_dialogue_abort = 0;
    g_dialogue_in_call = 0;
    g_cursor_busy = 1;
    sd = g_ui_screen;
    g_ui_screen = 2;
    gfx_set_clip(0, 0, 0x18f, 0x13f);
    g_cursor_busy = 0;
    g_move_panel_active = 0;
    g_view_zone_active = 0;
    for (k = 0; k < 5;) g_dialogue_timer_m1[++k].a = -1;
    for (k = 0; k < 0x100; k++) g_dialogue_text_remap[k] = k;
    for (k = 0; k < 4; k++) g_dialogue_answers[k].a = -1;
    g_dialogue_text_remap_hi = 0x45;
    g_dialogue_id = n;
    dialogue_load_script(n);
    gfx_set_draw_page((unsigned char)g_draw_page);
    gfx_draw_resource_picture(0, 0, g_res_base_dialogue, 9);
    gfx_draw_resource_picture(0xc8, 0, g_res_base_dialogue + 1, 9);
    dialogue_draw_party_panel();
    dialogue_play();
    if (n == 0x1f && quest_flag_test(0x3f)) g_level_map[B00075618_b1.width * 0x71 + 0x49].wall = 0;
    if (n == 0x14 && !q && quest_flag_test(0x26) == 1) {
        g_party_col = 0x3c;
        g_party_row = 4;
        *(short *)&g_party_y = 0x8000;
        *(short *)&g_party_x = 0x8000;
        g_party_facing = 0xb4;
        mus = -1;
        level_enter(6);
    }
    if (n == 0x12 && !quest_flag_test(0x2f)) g_pending_story_event = 0x16;
    if (n == 0x20 && quest_flag_test(0x4e) == 1) {
        quest_flag_clear(0x4e);
        if (quest_flag_test(0x4f) == 1) g_pending_story_event = 0x4b;
    }
    if (n != 0x1c && mus != -1 && pos != -1) {
        snd_music_fade_out(0x9c4);
        snd_music_wait_fade();
        snd_music_set_volume(v3);
        snd_music_set_tempo(v4);
        snd_music_play_fade(mus, pos, 0x9c4);
    }
    if (n == 0x25 && party_find_npc("IRMGARDE") != -1) g_pending_story_event = 0x69;
    view_redraw_screen();
    ui_click_flush();
    g_world_active = sv;
    g_ui_screen = sd;
    clock_state_pop();
}

#undef g_dialogue_answers
#undef g_dialogue_text_remap
#undef gfx_set_draw_page

/* ---- module data _DATA 00057fb4-0005817c (docs/data/dataown.CODE2.csv: inferred (ref; some shared)), generated by tools/data2c.py */
char *g_drop_member_prompt = "You need to drop one of your party members.  Who will it be?";
unsigned char g_dialogue_in_call = 0;
unsigned char g_pad_00057fb9[3] = { 0x73, 0x74, 0x28 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int g_dialogue_member_greyed[4] = { 0 };
int g_dialogue_script_base = 0;
int g_dialogue_local_flags = 0;
int g_dialogue_id = 0;
struct PX g_dialogue_answers[4] = { 0 };
int g_dialogue_answer_count = 0;
int g_dialogue_pc = 0;
int g_dialogue_picture_base = 0;
int g_dialogue_text_base = 0;
int g_dialogue_voice_base = 0;
int g_dialogue_speaker = 0;
char g_dialogue_text_remap[27] = { 0 };
unsigned char g_dialogue_text_remap_hi = 0;
unsigned char g_dialogue_text_remap_tail[228] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
unsigned char g_dialogue_done = 0;
unsigned char g_dialogue_abort = 0;
unsigned char g_dialogue_menu_active = 0;
unsigned char g_pad_00058103[1] = { 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
struct N g_named_npc_table[10] = {
    "GLORIANNA", 0x181, 0x43,
    "VELIKA", 0x231, 0x9e,
    "MISCHA", 0x171, 0x3d,
    "VUKO", 0x18b, 0x48,
    "TATIAN", 0x136, 0x22,
    "IRMGARDE", 0x198, 0x4f,
    "ANSHELM", 0x1a2, 0x54,
    "RYSZARD", 0x23c, 0xa3,
    "VLADISLAV", 0x20f, 0,
    "FHALKEN", 0x148, 0x2b
};
/* ---- end of module data _DATA */
