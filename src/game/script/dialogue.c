/* @fragment CODE2:m23f70:1 */
#include "records.h"
#include "fixes.h"
#if FIX_B1122
extern void rng_draw_seed(unsigned); extern int rng_draw_next(void);   /* FIX_B1122: the drawing generator (src/core/rng.c) */
#endif
/* Uninitialised data of this module. */
short g_handover_items[22];
int g_handover_ident_bits;
struct dialogue_timer g_dialogue_timers[5];
int g_piece_count;
unsigned char g_dialogue_script[4096];
unsigned char g_dialogue_answer_text[1024];
/* BSS end */
#include "c2cine.h"
#include "c2state.h"
#include "codes.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2res.h"
#include "resfiles.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2text.h"
#include "c2world.h"
#include "c2lib.h"
#include "c2rules.h"

#define DIALOGUE_ANSWER_SLOTS   4
#define ANSWER_TEXT_SIZE        0x100   /* bytes of one expanded answer text */
#define ANSWER_EMPTY            0xffff  /* text id of an unused answer slot */
#define VOICE_NONE              0xffff  /* no voice sample for this line */
#define DIALOGUE_TIMERS         5
#include "story.h"


/* Dialogues: the interpreter for the conversation scripts of the game, the answer menu, the NPC companions that join and
   leave the party, and the word-wrapped text output the dialogues use.
   Main entry points: dialogue_start_encounter (run dialogue n, from the story and from the world), dialogue_play,
   script_step (one script instruction), gfx_draw_text_wrapped.

   A dialogue script is an array of 16-bit words (g_dialogue_script, loaded by dialogue_load_script), g_dialogue_pc is
   the index of the next word.  Instructions are an opcode word followed by operands (OP_* below); script_step returns
   STEP_CONTINUE after an ordinary instruction and a stop code (STEP_RETURN, STEP_MENU, STEP_END) otherwise.  The four
   answer slots g_dialogue_answers hold, per answer, the text id and the script position to continue at. */
#include "chars.h"
#include "records.h"
#include "world.h"
#include <stddef.h>
#include <string.h>
/* not declared by a header (lane 4.H): */
/* the script as 16-bit words (g_dialogue_script is declared as its 4096 bytes) */
#define script_words ((unsigned short *)g_dialogue_script)
#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131, lane 6.O (docs/gamepad.md 9; include/engpad.h): the dialogue on the game pad.  A page of speech waits for a
   click (the pad's A, or B: any button of the mouse); the answers are the menu's targets - the pointer on an answer lights
   it as the mouse does, A says it, B is the menu's right click (it leaves the menu); the party panel's portraits are the
   targets of the choice of the member who leaves (no way out: the screen has none). */
#include "engpad.h"
/* lane 6.S: the extent of a text as gfx_draw_text_wrapped lays it out (the same breaks, nothing drawn, the text left as it
   is): returns the lines, *w the widest line's width */
static int padd_wrapped_extent(const char *text, int max_width, int font, int *w)
{
    int lines = 0, space_width = 0, line_width, word_width; const char *scan, *line_end;
    *w = 0;
    if (!*text) return 0;
    for (;;) {
        line_width = word_width = 0; scan = text;
        for (;;) {                          /* gfx_draw_text_wrapped's inner loop: whole words while they fit */
            line_width += word_width;
            line_end = scan;
            word_width = space_width;
            while (*scan != ' ' && *scan != 0 && *scan != 1) word_width += text_char_width(*scan++, font);
            if (line_width + word_width > max_width) { if (line_end == text) line_end = 0; else line_end--; break; }
            if (*scan == 0 || *scan == 1) { line_end = scan; line_width += word_width; break; }
            space_width = text_char_width(' ', font);
            scan++;
        }
        lines++;
        if (!line_end) { if (word_width > *w) *w = word_width; break; }   /* a word wider than the line (the drawing would
                                                   not get past it) */
        if (line_width > *w) *w = line_width;
        if (*line_end == 0) break;          /* a 1 breaks the line, a 0 ends the text */
        space_width = 0;
        text = line_end + 1;
        while (*text == ' ') text++;
    }
    return lines;
}
/* the answers: the frame is the answer's number and its text as drawn (rows of 10 from row 0xdd + k * 0x16: the number at
   column 0x17, the text wrapped to 0x10a columns from 0x1f); the click as before, in the answer's slot */
static int padd_answer_targets(int *out, int max)
{
    int n = 0, k, *e, lines, w;
    for (k = 0; k < DIALOGUE_ANSWER_SLOTS && n < max; k++) {
        if (g_dialogue_answers[k].text_id == ANSWER_EMPTY || k >= g_dialogue_answer_count) continue;
        e = out + EPAD_TINTS * n++;
        e[0] = k; e[1] = 0xdd + k * 0x16; e[2] = 0x17; e[3] = 0x16; e[4] = 0x112; e[5] = 0xdd + k * 0x16 + 8; e[6] = 0x80; e[7] = 0;
        lines = padd_wrapped_extent(g_dialogue_answer_text + k * ANSWER_TEXT_SIZE, 0x10a, 1, &w);
        if (lines < 1) lines = 1;
        e[3] = (lines - 1) * 10 + text_font_height(1); e[4] = 0x1f + w - 0x17;
    }
    return n;
}
static const struct epad_screen padd_answers = { .kind = EPAD_CLICKS, .list = 1, .back = EPAD_BACK_RIGHT, .grid_row = -1, .targets = padd_answer_targets };
static int padd_drop_targets(int *out, int max)
{
    int n = 0, k, *e;
    for (k = 0; k < PARTY_SIZE && n < max; k++) {
        if (g_dialogue_member_greyed[k] || (g->party[k].status & MEMBER_GONE)) continue;
        e = out + EPAD_TINTS * n++;
        e[0] = k; e[1] = 0x136; e[2] = k * 0x50 + 0xd + (k >= 2); e[3] = 0x50; e[4] = 0x30;   /* lane 6.S: the portrait as drawn */
        e[5] = 0x14e; e[6] = k * 0x50 + 0xd + 0x10; e[7] = 0;   /* (the click as before: in the screen's own click box) */
    }
    return n;
}
static const struct epad_screen padd_drop = { .kind = EPAD_CLICKS, .back = EPAD_BACK_NONE, .grid_row = -1, .targets = padd_drop_targets };
static const struct epad_screen padd_page = { .kind = EPAD_PLAIN, .grid_row = -1 };
#endif
/* dialogue_load_script: load dialogue script `script` of the dialogue resource file: a word count followed by that many
   words, into g_dialogue_script; the program counter is set to 0. */
void dialogue_load_script(int script)
{
    res_script_load(9, gd->res_base_dialogue + script + g_dialogue_script_base, g_dialogue_script);
    g_dialogue_pc = 0;
}

/* gfx_draw_text_wrapped: src/engine/gfx/textwrap.c (lane 4.M1) */

/* dialogue_expand_alternatives: copy the text src to dst (size bytes, cleared first) and resolve the groups [plural|singular]:
   with several living members (not dead, not gone) the first alternative is kept, with exactly one the second. */
void dialogue_expand_alternatives(unsigned char *src, unsigned char *dst, int size)
{
    int i; int alive; unsigned char *scan;
    memset(dst, 0, size);
    alive = 0;
    for (i = 0; i < PARTY_SIZE; i++) if (!(g->party[i].status & (MEMBER_DEAD | MEMBER_GONE))) alive++;
    while (*src) {
        if (*src == '[') {
            src++;
            if (alive == 1) {
                while (*src++ != '|') ;
                while (*src != ']') *dst++ = *src++;
                src++;
            } else {
                while (*src != '|') *dst++ = *src++;
                scan = src + 1;
                while (*scan != ']') scan++;
                src = scan + 1;
            }
        } else *dst++ = *src++;
    }
}

/* dialogue_load_answers: expand the text of each used answer slot into g_dialogue_answer_text (one ANSWER_TEXT_SIZE
   buffer per slot, [a|b] groups resolved) and count the used slots in g_dialogue_answer_count. */
void dialogue_load_answers(void)
{
    int k; unsigned char *text;
    g_dialogue_answer_count = 0;
    text = g_dialogue_answer_text;
    for (k = 0; k < DIALOGUE_ANSWER_SLOTS; k++, text += ANSWER_TEXT_SIZE) {
        if (g_dialogue_answers[k].text_id != ANSWER_EMPTY) {
            g_dialogue_answer_count++;
            res_string_get(g_text_buf, g_dialogue_answers[k].text_id + g_dialogue_text_base);
            dialogue_expand_alternatives(g_text_buf, text, ANSWER_TEXT_SIZE);
        }
    }
}

/* dialogue_draw_answers: draw the answer panel: the frame picture and the numbered answer texts.  Answer `sel` is drawn in
   the highlight colour (the remap table dlgs->text_remap is passed as the text colour); the others only when `all`
   is nonzero.  sel == -1 (no answer selected) also redraws the speech box picture. */
void dialogue_draw_answers(int sel, int all)
{
    int k;
    gfx_set_draw_page(g_draw_page);
    if (sel == -1) gfx_draw_resource_picture(0x1e, 0xac, gd->res_base_dialogue + 3, 9);
    gfx_draw_resource_picture(0xdc, 0, gd->res_base_dialogue + 2, 9);
    for (k = 0; k < DIALOGUE_ANSWER_SLOTS; k++) {
        if (g_dialogue_answers[k].text_id != ANSWER_EMPTY) {
            if (k == sel) text_set_colour(dlgs->text_remap);
            else text_set_colour(0);
            if (k == sel || all) {
                text_draw_at(0xdd + k * 0x16, 0x17, str_int_to_dec(k + 1), 1);
                text_draw_char(0x3a, 1);
                gfx_draw_text_wrapped(0, 0xdd + k * 0x16, 0x1f, 10, 0x10a, g_dialogue_answer_text + k * ANSWER_TEXT_SIZE, 1);
            }
        }
    }
    text_set_colour(0);
}

/* dialogue_select_variant: evaluate a condition list at the program counter against the speaking member
   (g_dialogue_speaker).  The list is made of pairs (condition, text id) and ends with the condition 0x21 and the default
   text id; the first pair whose condition holds gives the result, otherwise the default.  The program counter is left
   behind the list.  Conditions: 0-5 alignment LG, NG, CG, LN, TN, CN; 6/7 charisma above 16 / below 10; 8/9 strength;
   10/11 intelligence; 12/13 dexterity; 14/15 constitution; 16/17 wisdom; 0x12-0x17 race human, elf, half-elf, dwarf,
   gnome, halfling; 0x18 demihuman (elf, dwarf, gnome or halfling); 0x19 fighter; 0x1a ranger; 0x1b paladin; 0x1c mage;
   0x1d cleric; 0x1e thief (in any class slot); 0x1f male; 0x20 female.
   NOTE (original behaviour, B066): condition 0x12 is tested twice. */
#define HAS_CLASS(m, c) ((m)->cls[0] == (c) || (m)->cls[1] == (c) || (m)->cls[2] == (c))
#define ABILITY(m, a) ((m)->ability[a][AB_CUR])
int dialogue_select_variant(void)
{
    int found, target;
    unsigned short *entry;
    struct party_member *m = &g->party[g_dialogue_speaker];
    found = 0;
    for (entry = &script_words[g_dialogue_pc];; entry += 2, g_dialogue_pc += 2) {
        if (*entry == 0x21) break;
        if (*entry == 0 && m->alignment == ALIGN_LG) goto hit;
        if (*entry == 1 && m->alignment == ALIGN_NG) goto hit;
        if (*entry == 2 && m->alignment == ALIGN_CG) goto hit;
        if (*entry == 3 && m->alignment == ALIGN_LN) goto hit;
        if (*entry == 4 && m->alignment == ALIGN_TN) goto hit;
        if (*entry == 5 && m->alignment == ALIGN_CN) goto hit;
        if (*entry == 6 && ABILITY(m, ABIL_CHA) > 0x10) goto hit;
        if (*entry == 7 && ABILITY(m, ABIL_CHA) < 10) goto hit;
        if (*entry == 8 && ABILITY(m, ABIL_STR) > 0x10) goto hit;
        if (*entry == 9 && ABILITY(m, ABIL_STR) < 10) goto hit;
        if (*entry == 0xa && ABILITY(m, ABIL_INT) > 0x10) goto hit;
        if (*entry == 0xb && ABILITY(m, ABIL_INT) < 10) goto hit;
        if (*entry == 0xc && ABILITY(m, ABIL_DEX) > 0x10) goto hit;
        if (*entry == 0xd && ABILITY(m, ABIL_DEX) < 10) goto hit;
        if (*entry == 0xe && ABILITY(m, ABIL_CON) > 0x10) goto hit;
        if (*entry == 0xf && ABILITY(m, ABIL_CON) < 10) goto hit;
        if (*entry == 0x10 && ABILITY(m, ABIL_WIS) > 0x10) goto hit;
        if (*entry == 0x11 && ABILITY(m, ABIL_WIS) < 10) goto hit;
        if (*entry == 0x12 && m->race == RACE_HUMAN) goto hit;
        if (*entry == 0x13 && m->race == RACE_ELF) goto hit;
        if (*entry == 0x14 && m->race == RACE_HALF_ELF) goto hit;
        if (*entry == 0x15 && m->race == RACE_DWARF) goto hit;
        if (*entry == 0x16 && m->race == RACE_GNOME) goto hit;
        if (*entry == 0x17 && m->race == RACE_HALFLING) goto hit;
        if (*entry == 0x12 && m->race == RACE_HUMAN) goto hit;      /* B066 */
        if (*entry == 0x18 && (m->race == RACE_ELF || m->race == RACE_DWARF || m->race == RACE_GNOME || m->race == RACE_HALFLING)) goto hit;
        if (*entry == 0x19 && HAS_CLASS(m, CLASS_FIGHTER)) goto hit;
        if (*entry == 0x1a && HAS_CLASS(m, CLASS_RANGER)) goto hit;
        if (*entry == 0x1b && HAS_CLASS(m, CLASS_PALADIN)) goto hit;
        if (*entry == 0x1c && HAS_CLASS(m, CLASS_MAGE)) goto hit;
        if (*entry == 0x1d && HAS_CLASS(m, CLASS_CLERIC)) goto hit;
        if (*entry == 0x1e && HAS_CLASS(m, CLASS_THIEF)) goto hit;
        if (*entry == 0x1f && m->sex == SEX_MALE) goto hit;
        if (*entry == 0x20 && m->sex == SEX_FEMALE) goto hit;
        continue;
    hit:
        if (!found) {
            found = 1;
            target = entry[1];
        }
    }
    if (!found) target = entry[1];
    g_dialogue_pc += 2;
    return target;
}

#undef HAS_CLASS
#undef ABILITY
/* snd_play_voice: src/engine/audio/voice.c (lane 4.M1) */

/* dialogue_say_line: script op 2: the next script word is the voice sample number, then select the text variant for the
   speaker (dialogue_select_variant), draw it in the speech box and wait for a click.  With sound on, the voice sample is
   played and the wait ends with the click or the sample; in dialogue 9 sample 2 and in dialogue 0x17 sample 0 are followed
   by a scripted reply sample. */
#include "snd.h"
void dialogue_say_line(void)
{
    int text, sample; unsigned short voice, reply;
    voice = script_words[g_dialogue_pc++];
    text = dialogue_select_variant();
    gfx_set_draw_page(g_draw_page);
    gfx_draw_resource_picture(0x1e, 0xac, gd->res_base_dialogue + 3, 9);
    res_string_get(g_text_buf, text + g_dialogue_text_base);
    gfx_draw_text_wrapped(0, 0x20, 0xaf, 0xc, 0x7b, g_text_buf, 1);
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_PUSH(&padd_page);              /* lane 6.O: a page of speech - any button goes on (the answers' highlight waits) */
#endif
    if (voice != VOICE_NONE && g_opt_sound != 0 && g_snd_sfx_ready != 0) {
        sample = gd->snd_base_dialogue + g_dialogue_voice_base + voice;
        snd_sfx_set_res_type(10);
        snd_sfx_play(sample);
        snd_sfx_set_res_type(6);
        gfx_page_copy_region(g_draw_page, 8, 0xa0, 0xd2, 0xa0);
        while (mouse_poll_buttons()) dialogue_run_timers();
        while (!mouse_poll_buttons() && snd_sfx_is_playing()) dialogue_run_timers();
        snd_sfx_stop();
        if (g_dialogue_id == 9) {
            if (voice == 2) reply = 10;
            else reply = VOICE_NONE;
        } else if (g_dialogue_id == 0x17 && voice == 0) {
            reply = 2;
        } else {
            reply = VOICE_NONE;
        }
        if (reply != VOICE_NONE) {
            sample = gd->snd_base_dialogue + g_dialogue_voice_base + reply;
            snd_sfx_set_res_type(10);
            snd_sfx_play(sample);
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
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_POP();
#endif
}

/* party_load_npc_template: script op 5/helper: copy the NPC template (number = next script word) of g_npc_member_templates
   into party slot `who`, clear its run-time part, recompute thac0, set the caster bits and spell books (paladin, mage,
   clerics get their books; a mage starts with item 0xa6 in the first slot) and mark it as an NPC companion (MEMBER_GUEST). */
void party_load_npc_template(int who)
{
    struct party_member *m = &g->party[who];
    const struct party_member *templates = (const struct party_member *)g_npc_member_templates;   /* declared as its bytes */
    int template = script_words[g_dialogue_pc++];
    memmove(m, &templates[template], sizeof *m);
    memset(m->hand_cooldown, 0, sizeof *m - offsetof(struct party_member, hand_cooldown));
    m->thac0 = advance_thac0(who);
    m->caster = 0;
    if (m->cls[0] == CLASS_PALADIN) {
        m->caster |= CASTER_PALADIN;
        spellbook_init_paladin(who, m->level[0]);
    }
    if (m->cls[0] == CLASS_MAGE || m->cls[1] == CLASS_MAGE || m->cls[2] == CLASS_MAGE) {
        m->inv[0] = 0xa6;
        m->caster |= CASTER_MAGE;
    }
    if (m->cls[0] == CLASS_CLERIC) {
        m->caster |= CASTER_PRIEST;
        spellbook_init_cleric(who, m->level[0]);
    }
    if (m->cls[1] == CLASS_CLERIC) {
        m->caster |= CASTER_PRIEST;
        spellbook_init_cleric(who, m->level[1]);
    }
    if (m->cls[2] == CLASS_CLERIC) {
        m->caster |= CASTER_PRIEST;
        spellbook_init_cleric(who, m->level[2]);
    }
    m->status |= MEMBER_GUEST;
}

/* party_find_npc: index of the party slot holding the NPC companion (MEMBER_GUEST) called `name`, -1 if there is none. */
int party_find_npc(const char *name)
{
    int i;
    for (i = 0; i < PARTY_SIZE; i++) {
        if (strcmp(g->party[i].name, name) == 0 && (g->party[i].status & MEMBER_GUEST)) return i;
    }
    return -1;
}

/* npc_leave_farewell: party slot `slot` leaves the party: if it is one of the ten named NPCs, a living one says its
   farewell line (voice and string from g_named_npc_table), the NPC's "in the party" quest flag (4 + n) is cleared, a dead
   one sets its "died" flag (0xf + n), and some NPCs set a further story flag. */
void npc_leave_farewell(int slot)
{
    int npc;
    for (npc = 0; npc < 10; npc++) {
        if (strcmp(P32_GET(g_named_npc_table[npc].name), g->party[slot].name) == 0) {
            if (!(g->party[slot].status & MEMBER_DEAD)) {
                g_speech_voice = g_named_npc_table[npc].voice;
                hud_party_say(slot, g_named_npc_table[npc].say_string);
            }
            quest_flag_clear(npc + 4);
            if (g->party[slot].status & MEMBER_DEAD) quest_flag_set(npc + 0xf);
            switch (npc) {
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

/* npc_store_template: write party slot `slot` back into the NPC template of the same name (the saved record keeps no items). */
void npc_store_template(int slot)
{
    int k; struct party_member *template = (struct party_member *)g_npc_member_templates;   /* declared as its bytes */
    for (k = 0; k < 10; k++, template++) {
        if (strcmp(template->name, g->party[slot].name) == 0) {
            memmove(template, &g->party[slot], sizeof *template);
            memset(template->inv, -1, sizeof template->inv);
            return;
        }
    }
}

/* party_drop_pack: drop every item of party slot `slot` (all inventory slots except item 0xa6) at the party position. */
void party_drop_pack(int slot)
{
    int k;
    for (k = 0; k < INV_SLOTS; k++) {
        if (g->party[slot].inv[k] != -1 && g->party[slot].inv[k] != 0xa6)
            floor_item_drop(0x80, g->party[slot].inv[k], party_slot_identified(slot, k), gw->party_x, gw->party_y, 1, 0);
    }
}

/* dialogue_choose_member_to_drop: the party is full and an NPC wants to join: show the party panel with the members that
   cannot be replaced greyed out and let the player click one.  Only NPC companions (MEMBER_GUEST) and dead members can be
   chosen; possessed members cannot, nor IRMGARDE in dialogue 0x1c.  The chosen member's items and identified bits are
   copied to the hand-over buffer (g_handover_items), a companion leaves with its farewell and its record is stored back in
   its template.  Returns the party slot. */
int dialogue_choose_member_to_drop(void)
{
    int k, mouse_x, irmgarde, mouse_y, portrait_top, chosen, picked;
    irmgarde = party_find_npc("IRMGARDE");
    picked = 0;
    memset(g_dialogue_member_greyed, 0, sizeof g_dialogue_member_greyed);
    for (k = 0; k < PARTY_SIZE; k++) {
        if (g->party[k].status & (MEMBER_POSSESSED | MEMBER_STATE_0040)) g_dialogue_member_greyed[k] = 1;
        else if (!(g->party[k].status & MEMBER_GUEST) && !(g->party[k].status & MEMBER_DEAD)) g_dialogue_member_greyed[k] = 1;
        if (g_dialogue_id == 0x1c && k == irmgarde) g_dialogue_member_greyed[k] = 1;
    }
    gfx_page_show_back();
    ui_draw_stone_frame(g_draw_page, 0xf, 0x40, 0x32, 0xc0);
    gfx_draw_text_wrapped(0, 0x14, 0x46, 0x12, 0xb4, P32_GET(g_drop_member_prompt), 1);
    dialogue_draw_party_panel();
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_PUSH(&padd_drop);              /* lane 6.O: the portraits on the pad */
#endif
    while (!picked) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        if (pnt->mouse.buttons & 2) continue;
        mouse_x = pnt->mouse.x;
        mouse_y = pnt->mouse.y;
        for (k = 0; k < PARTY_SIZE; k++) {
            portrait_top = k * 0x50 + 0xd;
            if (mouse_x >= 0x136 && mouse_x < 0x166 && mouse_y >= portrait_top && mouse_y < portrait_top + 0x20 && !g_dialogue_member_greyed[k]) {
                picked = 1;
                chosen = k;
                break;
            }
        }
    }
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_POP();
#endif
    memmove(g_handover_items, g->party[chosen].inv, sizeof g->party[chosen].inv);
    g_handover_ident_bits = g->party[chosen].identified;
    if (g->party[chosen].status & MEMBER_GUEST) {
        npc_leave_farewell(chosen);
        npc_store_template(chosen);
    }
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_page_show_back();
    ui_click_flush();
    memset(g_dialogue_member_greyed, 0, sizeof g_dialogue_member_greyed);
    return chosen;
}

/* party_receive_handed_items: give the items of the hand-over buffer (g_handover_items, identified bits in
   g_handover_ident_bits) to party slot `member`: the first PACK_SLOTS go into free pack slots, or are dropped at the party
   position when the pack is full; the remaining slots (equipment of the replaced member) are always dropped.  Item 0xa6 is not handed over. */
void party_receive_handed_items(int member)
{
    int k, j;
    short *inv = g->party[member].inv;
    for (k = 0; k < PACK_SLOTS; k++) {
        if (g_handover_items[k] == -1 || g_handover_items[k] == 0xa6) continue;
        for (j = 0; j < PACK_SLOTS; j++) {
            if (inv[j] == -1) {
                inv[j] = g_handover_items[k];
                party_set_slot_identified(member, j, (g_handover_ident_bits & 1 << k) >> k);
                break;
            }
        }
        if (j == PACK_SLOTS) floor_item_drop(0x80, g_handover_items[k], (g_handover_ident_bits & 1 << k) >> k, gw->party_x, gw->party_y, 1, 0);
    }
    for (k = PACK_SLOTS; k < INV_SLOTS; k++)
        if (g_handover_items[k] != -1) floor_item_drop(0x80, g_handover_items[k], (g_handover_ident_bits & 1 << k) >> k, gw->party_x, gw->party_y, 1, 0);
}

/* party_npc_join: script op 5: an NPC companion joins the party.  It takes the first empty party slot; if the party is
   full the player chooses a member to leave (dialogue_choose_member_to_drop), that member's magic is dispelled, the NPC
   template is loaded into its slot, the handed-over items are given to the NPC, and the spell panel is closed if it
   showed the replaced member (the left panel serves members 0 / 1 and their portraits, the right one 2 / 3).  Lane 4.U3:
   the party changes are the rules party_npc_join_free_slot and party_npc_replace (below); this function asks the player
   and closes the spell panel. */
void party_npc_join(void)
{
    int replaced;
    if (!party_npc_join_free_slot()) {
        replaced = dialogue_choose_member_to_drop();
        party_npc_replace(replaced);
        if (replaced / 2 == 0) {
            if (pnl->spellpanel_open[0] && replaced == pnl->spellpanel_member[0]) {
                pnl->portrait_dirty[0] = 1;
                pnl->spellpanel_open[0] = 0;
                pnl->portrait_dirty[1] = 1;
            }
        } else if (pnl->spellpanel_open[1] && replaced == pnl->spellpanel_member[1]) {
            pnl->portrait_dirty[2] = 1;
            pnl->spellpanel_open[1] = 0;
            pnl->portrait_dirty[3] = 1;
        }
    }
}

/* party_give_item: script op 6: give the party item type `item`: onto the cursor if it is empty, else into the first free
   pack slot of a member in the party, else dropped at the party position.  Item 0x90 becomes 0x94; items 0x78 and 0x9b can
   be given only once (quest flags 0x58 / 0x59). */
void party_give_item(int item)
{
    int k, j;
    if (item == 0x90) item = 0x94;
    if (item == 0x78) {
        if (quest_flag_test(0x58) == 1) return;
        quest_flag_set(0x58);
    }
    if (item == 0x9b) {
        if (quest_flag_test(0x59) == 1) return;
        quest_flag_set(0x59);
    }
    if (pnt->cursor.held_item == -1) { cursor_set_held_item(item, 0); return; }
    for (k = 0; k < PARTY_SIZE; k++) {
        if (!(g->party[k].status & MEMBER_GONE)) {
            for (j = 0; j < PACK_SLOTS; j++) {
                if (g->party[k].inv[j] == -1) {
                    g->party[k].inv[j] = item;
                    party_set_slot_identified(k, j, 0);
                    return;
                }
            }
        }
    }
    floor_item_drop(0x80, item, 0, gw->party_x, gw->party_y, 1, 0);
}

/* item_drop_at_party: drop an item of type `item` at the party position. */
void item_drop_at_party(int item) { floor_item_drop(0x80, item, 0, gw->party_x, gw->party_y, 1, 0); }

/* dialogue_add_answer: script ops 19 / 26: read an answer (text id, script position) from the next two script words and
   put it into the first free answer slot (mode 0) or in front, shifting the others down (mode 1), then reload the texts. */
void dialogue_add_answer(int mode)
{
    int k;
    if (mode == 0) {
        for (k = 0; k < DIALOGUE_ANSWER_SLOTS; k++) {
            if (g_dialogue_answers[k].text_id == ANSWER_EMPTY) {
                g_dialogue_answers[k].text_id = script_words[g_dialogue_pc++];
                g_dialogue_answers[k].script_pc = script_words[g_dialogue_pc++];
                break;
            }
        }
    } else {
        memmove(&g_dialogue_answers[1], &g_dialogue_answers[0], 12);
        g_dialogue_answers[0].text_id = script_words[g_dialogue_pc++];
        g_dialogue_answers[0].script_pc = script_words[g_dialogue_pc++];
    }
    dialogue_load_answers();
}

/* dialogue_remove_answer: script op 20: remove the answer whose text id is the next script word; the later slots move up,
   the last becomes empty, then the answer texts are reloaded. */
void dialogue_remove_answer(void)
{
    int k; unsigned removed_id;
    removed_id = script_words[g_dialogue_pc++];
    for (k = 0; k < DIALOGUE_ANSWER_SLOTS; k++) {
        if (g_dialogue_answers[k].text_id == removed_id) {
            if (k != DIALOGUE_ANSWER_SLOTS - 1) memmove(&g_dialogue_answers[k], &g_dialogue_answers[k + 1], (DIALOGUE_ANSWER_SLOTS - 1 - k) * sizeof g_dialogue_answers[0]);
            g_dialogue_answers[DIALOGUE_ANSWER_SLOTS - 1].text_id = ANSWER_EMPTY;
            g_dialogue_answer_count--;
            break;
        }
    }
    dialogue_load_answers();
}

/* dialogue_hide_monsters: script op 22: the next script word is a monster type: every present monster of that type is
   removed from play (absent, hit points 0); 0xffff makes every present monster of type 0x18 absent (its hit points
   stay).  Word 0x29 then runs a loop meant to bring back the monsters of type 0x2a; B510: it clears the absent bit only
   of the monsters whose bit is already clear, so it changes nothing. */
void dialogue_hide_monsters(void)
{
    int k; unsigned short type;
    type = script_words[g_dialogue_pc++];
    for (k = 0; k < gd->level_header.n_monsters; k++) {
        if (!gh->monsters[k].absent) {
            if (type == 0xffff) {
                if (gh->monsters[k].type == 0x18) gh->monsters[k].absent = 1;
            } else if (type == gh->monsters[k].type) {
                gh->monsters[k].hp = 0;
                gh->monsters[k].absent = 1;
            }
        }
    }
    if (type == 0x29) {
        for (k = 0; k < gd->level_header.n_monsters; k++)
            if (!gh->monsters[k].absent && gh->monsters[k].type == 0x2a) gh->monsters[k].absent = 0;   /* B510 */
    }
}

/* dialogue_draw_frame_corners: draw the four corner pieces of the dialogue text box (script op 17 and dialogue_play). */
void dialogue_draw_frame_corners(void)
{
    gfx_draw_res(0, 8, 0xc, gd->res_base_dialogue + 5, 9);
    gfx_draw_res(1, 8, 0x74, gd->res_base_dialogue + 5, 9);
    gfx_draw_res(2, 0xa6, 0xc, gd->res_base_dialogue + 5, 9);
    gfx_draw_res(3, 0xa6, 0x74, gd->res_base_dialogue + 5, 9);
}

/* item_count_in_container: add to g_piece_count the number of times item type `item` is `container` itself or is found in it,
   looking recursively into the containers inside it (the container type gives the slot list). */
void item_count_in_container(short container, short item)
{
    int k, kind; short *slot;
    if (container == item) { g_piece_count++; return; }
    if (P32_GET(gw->item_types)[container].cls == ITEM_CLASS_CONTAINER) {
        kind = P32_GET(gw->item_types)[container].sub;
        slot = P32_GET(g_container_types[kind].slots);
        for (k = 0; k < g_container_types[kind].capacity; slot++, k++)
            if (*slot != -1) item_count_in_container(*slot, item);
    }
}

/* party_has_all_item_pieces: does the party hold all fifteen pieces of item type 0x75, counting the cursor item, every
   member's items and the contents of containers? */
#define ITEM_PIECE 0x75
int party_has_all_item_pieces(void)
{
    int k, j;
    g_piece_count = 0;
    if (pnt->cursor.held_item != -1) {
        if (item_container_holds(pnt->cursor.held_item, ITEM_PIECE)) g_piece_count++;
    }
    for (k = 0; k < PARTY_SIZE; k++) {
        if (!(g->party[k].status & MEMBER_GONE)) {
            for (j = 0; j < INV_SLOTS; j++) {
                if (g->party[k].inv[j] != -1) item_count_in_container(g->party[k].inv[j], ITEM_PIECE);
            }
        }
    }
    return g_piece_count == 0xf;
}

/* script_step: execute the instruction at the program counter g_dialogue_pc of the dialogue script and advance.
   Returns STEP_CONTINUE, or a stop code: STEP_RETURN (op 7), STEP_MENU (op 14), STEP_END (op 27, op 36, or the abort flag).
   The opcodes and their operands: OP_* (story.h).  Lane 4.U3: the operations that change only the dialogue and game
   state are the rule script_dialogue_op (below); this function reads the opcode and does what is shown, played, asked
   or loaded: the spoken line, the NPC that joins (the player may choose whom it replaces), the item given to or taken
   from the party (the cursor item), the answer texts, the pictures, the page shown, the sub-script call, the sound,
   the music and the cinematic. */
#define NEXT_WORD() (script_words[g_dialogue_pc++])
#if FIX_B1122
/* FIX_B1122 (docs/fixes.md): the random picture of OP_DRAW_PICTURE_RANDOM takes the drawing generator */
#define RND(n) ((unsigned)((n) * rng_draw_next()) >> 15)
#else
#define RND(n) ((unsigned)((n) * rng_next()) >> 15)
#endif
int script_step(void)
{
    int op, step, k, word, return_pc; char *picture;
    if (g_dialogue_abort) return STEP_END;
    op = NEXT_WORD();
    step = script_dialogue_op(op);
    if (step != SCRIPT_OP_UI) return step;
    switch (op) {
    case OP_SAY_LINE: dialogue_say_line(); break;
    case OP_NPC_JOIN: party_npc_join(); break;
    case OP_GIVE_ITEM: party_give_item(NEXT_WORD()); break;
    case OP_REMOVE_ITEM: party_remove_item(NEXT_WORD()); break;
    case OP_SET_ANSWER_TEXT:
        word = NEXT_WORD();
        g_dialogue_answers[NEXT_WORD()].text_id = word;
        dialogue_load_answers();
        break;
    case OP_ADD_ANSWER: dialogue_add_answer(0); break;
    case OP_ADD_ANSWER_FIRST: dialogue_add_answer(1); break;
    case OP_REMOVE_ANSWER: dialogue_remove_answer(); break;
    case OP_DRAW_PICTURE:
        gfx_set_draw_page(g_draw_page);
        gfx_draw_resource_picture(script_words[g_dialogue_pc + 1], script_words[g_dialogue_pc + 2], gd->res_base_dialogue + g_dialogue_picture_base + script_words[g_dialogue_pc], 9);
        g_dialogue_pc += 3;
        break;
    case OP_DRAW_PICTURE_STRIPS:
        g_cursor_busy = 1;
        gfx_set_clip(8, 0xc, 0xcf, 0x9b);
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res_strips(script_words[g_dialogue_pc + 1], script_words[g_dialogue_pc + 2], gd->res_base_dialogue + g_dialogue_picture_base + script_words[g_dialogue_pc], 9);
        gfx_set_clip(0, 0, 0x18f, 0x13f);
        g_cursor_busy = 0;
        g_dialogue_pc += 3;
        break;
    case OP_DRAW_PICTURE_MIRROR:
        gfx_set_draw_page(g_draw_page);
        picture = res_get(gd->res_base_dialogue + g_dialogue_picture_base + script_words[g_dialogue_pc], 9);
        gfx_mirror_picture(picture);
        gfx_draw_resource_picture(script_words[g_dialogue_pc + 1], script_words[g_dialogue_pc + 2], gd->res_base_dialogue + g_dialogue_picture_base + script_words[g_dialogue_pc], 9);
        gfx_mirror_picture(picture);
        g_dialogue_pc += 3;
        break;
    case OP_DRAW_PICTURE_RANDOM:
        gfx_set_draw_page(g_draw_page);
        gfx_draw_resource_picture(script_words[g_dialogue_pc + 2], script_words[g_dialogue_pc + 3],
                                  gd->res_base_dialogue + g_dialogue_picture_base + script_words[g_dialogue_pc] + RND(script_words[g_dialogue_pc + 1]), 9);
        g_dialogue_pc += 4;
        break;
    case OP_SHOW_FRAME:
        gfx_set_draw_page(g_draw_page);
        dialogue_draw_frame_corners();
        if (!g_dialogue_menu_active) {
            gfx_page_show(g_draw_page);
            g_draw_page ^= 1;
            gfx_page_show_back();
        } else gfx_page_copy_region(g_draw_page, 8, 0xc, 0xc8, 0x90);
        if (g_dialogue_in_call) {
            clock_wait_ticks(4, 0);
            clock_frame_mark();
        }
        break;
    case OP_CALL:
        g_dialogue_in_call = 1;
        k = NEXT_WORD();
        return_pc = g_dialogue_pc;
        g_dialogue_pc = k;
        while (!script_step()) ;
        g_dialogue_in_call = 0;
        g_dialogue_pc = return_pc;
        break;
    case OP_PLAY_SOUND:
        word = NEXT_WORD();
        if (word != 3 && word != 0x88) snd_sfx_play(gd->snd_base_script + word);
        break;
    case OP_PLAY_MUSIC:
        if (g_dialogue_id != 0x1a) {
            snd_music_wait_fade();
            snd_music_set_tempo(0x64);
            snd_music_set_volume(0x37);
            snd_music_play_fade(NEXT_WORD(), 1, MUSIC_FADE_TIME);
        } else g_dialogue_pc++;
        break;
    case OP_PLAY_CINE:
        cine_play(NEXT_WORD());
        g_dialogue_done = 1;
        return STEP_END;
    }
    return STEP_CONTINUE;
}

#undef NEXT_WORD
#undef RND
/* dialogue_call_script: run the script from position `pc` up to its stop code, then restore the program counter (no caller). */

void dialogue_call_script(int pc)
{
    int saved_pc = g_dialogue_pc;
    g_dialogue_pc = pc;
    while (!script_step());
    g_dialogue_pc = saved_pc;
}

/* dialogue_goto_script: set the program counter to `pc` and run the script up to its stop code (no caller). */

void dialogue_goto_script(int pc) { g_dialogue_pc = pc; while (!script_step()); }

/* dialogue_speak_answer: the player chose answer `answer`: pick a random member able to speak (not gone, dead, paralysed
   or in state 0x40; the choice cycles through the party from a random start), show the party panel with the others greyed
   out, print the speaker's name and the answer text in the speech box and make that member the speaker
   (g_dialogue_speaker). */
void dialogue_speak_answer(int answer)
{
    int roll, k, speaker;
    roll = (unsigned)(rng_next() * 6) >> 15;
    for (k = 0, speaker = 0; k < roll + 4; k++) {
        if (!(g->party[k % PARTY_SIZE].status & (MEMBER_GONE | MEMBER_DEAD | MEMBER_PARALYSED | MEMBER_STATE_0040))) speaker = k;
    }
    speaker %= PARTY_SIZE;
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < PARTY_SIZE; k++) {
        if (k != speaker) g_dialogue_member_greyed[k] = 1;
    }
    dialogue_draw_party_panel();
    memset(g_dialogue_member_greyed, 0, sizeof g_dialogue_member_greyed);
    gfx_draw_resource_picture(0xdc, 0, gd->res_base_dialogue + 2, 9);
    text_draw_centred(0xe7, 0, 0x140, g->party[speaker].name, 1);
    text_draw_char(0x3a, 1);
    gfx_draw_text_wrapped(0, 0xf6, 0x1f, 0xa, 0x10a, g_dialogue_answer_text + answer * ANSWER_TEXT_SIZE, 1);
    g_dialogue_speaker = speaker;
    gfx_page_show_with_item(g_draw_page, pnt->cursor.held_item, pnt->cursor.held_identified);
    g_draw_page ^= 1;
    gfx_set_draw_page(g_draw_page);
}

/* dialogue_draw_party_panel: draw the party panel of the dialogue screen: for each member in the party the portrait
   (tinted by the status icon; greyed out members use tint 0) and a hit-point bar below it (hp relative to the maximum,
   in three colours), then a marker in each empty slot. */
void dialogue_draw_party_panel(void)
{
    int k, y, portrait, tint, bar_len;
    struct party_member *m;
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < PARTY_SIZE; k++) {
        m = &g->party[k];
        if (m->status >= MEMBER_GONE) continue;
        portrait = gd->res_base_portraits + m->sex * 0x17 + m->face;
        if (m->status & MEMBER_POSSESSED) portrait += 0x2e;
        tint = party_status_icon(k);
        if (g_dialogue_member_greyed[k]) tint = 0;
        y = k * 0x50 + 0xd + (k >= 2);
        gfx_draw_res_remap(0, 0x136, y, portrait, 1, g_status_tint_0_2 + tint * 0x100);
        if (m->status & MEMBER_DEAD) continue;
        gfx_rect_fill(0x136, y + 0x30, 0x50, 6, 0);
        bar_len = ((m->hp_max >> 1) + party_effective_hp(k) * 0x50) / m->hp_max;
        y += 0x31;
        if (bar_len > 0x50) gfx_rect_fill(0x136, y, 0x50, 4, 0x1b);
        else if (bar_len > 0x14) gfx_rect_fill(0x50 - bar_len + 0x136, y, bar_len, 4, 0x43);
        else gfx_rect_fill(0x50 - bar_len + 0x136, y, bar_len, 4, 0x57);
    }
    gfx_draw_res(0, 0x136, 0x8e, gd->res_base_dialogue + 6, 9);
    for (k = 0; k < PARTY_SIZE; k++) {
        if (g->party[k].status & MEMBER_GONE) {
            y = k * 0x50 + k / 2 + 0xb;
            gfx_draw_resource_picture(0x134, y, gd->res_base_dialogue + 4, 9);
        }
    }
}

/* dialogue_run_timers: run the script of every dialogue timer (op 15) whose due tick has passed, then reschedule it. */
void dialogue_run_timers(void)
{
    int k, saved_pc;
    for (k = 0; k < DIALOGUE_TIMERS; k++) {
        if (g_dialogue_timers[k].script != -1) {
            if (clock_ticks() > (unsigned)g_dialogue_timers[k].due) {
                saved_pc = g_dialogue_pc;
                g_dialogue_pc = g_dialogue_timers[k].script;
                while (script_step() == 0) ;
                g_dialogue_pc = saved_pc;
                g_dialogue_timers[k].due = clock_ticks() + g_dialogue_timers[k].period;
            }
        }
    }
}

/* dialogue_answer_menu: the answer menu of the dialogue (script stop code 2): list the answers, highlight the one under the
   mouse, and on a click (left button) let the speaker say it and run the script from its target position; repeat until
   the script ends the dialogue or aborts.  A right click leaves the menu.
   NOTE (original behaviour, B065): the test of the mouse column (y < 0x17 && y > 0x129) can never be true, so the answer is
   found from the row alone. */
void dialogue_answer_menu(void)
{
    int hover, slot, buttons, mouse_col;
    dialogue_load_answers();
    hover = -1;
    dialogue_draw_answers(hover, 1);
    gfx_page_show_with_item(g_draw_page, pnt->cursor.held_item, pnt->cursor.held_identified);
    g_draw_page ^= 1;
    gfx_set_draw_page(g_draw_page);
    g_dialogue_menu_active = 1;
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_PUSH(&padd_answers);           /* lane 6.O: the answers on the pad */
#endif
    for (;;) {
        while (mouse_poll_buttons()) dialogue_run_timers();
        while ((buttons = mouse_poll_buttons()) == 0) {
            dialogue_run_timers();
            mouse_col = pnt->mouse.y;
            slot = pnt->mouse.x;
            if ((mouse_col < 0x17 && mouse_col > 0x129) || slot < 0xdd || slot >= 0x12a - (DIALOGUE_ANSWER_SLOTS - g_dialogue_answer_count) * 0x16) slot = -1;
            else {
                slot = (slot - 0xdd) / 0x16;
                if (slot < 0 || slot > 3) slot = -1;
                if (g_dialogue_answers[slot].text_id == ANSWER_EMPTY) slot = -1;
            }
            if (slot != hover) {
                dialogue_draw_answers(slot, 1);
                hover = slot;
                gfx_page_copy_region(g_draw_page, 0xdc, 0, 0x50, 0x140);
            }
        }
        if (buttons & 2) break;
        if (hover < 0 || hover >= g_dialogue_answer_count) continue;
        dialogue_speak_answer(hover);
        g_dialogue_pc = g_dialogue_answers[hover].script_pc;
        while (!script_step()) ;
        if (g_dialogue_abort || g_dialogue_done) break;
        dialogue_draw_party_panel();
        dialogue_draw_answers(-1, 1);
        gfx_page_show_with_item(g_draw_page, pnt->cursor.held_item, pnt->cursor.held_identified);
        g_draw_page ^= 1;
        hover = -1;
        gfx_set_draw_page(g_draw_page);
    }
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_POP();
#endif
    ui_click_flush();
}

/* story_dissolve_fixture_4e: story effect: the first fixture of type 0x4e is removed from the fixture list and five floor
   items (types 0x52, 0x5c, 0x5f, 0x66, 0x69: the dissolve effects) are created at its position.
   NOTE (original behaviour, B068): the count is not decremented after the records move up, and the move copies two records
   more than the list holds behind the removed one. */
void story_dissolve_fixture_4e(void)
{
    int k;
    for (k = 0; k < gd->level_header.n_fixtures; k++) {
        if (gw->fixtures[k].type == 0x4e) {
            floor_item_drop(0x80, 0x52, 0, gw->fixtures[k].col, gw->fixtures[k].row, 0, 0);
            floor_item_drop(0x80, 0x5c, 0, gw->fixtures[k].col, gw->fixtures[k].row, 0, 0);
            floor_item_drop(0x80, 0x5f, 0, gw->fixtures[k].col, gw->fixtures[k].row, 0, 0);
            floor_item_drop(0x80, 0x66, 0, gw->fixtures[k].col, gw->fixtures[k].row, 0, 0);
            floor_item_drop(0x80, 0x69, 0, gw->fixtures[k].col, gw->fixtures[k].row, 0, 0);
#if FIX_B068
            memmove(&gw->fixtures[k], &gw->fixtures[k + 1], (gd->level_header.n_fixtures - k - 1) * sizeof gw->fixtures[0]);   /* FIX_B068 (docs/fixes.md) */
            gd->level_header.n_fixtures--;
#else
            memmove(&gw->fixtures[k], &gw->fixtures[k + 1], (gd->level_header.n_fixtures - k + 1) * sizeof gw->fixtures[0]);   /* B068 */
#endif
            return;
        }
    }
}

/* dialogue_play: run the loaded dialogue from the start: the script up to its first stop code; on STEP_MENU draw the box
   corners, run the answer menu and then the rest of the script from where it stopped.  After dialogue 0x13 with quest
   flag 0x2e set the fixture of type 0x4e dissolves. */

void dialogue_play(void)
{
    int result, saved_pc;
    g_dialogue_pc = 0;
    do { result = script_step(); } while (result != STEP_MENU && result != STEP_END);
    if (result != STEP_END) {
        saved_pc = g_dialogue_pc;
        dialogue_draw_frame_corners();
        dialogue_answer_menu();
        g_dialogue_pc = saved_pc;
        do { result = script_step(); } while (result != STEP_END);
    }
    if (g_dialogue_id == 0x13) {
        if (quest_flag_test(0x2e) == 1) story_dissolve_fixture_4e();
    }
}

/* dialogue_draw_screen_frame: draw the two background panels of the dialogue screen and the party panel (no caller; the
   compiler places the head of dialogue_draw_party_panel behind this function's tail jump). */

void dialogue_draw_screen_frame(void)
{
    gfx_set_draw_page(g_draw_page);
    gfx_draw_resource_picture(0, 0, gd->res_base_dialogue, 9);
    gfx_draw_resource_picture(0xc8, 0, gd->res_base_dialogue + 1, 9);
    dialogue_draw_party_panel();
}

/* dialogue_start_encounter: run dialogue `encounter`: remember and fade out the music (except for dialogue 0x1c), reset the
   dialogue state (flags, bases, timers, text remap, answers), switch to the dialogue screen, load the script and play it
   (dialogue_play).  Afterwards apply the story consequences of some dialogues (0x1f: open a wall of the level map; 0x14:
   if quest flag 0x26 became set move the party to level 6; 0x12, 0x20 and 0x25: queue a story event), restore the music,
   redraw the game screen and the previous UI state.
   The text colour map (dlgs->text_remap) is the identity but for entry TEXT_REMAP_HIGHLIGHT, the highlight colour. */
#define TEXT_REMAP_HIGHLIGHT 0x1b   /* the text colour that the selected answer draws in colour 0x45 */
#define POS_CENTRE_OF(cell) (((cell) << 16) | CELL_CENTRE)   /* 16.16 position of the centre of a cell */
void dialogue_start_encounter(int encounter)
{
    int music_group, music_song, saved_world_active, saved_screen, music_volume, music_tempo, was_flag_set, k;
    if (encounter != 0x1c) {
        music_group = snd_music_get_group();
        music_song = snd_music_get_song();
        music_volume = snd_music_get_volume();
        music_tempo = snd_music_get_tempo();
        snd_music_fade_out(MUSIC_FADE_TIME);
    }
    saved_world_active = g_world_active;
    g_world_active = 0;
    was_flag_set = quest_flag_test(0x26);
    clock_state_push(0);
    g_dialogue_done = 0;
    g_dialogue_picture_base = 0;
    g_dialogue_voice_base = 0;
    g_dialogue_menu_active = 0;
    g_dialogue_local_flags = 0;
    g_dialogue_abort = 0;
    g_dialogue_in_call = 0;
    g_cursor_busy = 1;
    saved_screen = g_ui_screen;
    g_ui_screen = 2;
    gfx_set_clip(0, 0, 0x18f, 0x13f);
    g_cursor_busy = 0;
    g_move_panel_active = 0;
    g_view_zone_active = 0;
    for (k = 0; k < DIALOGUE_TIMERS; k++) g_dialogue_timers[k].script = -1;
    for (k = 0; k < TEXT_REMAP_HIGHLIGHT; k++) dlgs->text_remap[k] = k;
    for (k = 0; k < 256 - (TEXT_REMAP_HIGHLIGHT + 1); k++) dlgs->text_remap[TEXT_REMAP_HIGHLIGHT + 1 + k] = k + TEXT_REMAP_HIGHLIGHT + 1;
    for (k = 0; k < DIALOGUE_ANSWER_SLOTS; k++) g_dialogue_answers[k].text_id = ANSWER_EMPTY;
    dlgs->text_remap[TEXT_REMAP_HIGHLIGHT] = 0x45;
    g_dialogue_id = encounter;
    dialogue_load_script(encounter);
    gfx_set_draw_page(g_draw_page);
    gfx_draw_resource_picture(0, 0, gd->res_base_dialogue, 9);
    gfx_draw_resource_picture(0xc8, 0, gd->res_base_dialogue + 1, 9);
    dialogue_draw_party_panel();
    dialogue_play();
    if (encounter == 0x1f && quest_flag_test(0x3f)) g->level_map[gd->level_header.width * 0x71 + 0x49] &= ~0x3f;   /* struct map_cell .wall = 0 */
    if (encounter == 0x14 && !was_flag_set && quest_flag_test(0x26) == 1) {
        gw->party_x = POS_CENTRE_OF(0x3c);
        gw->party_y = POS_CENTRE_OF(4);
        gvr->party_facing = 0xb4;
        music_group = -1;
        level_enter(6);
    }
    if (encounter == 0x12 && !quest_flag_test(0x2f)) g_pending_story_event = 0x16;
    if (encounter == 0x20 && quest_flag_test(0x4e) == 1) {
        quest_flag_clear(0x4e);
        if (quest_flag_test(0x4f) == 1) g_pending_story_event = 0x4b;
    }
    if (encounter != 0x1c && music_group != -1 && music_song != -1) {
        snd_music_fade_out(MUSIC_FADE_TIME);
        snd_music_wait_fade();
        snd_music_set_volume(music_volume);
        snd_music_set_tempo(music_tempo);
        snd_music_play_fade(music_group, music_song, MUSIC_FADE_TIME);
    }
    if (encounter == 0x25 && party_find_npc("IRMGARDE") != -1) g_pending_story_event = 0x69;
    view_redraw_screen();
    ui_click_flush();
    g_world_active = saved_world_active;
    g_ui_screen = saved_screen;
    clock_state_pop();
}

#undef POS_CENTRE_OF

/* Initialised data of the module. */
P32T(char) g_drop_member_prompt = P32_INIT("You need to drop one of your party members.  Who will it be?");
unsigned char g_dialogue_in_call = 0;
int g_dialogue_member_greyed[4] = { 0 };
int g_dialogue_script_base = 0;
int g_dialogue_local_flags = 0;
int g_dialogue_id = 0;
struct dialogue_answer g_dialogue_answers[4] = { 0 };
int g_dialogue_answer_count = 0;
int g_dialogue_pc = 0;
int g_dialogue_picture_base = 0;
int g_dialogue_text_base = 0;
int g_dialogue_voice_base = 0;
int g_dialogue_speaker = 0;
unsigned char g_dialogue_done = 0;
unsigned char g_dialogue_abort = 0;
unsigned char g_dialogue_menu_active = 0;
struct named_npc g_named_npc_table[10] = {
    P32_INIT("GLORIANNA"), 0x181, 0x43,
    P32_INIT("VELIKA"), 0x231, 0x9e,
    P32_INIT("MISCHA"), 0x171, 0x3d,
    P32_INIT("VUKO"), 0x18b, 0x48,
    P32_INIT("TATIAN"), 0x136, 0x22,
    P32_INIT("IRMGARDE"), 0x198, 0x4f,
    P32_INIT("ANSHELM"), 0x1a2, 0x54,
    P32_INIT("RYSZARD"), 0x23c, 0xa3,
    P32_INIT("VLADISLAV"), 0x20f, 0,
    P32_INIT("FHALKEN"), 0x148, 0x2b
};
/* @modular CODE2 */
/* script_dialogue_op: the rule part of the dialogue script interpreter (lane 4.U3; script_step above reads the opcode
   `op` and calls it).  Performs the operations that change only the dialogue and game state, reading their operands
   at the program counter: the text, picture and voice bases, the answer slots (text ids and targets), the jumps on a
   party item, on all fifteen pieces of item 0x75, on a quest flag or a local flag, the quest and local flags, the
   timers, the floor drop at the party position, the monster hiding (B510), the stop codes.  Returns STEP_CONTINUE or
   the stop code, or SCRIPT_OP_UI when the operation is the caller's (nothing done, the program counter unchanged).
   Draws, plays, asks and waits for nothing.  Made in phase 4: no original, no row in the symbol database. */
#define NEXT_WORD() (script_words[g_dialogue_pc++])
int script_dialogue_op(int op)
{
    int count, k, word;
    switch (op) {
    case OP_END: return STEP_END;
    case OP_SET_TEXT_BASE: g_dialogue_text_base = NEXT_WORD(); break;
    case OP_SET_PICTURE_BASE: g_dialogue_picture_base = NEXT_WORD(); break;
    case OP_SET_VOICE_BASE: g_dialogue_voice_base = NEXT_WORD(); break;
    case OP_SET_ANSWER_TEXTS:
        g_dialogue_answer_count = NEXT_WORD();
        for (k = 0; k < g_dialogue_answer_count; k++) g_dialogue_answers[k].text_id = NEXT_WORD();
        break;
    case OP_SET_ANSWER_TARGETS:
        count = NEXT_WORD();
        for (k = 0; k < count; k++) g_dialogue_answers[k].script_pc = NEXT_WORD();
        break;
    case OP_RETURN: return STEP_RETURN;
    case OP_SET_ANSWER_TARGET:
        word = NEXT_WORD();
        g_dialogue_answers[NEXT_WORD()].script_pc = word;
        break;
    case OP_DROP_ITEM: floor_item_drop(0x80, NEXT_WORD(), 0, gw->party_x, gw->party_y, 1, 0); break;
    case OP_HIDE_MONSTERS: dialogue_hide_monsters(); break;
    case OP_MENU: return STEP_MENU;
    case OP_IF_HAS_ITEM:
        if (script_words[g_dialogue_pc] == 0xffff) {
            g_dialogue_pc++;
            if (party_has_all_item_pieces()) g_dialogue_pc = script_words[g_dialogue_pc];
            else g_dialogue_pc++;
            break;
        }
        if (party_has_item(NEXT_WORD())) g_dialogue_pc = script_words[g_dialogue_pc];
        else g_dialogue_pc++;
        break;
    case OP_JUMP: g_dialogue_pc = script_words[g_dialogue_pc]; break;
    case OP_IF_FLAG:
        if (quest_flag_test(NEXT_WORD())) g_dialogue_pc = script_words[g_dialogue_pc];
        else g_dialogue_pc++;
        break;
    case OP_IF_NOT_FLAG:
        if (!quest_flag_test(NEXT_WORD())) g_dialogue_pc = script_words[g_dialogue_pc];
        else g_dialogue_pc++;
        break;
    case OP_IF_LOCAL:
        if (g_dialogue_local_flags & 1 << NEXT_WORD()) g_dialogue_pc = script_words[g_dialogue_pc];
        else g_dialogue_pc++;
        break;
    case OP_IF_NOT_LOCAL:
        if (!(g_dialogue_local_flags & 1 << NEXT_WORD())) g_dialogue_pc = script_words[g_dialogue_pc];
        else g_dialogue_pc++;
        break;
    case OP_SET_FLAG: quest_flag_set(NEXT_WORD()); break;
    case OP_CLEAR_FLAG: quest_flag_clear(NEXT_WORD()); break;
    case OP_TOGGLE_FLAG: quest_flag_toggle(NEXT_WORD()); break;
    case OP_SET_LOCAL: g_dialogue_local_flags |= 1 << NEXT_WORD(); break;
    case OP_CLEAR_LOCAL: g_dialogue_local_flags &= ~(1 << NEXT_WORD()); break;
    case OP_TOGGLE_LOCAL: g_dialogue_local_flags ^= 1 << NEXT_WORD(); break;
    case OP_START_TIMER:
        k = NEXT_WORD();
        g_dialogue_timers[k].script = NEXT_WORD();
        g_dialogue_timers[k].period = NEXT_WORD();
        g_dialogue_timers[k].due = clock_ticks() + g_dialogue_timers[k].period;
        if (g_dialogue_timers[k].script == 0xffff) g_dialogue_timers[k].script = -1;
        break;
    case OP_FINISH: g_dialogue_done = 1; break;
    default: return SCRIPT_OP_UI;
    }
    return STEP_CONTINUE;
}
#undef NEXT_WORD

/* party_npc_join_free_slot: the NPC of the next script word joins in the first empty party slot (lane 4.U3, the rule
   part of party_npc_join).  Returns 0 (nothing done) when the party is full. */
int party_npc_join_free_slot(void)
{
    int slot;
    for (slot = 0; slot < PARTY_SIZE; slot++) {
        if (g->party[slot].status & MEMBER_GONE) {
            party_load_npc_template(slot);
            return 1;
        }
    }
    return 0;
}

/* party_npc_replace: the NPC of the next script word takes party slot `replaced`, chosen by the player (lane 4.U3, the
   rule part of party_npc_join): the member's magic is dispelled, the template loaded, the handed-over items given. */
void party_npc_replace(int replaced)
{
    spell_dispel_magic(replaced);
    party_load_npc_template(replaced);
    party_receive_handed_items(replaced);
}
