#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
short g_handover_items[22];
int g_handover_ident_bits;
struct TM g_dialogue_timers[5];
int g_piece_count;
unsigned char g_dialogue_script[4096];
unsigned char g_dialogue_answer_text[1024];
/* BSS end */
#include "codes.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2text.h"
#include "c2world.h"

#define DIALOGUE_ANSWER_SLOTS   4
#define ANSWER_TEXT_SIZE        0x100   /* bytes of one expanded answer text */
#define ANSWER_EMPTY            0xffff  /* text id of an unused answer slot */
#define VOICE_NONE              0xffff  /* no voice sample for this line */
#define DIALOGUE_TIMERS         5
#define MUSIC_FADE_TIME         0x9c4
#define FIXTURE_RECORD_SIZE     0x16

#define STEP_CONTINUE   0       /* script_step results: */
#define STEP_RETURN     1       /* end of a called script (op 7) */
#define STEP_MENU       2       /* show the answer menu (op 14) */
#define STEP_END        3       /* end of the dialogue (op 27, op 36, abort flag) */

/* Dialogues: the interpreter for the conversation scripts of the game, the answer menu, the NPC companions that join and
   leave the party, and the word-wrapped text output the dialogues use.
   Main entry points: dialogue_start_encounter (run dialogue n, from the story and from the world), dialogue_play,
   script_step (one script instruction), gfx_draw_text_wrapped.

   A dialogue script is an array of 16-bit words (g_dialogue_script, loaded by dialogue_load_script), g_dialogue_pc is
   the index of the next word.  Instructions are an opcode word followed by operands (OP_* below); script_step returns
   STEP_CONTINUE after an ordinary instruction and a stop code (STEP_RETURN, STEP_MENU, STEP_END) otherwise.  The four
   answer slots g_dialogue_answers hold, per answer, the text id and the script position to continue at. */
extern unsigned char g_container_types;
/* view of the member "slot list pointer" (+5) of the first record of g_container_types */
#define g_container_type0_slots_p (*(short * *)((char *)&g_container_types + 0x5))
/* dialogue_load_script: load dialogue script `script` of the dialogue resource file: a word count followed by that many
   words, into g_dialogue_script; the program counter is set to 0. */
extern int res_group_file(int); extern void pf_file_seek_entry(int, int); extern int pf_file_read(void *, unsigned, int);
extern int g_res_base_dialogue, g_dialogue_script_base, g_dialogue_pc; extern unsigned char g_dialogue_script[4096];
void dialogue_load_script(int script)
{
    int word_count, handle;
    handle = res_group_file(9);
    word_count = 0;
    pf_file_seek_entry(g_res_base_dialogue + script + g_dialogue_script_base, handle);
    pf_file_read(&word_count, 2, handle);
    pf_file_read(g_dialogue_script, word_count * 2, handle);
    g_dialogue_pc = 0;
}

/* gfx_draw_text_wrapped: print `text` word-wrapped to max_width in `font`, one line after the other.  x is advanced by
   line_step per line, y stays; with centred == 1 each line is
   centred in the 0x140 wide screen instead.  The text is cut in place (a 0 is written at each line end and restored).
   A byte 1 in the text ends a line like a 0 ends the text.  Returns the number of lines printed. */
extern void text_draw_centred(int, int, int, char *, int), text_draw_at(int, int, char *, int); extern int text_char_width(char, int);
int gfx_draw_text_wrapped(int centred, int x, int y, int line_step, int max_width, char *text, int font)
{
    int lines, space_width, line_width, word_width;
    volatile int line_done; /* STANDIN: volatile only reproduces the original code generation: it keeps line_done a memory variable so that its dead reset and its frame slot stay as in the original */
    char *line_end, *scan, saved_char;
    lines = 0; line_done = 0; space_width = 0;
    if (*text) {
        line_end = text;
        for (;;) {
            if (line_done) {
                saved_char = *line_end;
                *line_end = 0;
                if (centred == 1) text_draw_centred(x, 0, 0x140, text, font);
                else text_draw_at(x, y, text, font);
                lines++;
                if (saved_char == 0) break;
                x += line_step;
                line_done = 0;
                space_width = 0;
                *line_end = saved_char;
                text = line_end + 1;
                while (*text == ' ') text++;
            }
            line_width = word_width = 0;
            scan = text;
            for (;;) {
                line_width += word_width;
                line_end = scan;
                word_width = space_width;
                while (*scan != ' ' && *scan != 0 && *scan != 1) word_width += text_char_width(*scan++, font);
                if (line_width + word_width > max_width) {
                    line_end--;
                    break;
                }
                if (*scan == 0 || *scan == 1) {
                    line_end = scan;
                    break;
                }
                space_width = text_char_width(' ', font);
                scan++;
            }
            line_done = 1;
        }
    }
    return lines;
}

extern void text_draw_centred(int, int, int, char *, int), text_draw_at(int, int, char *, int); extern int text_char_width(char, int);

void *memset(void *, int, unsigned);
#include "chars.h"
#define g_member0_flags (g_party[0].status)

/* dialogue_expand_alternatives: copy the text src to dst (size bytes, cleared first) and resolve the groups [plural|singular]:
   with several living members (not dead, not gone) the first alternative is kept, with exactly one the second. */
void dialogue_expand_alternatives(unsigned char *src, unsigned char *dst, int size)
{
    int i; int alive; unsigned char *scan;
    memset(dst, 0, size);
    alive = 0;
    for (i = 0;PARTY_SIZE > i; i += 1) if (!(*(unsigned short *)((char *)&g_member0_flags + i * MEMBER_SIZE) & (MEMBER_DEAD | MEMBER_GONE))) alive++;
    while (*src) {
        if (*src == '[') {
            src += 1;
            if (alive == 1) {
                while (*src++ != '|') ;
                while (*src != ']') *dst++ = *src++;
                src++;
            } else {
                while (*src != '|') *dst++ = *src++;
                scan = 1 + src;
                while (*scan != ']') scan++;
                src = scan + 1;
            }
        } else *dst++ = *src++;
    }
}

extern void dialogue_expand_alternatives(unsigned char *s, unsigned char *d, int n);
/* dialogue_load_answers: expand the text of each used answer slot into g_dialogue_answer_text (one ANSWER_TEXT_SIZE
   buffer per slot, [a|b] groups resolved) and count the used slots in g_dialogue_answer_count. */
/* One answer slot: string id of the answer text (ANSWER_EMPTY: unused) and the script position that runs when it is chosen. */
struct dialogue_answer { unsigned short text_id, script_pc; };
extern void res_string_get(void *, int); 
extern int g_dialogue_answer_count, g_dialogue_text_base; extern struct dialogue_answer g_dialogue_answers[4]; extern unsigned char g_text_buf[], g_dialogue_answer_text[1024];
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

extern int gfx_draw_text_wrapped(int mode, int x, int y, int step, int w, char *str, int f);
/* dialogue_draw_answers: draw the answer panel: the frame picture and the numbered answer texts.  Answer `sel` is drawn in
   the highlight colour (the remap table g_dialogue_text_remap is passed as the text colour); the others only when `all`
   is nonzero.  sel == -1 (no answer selected) also redraws the speech box picture. */extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), text_set_colour(int), text_draw_at(int, int, char *, int), text_draw_char(int, int); extern char *str_int_to_dec(int);
extern int g_draw_page, g_res_base_dialogue; extern struct dialogue_answer g_dialogue_answers[4]; extern char g_dialogue_text_remap[]; extern unsigned char g_dialogue_answer_text[1024];
void dialogue_draw_answers(int sel, int all)
{
    int k;
    gfx_set_draw_page(g_draw_page);
    if (sel == -1) gfx_draw_resource_picture(0x1e, 0xac, g_res_base_dialogue + 3, 9);
    gfx_draw_resource_picture(0xdc, 0, g_res_base_dialogue + 2, 9);
    for (k = 0; k < DIALOGUE_ANSWER_SLOTS; k++) {
        if (g_dialogue_answers[k].text_id != ANSWER_EMPTY) {
            if (k == sel) text_set_colour((int)g_dialogue_text_remap);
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

#define script_words ((unsigned short *)g_dialogue_script)
#define party_bytes ((unsigned char *)&g_party)
/* dialogue_select_variant: evaluate a condition list at the program counter against the speaking member
   (g_dialogue_speaker).  The list is made of pairs (condition, text id) and ends with the condition 0x21 and the default
   text id; the first pair whose condition holds gives the result, otherwise the default.  The program counter is left
   behind the list.  Conditions: 0-5 alignment LG, NG, CG, LN, TN, CN; 6/7 charisma above 16 / below 10; 8/9 strength;
   10/11 intelligence; 12/13 dexterity; 14/15 constitution; 16/17 wisdom; 0x12-0x17 race human, elf, half-elf, dwarf,
   gnome, halfling; 0x18 demihuman (elf, dwarf, gnome or halfling); 0x19 fighter; 0x1a ranger; 0x1b paladin; 0x1c mage;
   0x1d cleric; 0x1e thief (in any class slot); 0x1f male; 0x20 female.
   NOTE (original behaviour): condition 0x12 is tested twice. */

int dialogue_select_variant(void)
{
    int found, target, one; /* STANDIN: one = the constant 1 through a local (see below) */
    unsigned short *entry;
    unsigned char *rec;
    one = 1; /* STANDIN: copy-propagated back to an immediate; the loop CONST_TEMP for 1 is then created after those for 2 and 4 (pass-2 pre-sort position 3 instead of 1), so 2 wins the 322-savings tie for EBP; 2 has no MOV use, EBP stays untouched and found = 1 stays mov ecx,1 as in the original */
    rec = party_bytes + g_dialogue_speaker * MEMBER_SIZE;
    found = 0;
    for (entry = &script_words[g_dialogue_pc];; entry += 2, g_dialogue_pc += 2) {
        if (*entry == 0x21) break;
        if (*entry == 0 && rec[0x1a] == ALIGN_LG) goto hit;
        if (*entry == 1 && rec[0x1a] == ALIGN_NG) goto hit;
        if (*entry == 2 && rec[0x1a] == ALIGN_CG) goto hit;
        if (*entry == 3 && rec[0x1a] == ALIGN_LN) goto hit;
        if (*entry == 4 && rec[0x1a] == ALIGN_TN) goto hit;
        if (*entry == 5 && rec[0x1a] == ALIGN_CN) goto hit;
        if (*entry == 6 && rec[0x3d] > 0x10) goto hit;
        if (*entry == 7 && rec[0x3d] < 10) goto hit;
        if (*entry == 8 && rec[0x33] > 0x10) goto hit;
        if (*entry == 9 && rec[0x33] < 10) goto hit;
        if (*entry == 0xa && rec[0x39] > 0x10) goto hit;
        if (*entry == 0xb && rec[0x39] < 10) goto hit;
        if (*entry == 0xc && rec[0x35] > 0x10) goto hit;
        if (*entry == 0xd && rec[0x35] < 10) goto hit;
        if (*entry == 0xe && rec[0x37] > 0x10) goto hit;
        if (*entry == 0xf && rec[0x37] < 10) goto hit;
        if (*entry == 0x10 && rec[0x3b] > 0x10) goto hit;
        if (*entry == 0x11 && rec[0x3b] < 10) goto hit;
        if (*entry == 0x12 && rec[0x14] == RACE_HUMAN) goto hit;
        if (*entry == 0x13 && rec[0x14] == RACE_ELF) goto hit;
        if (*entry == 0x14 && rec[0x14] == RACE_HALF_ELF) goto hit;
        if (*entry == 0x15 && rec[0x14] == RACE_DWARF) goto hit;
        if (*entry == 0x16 && rec[0x14] == RACE_GNOME) goto hit;
        if (*entry == 0x17 && rec[0x14] == RACE_HALFLING) goto hit;
        if (*entry == 0x12 && rec[0x14] == RACE_HUMAN) goto hit;
        if (*entry == 0x18 && (rec[0x14] == RACE_ELF || rec[0x14] == RACE_DWARF || rec[0x14] == RACE_GNOME || rec[0x14] == RACE_HALFLING)) goto hit;
        if (*entry == 0x19 && (rec[0x15] == CLASS_FIGHTER || rec[0x16] == CLASS_FIGHTER || rec[0x17] == CLASS_FIGHTER)) goto hit;
        if (*entry == 0x1a && ((signed char)rec[0x15] == CLASS_RANGER || (signed char)rec[0x16] == CLASS_RANGER || (signed char)rec[0x17] == CLASS_RANGER)) goto hit;
        if (*entry == 0x1b && ((signed char)rec[0x15] == CLASS_PALADIN || (signed char)rec[0x16] == CLASS_PALADIN || (signed char)rec[0x17] == CLASS_PALADIN)) goto hit;
        if (*entry == 0x1c && ((signed char)rec[0x15] == CLASS_MAGE || (signed char)rec[0x16] == CLASS_MAGE || (signed char)rec[0x17] == CLASS_MAGE)) goto hit;
        if (*entry == 0x1d && ((signed char)rec[0x15] == CLASS_CLERIC || (signed char)rec[0x16] == CLASS_CLERIC || (signed char)rec[0x17] == CLASS_CLERIC)) goto hit;
        if (*entry == 0x1e && ((signed char)rec[0x15] == CLASS_THIEF || (signed char)rec[0x16] == CLASS_THIEF || (signed char)rec[0x17] == CLASS_THIEF)) goto hit;
        if (*entry == 0x1f && rec[0x13] == SEX_MALE) goto hit;
        if (*entry == 0x20 && rec[0x13] == SEX_FEMALE) goto hit;
        continue;
    hit:
        if (!found) {
            found = one; /* STANDIN: found = 1 written through one (code: mov ecx,1) */
            target = entry[1];
        }
    }
    if (!found) target = entry[1];
    g_dialogue_pc += 2;
    return target;
}

#undef script_words
#undef party_bytes
/* snd_play_voice: play voice sample `sample` (sound resource type 10), then switch the sound resource type back to 6. */
extern void snd_sfx_set_res_type(int); extern void snd_sfx_play(int);
void snd_play_voice(int sample) { snd_sfx_set_res_type(10); snd_sfx_play(sample); snd_sfx_set_res_type(6); }

extern int gfx_draw_text_wrapped(int mode, int x, int y, int step, int w, char *str, int f);
/* dialogue_say_line: script op 2: the next script word is the voice sample number, then select the text variant for the
   speaker (dialogue_select_variant), draw it in the speech box and wait for a click.  With sound on, the voice sample is
   played and the wait ends with the click or the sample; in dialogue 9 sample 2 and in dialogue 0x17 sample 0 are followed
   by a scripted reply sample. */
#include "snd.h"
#define res_string_get ((void (*)(unsigned char *, int))res_string_get)   /* STANDIN: cast view of the prototype (unsigned char *) that reproduces the original call code */
extern int mouse_poll_buttons(void); extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), gfx_page_copy_region(int, int, int, int, int);
#define g_dialogue_script_word_m1 ((unsigned short *)((char *)&g_dialogue_script - 2)) /* STANDIN: view, g_dialogue_script - 2 (element -1 of the table: the code indexes from 1) */
extern int g_dialogue_pc, g_res_base_dialogue, g_dialogue_text_base, g_draw_page, g_snd_base_dialogue, g_dialogue_voice_base, g_dialogue_id;  extern unsigned char g_text_buf[], g_opt_sound;
void dialogue_say_line(void)
{
    int next_pc, text, sample; unsigned short voice, reply;
    next_pc = g_dialogue_pc + 1;
    voice = g_dialogue_script_word_m1[next_pc];
    g_dialogue_pc = next_pc;
    text = dialogue_select_variant();
    gfx_set_draw_page(g_draw_page);
    gfx_draw_resource_picture(0x1e, 0xac, g_res_base_dialogue + 3, 9);
    res_string_get(g_text_buf, text + g_dialogue_text_base);
    gfx_draw_text_wrapped(0, 0x20, 0xaf, 0xc, 0x7b, g_text_buf, 1);
    if (voice != VOICE_NONE && g_opt_sound != 0 && g_snd_sfx_ready != 0) {
        sample = g_snd_base_dialogue + g_dialogue_voice_base + voice;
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
            sample = g_snd_base_dialogue + g_dialogue_voice_base + reply;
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
}

#undef res_string_get
/* party_load_npc_template: script op 5/helper: copy the NPC template (number = next script word) of g_npc_member_templates
   into party slot `who`, clear its run-time part, recompute thac0, set the caster bits and spell books (paladin, mage,
   clerics get their books; a mage starts with item 0xa6 in the first slot) and mark it as an NPC companion (MEMBER_GUEST). */
void *memmove(void *, const void *, unsigned); void *memset(void *, int, unsigned);
extern int advance_thac0(int); extern void spellbook_init_paladin(int, int), spellbook_init_cleric(int, int);

#include "records.h"
#define script_words ((unsigned short *)g_dialogue_script)
#define party_records ((struct party_member *)&g_party)
extern struct party_member g_npc_member_templates[];
void party_load_npc_template(int who)
{
    int template = script_words[g_dialogue_pc++];
    memmove(&party_records[who], (void *)(template * MEMBER_SIZE + (int)g_npc_member_templates), sizeof(struct party_member));
    memset((char *)party_records[who].hand_cooldown, 0, (char *)&party_records[who + 1] - (char *)party_records[who].hand_cooldown);
    party_records[who].thac0 = advance_thac0(who);
    party_records[who].caster = 0;
    if (party_records[who].cls[0] == CLASS_PALADIN) {
        party_records[who].caster |= CASTER_PALADIN;
        spellbook_init_paladin(who, party_records[who].level[0]);
    }
    if (party_records[who].cls[0] == CLASS_MAGE || party_records[who].cls[1] == CLASS_MAGE || party_records[who].cls[2] == CLASS_MAGE) {
        party_records[who].inv[0] = 0xa6;
        party_records[who].caster |= CASTER_MAGE;
    }
    if (party_records[who].cls[0] == CLASS_CLERIC) {
        party_records[who].caster |= CASTER_PRIEST;
        spellbook_init_cleric(who, party_records[who].level[0]);
    }
    if (party_records[who].cls[1] == CLASS_CLERIC) {
        party_records[who].caster |= CASTER_PRIEST;
        spellbook_init_cleric(who, party_records[who].level[1]);
    }
    if (party_records[who].cls[2] == CLASS_CLERIC) {
        party_records[who].caster |= CASTER_PRIEST;
        spellbook_init_cleric(who, party_records[who].level[2]);
    }
    party_records[who].status |= MEMBER_GUEST;
}

#undef script_words
#undef party_records
/* party_find_npc: index of the party slot holding the NPC companion (MEMBER_GUEST) called `name`, -1 if there is none. */
#include "records.h"
#define party_records ((struct party_member *)&g_party)
int strcmp(const char *, const char *);

int party_find_npc(const char *name)
{
    int i;
    for (i = 0; i < PARTY_SIZE; i++) {
        if (strcmp(party_records[i].name, name) == 0 && (party_records[i].status & MEMBER_GUEST)) return i;
    }
    return -1;
}

#undef party_records
#define party_bytes ((char *)&g_party)
/* npc_leave_farewell: party slot `slot` leaves the party: if it is one of the ten named NPCs, a living one says its
   farewell line (voice and string from g_named_npc_table), the NPC's "in the party" quest flag (4 + n) is cleared, a dead
   one sets its "died" flag (0xf + n), and some NPCs set a further story flag. */
int strcmp(const char *, const char *);
struct named_npc { char *name; int say_string, voice; };
extern struct named_npc g_named_npc_table[10];

void npc_leave_farewell(int slot)
{
    int npc;
    for (npc = 0; npc < 10; npc++) {
        if (strcmp(g_named_npc_table[npc].name, party_bytes + slot * MEMBER_SIZE) == 0) {
            if (!(*(unsigned short *)(party_bytes + slot * MEMBER_SIZE + 0x10) & MEMBER_DEAD)) {
                g_speech_voice = g_named_npc_table[npc].voice;
                hud_party_say(slot, g_named_npc_table[npc].say_string);
            }
            quest_flag_clear(npc + 4);
            if (*(unsigned short *)(party_bytes + slot * MEMBER_SIZE + 0x10) & MEMBER_DEAD) quest_flag_set(npc + 0xf);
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

#undef party_bytes
/* npc_store_template: write party slot `slot` back into the NPC template of the same name (the saved record keeps no items). */
#include "chars.h"
#define g_npc_member_templates ((char *)g_npc_member_templates)   /* STANDIN: byte view of the template table */
int strcmp(const char *, const char *); void *memmove(void *, const void *, unsigned); void *memset(void *, int, unsigned);

void npc_store_template(int slot)
{
    int k; char *template = g_npc_member_templates;
    for (k = 0; k < 10; k++, template += MEMBER_SIZE) {
        if (strcmp(template, CHAR_REC(slot)) == 0) {
            memmove(template, CHAR_REC(slot), MEMBER_SIZE);
            memset(template + 0x40, -1, INV_SLOTS * 2);
            return;
        }
    }
}

#undef g_npc_member_templates
/* party_drop_pack: drop every item of party slot `slot` (all inventory slots except item 0xa6) at the party position. */
#include "chars.h"
extern unsigned char party_slot_identified(int, int); extern void floor_item_drop(int, int, int, int, int, int, int);
extern int g_party_x, g_party_y;
#define MEMBER_ITEM(i,k) (*(short *)(CHAR_REC(i) + 0x40 + (k) * 2))
void party_drop_pack(int slot)
{
    int k;
    for (k = 0; k < INV_SLOTS; k++) {
        if (MEMBER_ITEM(slot,k) != -1 && MEMBER_ITEM(slot,k) != 0xa6)
            floor_item_drop(0x80, MEMBER_ITEM(slot,k), party_slot_identified(slot, k), g_party_x, g_party_y, 1, 0);
    }
}

#undef MEMBER_ITEM
extern int gfx_draw_text_wrapped(int mode, int x, int y, int step, int w, char *str, int f);
extern int party_find_npc(const char *name);
/* dialogue_choose_member_to_drop: the party is full and an NPC wants to join: show the party panel with the members that
   cannot be replaced greyed out and let the player click one.  Only NPC companions (MEMBER_GUEST) and dead members can be
   chosen; possessed members cannot, nor IRMGARDE in dialogue 0x1c.  The chosen member's items and identified bits are
   copied to the hand-over buffer (g_handover_items), a companion leaves with its farewell and its record is stored back in
   its template.  Returns the party slot. */
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);

extern void gfx_page_show_back(void), gfx_page_show(int);
extern char *g_drop_member_prompt; extern int g_dialogue_member_greyed[], g_dialogue_id, g_draw_page, g_handover_ident_bits;
#include "records.h"
#define party_bytes ((char *)&g_party)
extern struct mouse_state g_mouse; extern short g_handover_items[22];
#define MEMBER_STATUS(k) (*(unsigned short *)(party_bytes + (k) * MEMBER_SIZE + 0x10))
int dialogue_choose_member_to_drop(void)
{
    int k, mouse_x, irmgarde, mouse_y, portrait_top, chosen, picked;
    irmgarde = party_find_npc("IRMGARDE");
    picked = 0;
    memset(g_dialogue_member_greyed, 0, 0x10);
    for (k = 0; k < PARTY_SIZE; ++k) {
        if (MEMBER_STATUS(k) & (MEMBER_POSSESSED | MEMBER_STATE_0040)) g_dialogue_member_greyed[k] = 1;
        else if (!(MEMBER_STATUS(k) & MEMBER_GUEST) && !(MEMBER_STATUS(k) & MEMBER_DEAD)) g_dialogue_member_greyed[k] = 1;
        if (g_dialogue_id == 0x1c && k == irmgarde) g_dialogue_member_greyed[k] = 1;
    }
    gfx_page_show_back();
    ui_draw_stone_frame(g_draw_page, 0xf, 0x40, 0x32, 0xc0);
    gfx_draw_text_wrapped(0, 0x14, 0x46, 0x12, 0xb4, g_drop_member_prompt, 1);
    dialogue_draw_party_panel();
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    while (!picked) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        if (g_mouse.buttons & 2) continue;
        mouse_x = g_mouse.x;
        mouse_y = g_mouse.y;
        for (k = 0; k < PARTY_SIZE; k = k + 1) {
            portrait_top = k * 0x50 + 0xd;
            if (mouse_x >= 0x136 &&mouse_x < 0x166 && mouse_y >= portrait_top && mouse_y < portrait_top + 0x20 && !g_dialogue_member_greyed[k]) {
                picked = 1;
                chosen = k;
                break;
            }
        }
    }
    memmove(g_handover_items, party_bytes + chosen * MEMBER_SIZE + 0x40, 0x2a);
    g_handover_ident_bits = *(int *)(party_bytes + chosen * MEMBER_SIZE + 0x12b);
    if (MEMBER_STATUS(chosen) & MEMBER_GUEST) {
        npc_leave_farewell(chosen);
        npc_store_template(chosen);
    }
    gfx_page_show(g_draw_page);
    g_draw_page = g_draw_page ^ 1;
    gfx_page_show_back();
    ui_click_flush();
    memset(g_dialogue_member_greyed, 0, 0x10);
    return chosen;
}

#undef party_bytes
#undef MEMBER_STATUS
/* party_receive_handed_items: give the items of the hand-over buffer (g_handover_items, identified bits in
   g_handover_ident_bits) to party slot `member`: the first PACK_SLOTS go into free pack slots, or are dropped at the party
   position when the pack is full; the remaining slots (equipment of the replaced member) are always dropped.  Item 0xa6 is not handed over. */

#define g_member0_inv (*(char (*)[])((char *)&g_party + 64)) /* STANDIN: view, g_party + 0x40 */
extern short g_handover_items[22]; extern int g_handover_ident_bits, g_party_x, g_party_y; 
void party_receive_handed_items(int member)
{
    int k, j;
    for (k = 0; k < PACK_SLOTS; k++) {
        if (g_handover_items[k] == -1 || g_handover_items[k] == 0xa6) continue;
        for (j = 0; j < PACK_SLOTS; j++) {
            if (*(short *)(g_member0_inv + member * MEMBER_SIZE + j * 2) == -1) {
                *(short *)(g_member0_inv + member * MEMBER_SIZE + j * 2) = g_handover_items[k];
                party_set_slot_identified(member, j, (g_handover_ident_bits & 1 << k) >> k);
                break;
            }
        }
        if (j == PACK_SLOTS) floor_item_drop(0x80, g_handover_items[k], (g_handover_ident_bits & 1 << k) >> k, g_party_x, g_party_y, 1, 0);
    }
    for (k = PACK_SLOTS; k < INV_SLOTS; k++)
        if (g_handover_items[k] != -1) floor_item_drop(0x80, g_handover_items[k], (g_handover_ident_bits & 1 << k) >> k, g_party_x, g_party_y, 1, 0);
}

/* party_npc_join: script op 5: an NPC companion joins the party.  It takes the first empty party slot; if the party is
   full the player chooses a member to leave (dialogue_choose_member_to_drop), that member's magic is dispelled, the NPC
   template is loaded into its slot, the handed-over items are given to the NPC, and the spell panel is closed if it
   showed the replaced member. */
#include "chars.h"

 extern unsigned char g_spellpanel_open[], g_portrait_dirty[], g_portrait_dirty_1[]; extern int g_spellpanel_member[];
void party_npc_join(void)
{
    int slot, off, replaced, half;
    for (slot = 0, off = 0; off < PARTY_SIZE * MEMBER_SIZE; off += MEMBER_SIZE, slot++) {
        if (*(unsigned short *)((char *)&g_member0_flags + off) & MEMBER_GONE) { party_load_npc_template(slot); break; }
    }
    if (slot == PARTY_SIZE) {
        replaced = dialogue_choose_member_to_drop();
        spell_dispel_magic(replaced);
        party_load_npc_template(replaced);
        party_receive_handed_items(replaced);
        half = replaced / 2;
        if (g_spellpanel_open[half] && replaced == g_spellpanel_member[half]) {
            g_portrait_dirty[half * 2] = 1;
            g_spellpanel_open[half] = 0;
            g_portrait_dirty_1[half * 2] = 1;
        }
    }
}

/* party_give_item: script op 6: give the party item type `item`: onto the cursor if it is empty, else into the first free
   pack slot of a member in the party, else dropped at the party position.  Item 0x90 becomes 0x94; items 0x78 and 0x9b can
   be given only once (quest flags 0x58 / 0x59). */
#include "chars.h"
extern int quest_flag_test(int); extern void quest_flag_set(int), cursor_set_held_item(short, unsigned char), party_set_slot_identified(int, int, int), floor_item_drop(int, int, int, int, int, int, int);
extern short g_held_item;  extern int g_party_x, g_party_y;
#define PACK_ITEM(off, j) (*(short *)((char *)&g_member0_inv + (off) + (j) * 2))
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
    for (k = 0, off = 0; off < PARTY_SIZE * MEMBER_SIZE; off += MEMBER_SIZE, k++) {
        if (!(*(unsigned short *)((char *)&g_member0_flags + off) & MEMBER_GONE)) {
            for (j = 0; j < PACK_SLOTS; j++) {
                if (PACK_ITEM(off, j) == -1) {
                    PACK_ITEM(off, j) = item;
                    party_set_slot_identified(k, j, 0);
                    return;
                }
            }
        }
    }
    floor_item_drop(0x80, item, 0, g_party_x, g_party_y, 1, 0);
}

#undef PACK_ITEM
/* item_drop_at_party: drop an item of type `item` at the party position. */
extern void floor_item_drop(int, int, int, int, int, int, int); extern int g_party_x, g_party_y;
void item_drop_at_party(int item) { floor_item_drop(0x80, item, 0, g_party_x, g_party_y, 1, 0); }

#define script_words ((unsigned short *)g_dialogue_script)
/* dialogue_add_answer: script ops 19 / 26: read an answer (text id, script position) from the next two script words and
   put it into the first free answer slot (mode 0) or in front, shifting the others down (mode 1), then reload the texts. */void *memmove(void *, const void *, unsigned);

extern int g_dialogue_pc; extern struct dialogue_answer g_dialogue_answers[4]; 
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

#undef script_words
/* dialogue_remove_answer: script op 20: remove the answer whose text id is the next script word; the later slots move up,
   the last becomes empty, then the answer texts are reloaded. */void *memmove(void *, const void *, unsigned);

extern int g_dialogue_pc, g_dialogue_answer_count; extern struct dialogue_answer g_dialogue_answers[4]; 
void dialogue_remove_answer(void)
{
    int k, next_pc; unsigned removed_id;
    next_pc = g_dialogue_pc + 1;
    removed_id = g_dialogue_script_word_m1[next_pc];
    g_dialogue_pc = next_pc;
    for (k = 0; k < DIALOGUE_ANSWER_SLOTS; k++) {
        if (g_dialogue_answers[k].text_id == removed_id) {
            if (k != DIALOGUE_ANSWER_SLOTS - 1) memmove(&g_dialogue_answers[k], &g_dialogue_answers[k + 1], (DIALOGUE_ANSWER_SLOTS - 1 - k) * 4);
            g_dialogue_answers[DIALOGUE_ANSWER_SLOTS - 1].text_id = ANSWER_EMPTY;
            g_dialogue_answer_count--;
            break;
        }
    }
    dialogue_load_answers();
}

/* dialogue_hide_monsters: script op 22: the next script word is a monster type: every living monster of that type is
   removed from play (flag 2 = dead, hit points 0); 0xffff means all monsters of type 0x18.  Word 0x29 additionally
   revives (shows again) the monsters of type 0x2a.  The count B00075618_b1.n_monsters is a member of the level header
   so that it is reloaded for every test, as in the original. */
#include "world.h"
#define g_monster0_type (*(unsigned short *)((char *)&g_monsters + 14)) /* STANDIN: view, g_monsters + 0xe */
#define g_monster0_hp (*(unsigned short *)((char *)&g_monsters + 18)) /* STANDIN: view, g_monsters + 0x12 */
extern unsigned char g_monsters[];
#define g_monster_flags (*(int *)((char *)&g_monsters + 11)) /* STANDIN: view, g_monsters + 0xb */

#define MONSTER_FLAGS(i) (*(int *)((char *)&g_monster_flags + (i) * FIXTURE_RECORD_SIZE))
#define MONSTER_TYPE(i) (*(unsigned short *)((char *)&g_monster0_type + (i) * FIXTURE_RECORD_SIZE))
#define MONSTER_HP(i) (*(unsigned short *)((char *)&g_monster0_hp + (i) * FIXTURE_RECORD_SIZE))
void dialogue_hide_monsters(void)
{
    int k, next_pc; unsigned short type;
    next_pc = g_dialogue_pc + 1;
    type = g_dialogue_script_word_m1[next_pc];
    g_dialogue_pc = next_pc;
    for (k = 0; k < B00075618_b1.n_monsters; k++) {
        if (!(MONSTER_FLAGS(k) & 2)) {
            if (type == 0xffff) {
                if (MONSTER_TYPE(k) == 0x18) MONSTER_FLAGS(k) |= 2;
            } else if (type == MONSTER_TYPE(k)) {
                MONSTER_HP(k) = 0;
                MONSTER_FLAGS(k) |= 2;
            }
        }
    }
    if (type == 0x29) {
        for (k = 0; k < B00075618_b1.n_monsters; k++)
            if (!(MONSTER_FLAGS(k) & 2) && MONSTER_TYPE(k) == 0x2a) MONSTER_FLAGS(k) &= ~2;
    }
}

#undef MONSTER_FLAGS
#undef MONSTER_TYPE
#undef MONSTER_HP
/* dialogue_draw_frame_corners: draw the four corner pieces of the dialogue text box (script op 17 and dialogue_play). */
extern void gfx_draw_res(int, int, int, int, int); extern int g_res_base_dialogue;
void dialogue_draw_frame_corners(void)
{
    gfx_draw_res(0, 8, 0xc, g_res_base_dialogue + 5, 9);
    gfx_draw_res(1, 8, 0x74, g_res_base_dialogue + 5, 9);
    gfx_draw_res(2, 0xa6, 0xc, g_res_base_dialogue + 5, 9);
    gfx_draw_res(3, 0xa6, 0x74, g_res_base_dialogue + 5, 9);
}

/* item_count_in_container: add to g_piece_count the number of times item type `item` is `container` itself or is found in it,
   looking recursively into the containers inside it (the container type gives the slot list). */
#include "world.h"
extern int g_piece_count;   extern unsigned char g_container_types;
void item_count_in_container(short container, short item)
{
    int k, kind, off; short *slot;
    if (container == item) { g_piece_count++; return; }
    off = container * 0x41;
    if ((unsigned char)((char *)g_item_types)[off + 0x2f] == ITEM_CLASS_CONTAINER) {
        kind = (signed char)((char *)g_item_types)[off + 0x31];
        slot = *(short **)((char *)&g_container_type0_slots_p + kind * 10);
        for (k = 0; k < *((unsigned char *)&g_container_types + kind * 10); slot++, k++)
            if (*slot != -1) item_count_in_container(*slot, item);
    }
}

/* party_has_all_item_pieces: does the party hold all fifteen pieces of item type 0x75, counting the cursor item, every
   member's items and the contents of containers?  (item is an int local on purpose: converting it for the short parameter
   of item_count_in_container reproduces the original register use.) */
#include "chars.h"

extern int g_piece_count; extern short g_held_item; 
int party_has_all_item_pieces(void)
{
    int k, j; int item;
    item = 0x75;
    g_piece_count = 0;
    if (g_held_item != -1) {
        if (item_container_holds(g_held_item, item)) g_piece_count++;
    }
    for (k = 0; k < PARTY_SIZE; k++) {
        if (!(*(unsigned short *)((char *)&g_member0_flags + k * MEMBER_SIZE) & MEMBER_GONE)) {
            for (j = 0; j < INV_SLOTS; j++) {
                if (*(short *)((char *)g_member0_inv + k * MEMBER_SIZE + j * 2) != -1)
                    item_count_in_container(*(short *)((char *)g_member0_inv + k * MEMBER_SIZE + j * 2), item);
            }
        }
    }
    return g_piece_count == 0xf;
}

/* Opcodes of the dialogue script (the word at g_dialogue_pc; operands are the following words). */
#define OP_SET_ANSWER_TEXTS     0       /* count, count text ids: set the text id of answers 0.. */
#define OP_SET_ANSWER_TARGETS   1       /* count, count script positions: set the targets of answers 0.. */
#define OP_SAY_LINE             2       /* voice number; the text variant follows as a condition list */
#define OP_SET_ANSWER_TARGET    3       /* position, answer: set the script position of one answer */
#define OP_SET_ANSWER_TEXT      4       /* text id, answer: set the text id of one answer and reload the texts */
#define OP_NPC_JOIN             5
#define OP_GIVE_ITEM            6       /* item type */
#define OP_RETURN               7       /* stop code 1: end of a called script */
#define OP_IF_HAS_ITEM          8       /* item type (0xffff: all pieces of item 0x75), target: jump if the party has it */
#define OP_IF_FLAG              9       /* quest flag, target: jump if set */
#define OP_SET_FLAG             10      /* quest flag */
#define OP_CLEAR_FLAG           11
#define OP_TOGGLE_FLAG          12
#define OP_IF_NOT_FLAG          13      /* quest flag, target: jump if clear */
#define OP_MENU                 14      /* stop code 2: show the answer menu */
#define OP_START_TIMER          15      /* timer, script position, period */
#define OP_DRAW_PICTURE         16      /* picture, x, y */
#define OP_SHOW_FRAME           17      /* draw the box corners and show the page */
#define OP_CALL                 18      /* script position: run it as a subroutine until it returns */
#define OP_ADD_ANSWER           19
#define OP_REMOVE_ANSWER        20
#define OP_FINISH               21      /* leave the dialogue after the current menu action */
#define OP_HIDE_MONSTERS        22
#define OP_SET_PICTURE_BASE     23
#define OP_JUMP                 24      /* script position */
#define OP_SET_TEXT_BASE        25
#define OP_ADD_ANSWER_FIRST     26
#define OP_END                  27      /* stop code 3: end of the dialogue */
#define OP_PLAY_SOUND           28      /* sound number (3 and 0x88 are ignored) */
#define OP_PLAY_MUSIC           29      /* music group (not in dialogue 0x1a) */
#define OP_SET_LOCAL            30      /* local flag number */
#define OP_CLEAR_LOCAL          31
#define OP_TOGGLE_LOCAL         32
#define OP_IF_LOCAL             33      /* local flag, target: jump if set */
#define OP_IF_NOT_LOCAL         34
#define OP_DRAW_PICTURE_RANDOM  35      /* picture, variant count, x, y: picture + random variant */
#define OP_PLAY_CINE            36      /* scene: play the cut scene and end the dialogue */
#define OP_DRAW_PICTURE_MIRROR  37      /* picture, x, y: drawn mirrored */
#define OP_DRAW_PICTURE_STRIPS  38      /* picture, x, y: drawn in strips inside the text area clip */
#define OP_SET_VOICE_BASE       39
#define OP_REMOVE_ITEM          40      /* item type */
#define OP_DROP_ITEM            41      /* item type: drop at the party position */

/* script_step: execute the instruction at the program counter g_dialogue_pc of the dialogue script and advance.
   Returns STEP_CONTINUE, or a stop code: STEP_RETURN (op 7), STEP_MENU (op 14), STEP_END (op 27, op 36, or the abort flag). */
#include <stdlib.h>
#define g_dialogue_answers ((struct dialogue_answer_view *)g_dialogue_answers)   /* STANDIN: view of the answer slots as signed shorts that reproduces the original code */
#define script_words ((unsigned short *)g_dialogue_script)
#define res_get ((int (*)(int, int))res_get)   /* STANDIN: cast view of the resource getter (int result) that reproduces the original code */
/* the answer slots seen as signed shorts: text id, script position */
struct dialogue_answer_view { short text_id, script_pc; };
/* one dialogue timer: script position (-1 unused), period and due tick in raw ticks */
struct TM { int script, period, due; };

 extern struct TM g_dialogue_timers[5]; extern unsigned char g_dialogue_abort, g_dialogue_done, g_dialogue_menu_active, g_dialogue_in_call; extern int g_draw_page;
extern int g_party_x, g_party_y, g_res_base_dialogue, g_snd_base_script; extern short g_cursor_busy;

extern void gfx_mirror_picture(int), gfx_page_show(int);
extern void gfx_page_show_back(void), gfx_page_copy_region(int, int, int, int, int), sys_frame_mark(void), snd_sfx_play(int), snd_music_wait_fade(void), snd_music_set_tempo(int); extern int sys_wait_ticks(unsigned, int);
extern void cine_play(int);
extern int party_has_item(int), quest_flag_test(int); extern unsigned pf_ticks(void);
#define SCRIPT script_words
#define SCRIPT_PC g_dialogue_pc
#define RND(n) ((unsigned)((n) * rand()) >> 15)
int script_step(void)
{
    int count; int tmp; unsigned short word; int k;
    if (g_dialogue_abort) return STEP_END;
    tmp = SCRIPT_PC++; switch (SCRIPT[tmp]) { /* STANDIN: dispatch through tmp instead of k: keeps the head's SCRIPT_PC load (t6) ahead of SCRIPT_PC * 2 (t7) in the tie, SCRIPT_PC + 1 in EAX */
    case OP_END: return STEP_END;
    case OP_SET_TEXT_BASE: { int pc, c; pc = SCRIPT_PC; c = pc; pc = c; g_dialogue_text_base = SCRIPT[pc]; SCRIPT_PC = pc + 1; } break; /* STANDIN: SCRIPT_PC named per case + copy out and back: SCRIPT_PC load allocated first (EAX) */
    case OP_SET_PICTURE_BASE: { int pc, c; pc = SCRIPT_PC; c = pc; pc = c; g_dialogue_picture_base = SCRIPT[pc]; SCRIPT_PC = pc + 1; } break; /* STANDIN: SCRIPT_PC named per case + copy out and back: SCRIPT_PC load allocated first (EAX) */
    case OP_SET_VOICE_BASE: g_dialogue_voice_base = SCRIPT[SCRIPT_PC++]; break;
    case OP_SET_ANSWER_TEXTS:
        g_dialogue_answer_count = SCRIPT[SCRIPT_PC++];
        for (k = 0; k < g_dialogue_answer_count; k++) g_dialogue_answers[k].text_id = SCRIPT[SCRIPT_PC++];
        break;
    case OP_SET_ANSWER_TARGETS:
        count = SCRIPT[SCRIPT_PC++];
        for (k = 0; k < count; k++) g_dialogue_answers[k].script_pc = SCRIPT[SCRIPT_PC++];
        break;
    case OP_RETURN: return STEP_RETURN;
    case OP_SAY_LINE: dialogue_say_line(); break;
    case OP_SET_ANSWER_TARGET:
        word = SCRIPT[SCRIPT_PC]; SCRIPT_PC++; /* STANDIN: fetch and increment apart: one temp fewer, case 1's count / SCRIPT_PC loop tie comes out as the original */
        { unsigned short c; c = word; word = c; } /* STANDIN: copy out and back: word (case 3) above the PC1 temp, below the word */
        { int w, c; w = SCRIPT[SCRIPT_PC++]; c = w; w = c; c = w; w = c; g_dialogue_answers[w].script_pc = word; } /* STANDIN: word named + two copies out and back: PC2 / word allocated first (EAX), word DX, PC1 EDX */
        break;
    case OP_NPC_JOIN: party_npc_join(); break;
    case OP_GIVE_ITEM: party_give_item(SCRIPT[SCRIPT_PC++]); break;
    case OP_DROP_ITEM: floor_item_drop(0x80, SCRIPT[SCRIPT_PC++], 0, g_party_x, g_party_y, 1, 0); break;
    case OP_REMOVE_ITEM: { int pc, c, w; pc = SCRIPT_PC; c = pc; pc = c; w = SCRIPT[pc++]; SCRIPT_PC = pc; party_remove_item(w); } break; /* STANDIN: SCRIPT_PC named per case + copy out and back: SCRIPT_PC load allocated first (EAX) */
    case OP_SET_ANSWER_TEXT:
        word = SCRIPT[SCRIPT_PC++];
        { unsigned short c; c = word; word = c; } /* STANDIN: copy out and back: word (case 4) above the PC2 temps: word AX, PC2 EDX */
        g_dialogue_answers[SCRIPT[SCRIPT_PC++]].text_id = word;
        dialogue_load_answers();
        break;
    case OP_ADD_ANSWER: dialogue_add_answer(0); break;
    case OP_ADD_ANSWER_FIRST: dialogue_add_answer(1); break;
    case OP_REMOVE_ANSWER: dialogue_remove_answer(); break;
    case OP_HIDE_MONSTERS: dialogue_hide_monsters(); break;
    case OP_MENU: return STEP_MENU;
    case OP_IF_HAS_ITEM:
        if (SCRIPT[SCRIPT_PC] == 0xffff) {
            SCRIPT_PC++;
            if (party_has_all_item_pieces()) SCRIPT_PC = SCRIPT[SCRIPT_PC];
            else SCRIPT_PC++;
            break;
        }
        if (party_has_item(SCRIPT[SCRIPT_PC++])) SCRIPT_PC = SCRIPT[SCRIPT_PC];
        else SCRIPT_PC++;
        break;
    case OP_JUMP: SCRIPT_PC = SCRIPT[SCRIPT_PC]; break;
    case OP_IF_FLAG:
        if (quest_flag_test(SCRIPT[SCRIPT_PC++])) SCRIPT_PC = SCRIPT[SCRIPT_PC];
        else SCRIPT_PC++;
        break;
    case OP_IF_NOT_FLAG:
        if (!quest_flag_test(SCRIPT[SCRIPT_PC++])) SCRIPT_PC = SCRIPT[SCRIPT_PC];
        else SCRIPT_PC++;
        break;
    case OP_IF_LOCAL:
        { int m, c; m = 1 << SCRIPT[SCRIPT_PC++]; c = m; m = c; if (g_dialogue_local_flags & m) SCRIPT_PC = SCRIPT[SCRIPT_PC]; /* STANDIN: mask named + copy out and back: the 1 << count temp takes EAX first, SCRIPT_PC EDX */
        else SCRIPT_PC++;
        }
        break;
    case OP_IF_NOT_LOCAL:
        if (!(g_dialogue_local_flags & (1 << SCRIPT[SCRIPT_PC++]))) SCRIPT_PC = SCRIPT[SCRIPT_PC];
        else SCRIPT_PC++;
        break;
    case OP_SET_FLAG: quest_flag_set(SCRIPT[SCRIPT_PC++]); break;
    case OP_CLEAR_FLAG: quest_flag_clear(SCRIPT[SCRIPT_PC++]); break;
    case OP_TOGGLE_FLAG: quest_flag_toggle(SCRIPT[SCRIPT_PC++]); break;
    case OP_SET_LOCAL: { int m, c; m = 1 << SCRIPT[SCRIPT_PC++]; c = m; m = c; g_dialogue_local_flags |= m; } break; /* STANDIN: mask named + copy out and back: the 1 << count temp takes EAX first, SCRIPT_PC EDX */
    case OP_CLEAR_LOCAL: { int pc, c; pc = SCRIPT_PC; c = pc; pc = c; g_dialogue_local_flags &= ~(1 << SCRIPT[pc]); SCRIPT_PC = pc + 1; } break; /* STANDIN: SCRIPT_PC named per case + copy out and back: SCRIPT_PC load allocated first (EAX), mask EDX */
    case OP_TOGGLE_LOCAL: { int m, c; m = 1 << SCRIPT[SCRIPT_PC++]; c = m; m = c; g_dialogue_local_flags ^= m; } break; /* STANDIN: mask named + copy out and back: the 1 << count temp takes EAX first, SCRIPT_PC EDX */
    case OP_START_TIMER:
        k = SCRIPT[SCRIPT_PC++];
        g_dialogue_timers[k].script = SCRIPT[SCRIPT_PC++];
        g_dialogue_timers[k].period = SCRIPT[SCRIPT_PC++];
        g_dialogue_timers[k].due = pf_ticks() + g_dialogue_timers[k].period;
        if (g_dialogue_timers[k].script == 0xffff) g_dialogue_timers[k].script = -1;
        break;
    case OP_DRAW_PICTURE:
        gfx_set_draw_page(g_draw_page);
        gfx_draw_resource_picture(SCRIPT[SCRIPT_PC + 1], SCRIPT[SCRIPT_PC + 2], SCRIPT[SCRIPT_PC] + (g_res_base_dialogue + g_dialogue_picture_base), 9); /* STANDIN: operand order: the sum lands in the base register */
        SCRIPT_PC += 3;
        break;
    case OP_DRAW_PICTURE_STRIPS:
        g_cursor_busy = 1;
        gfx_set_clip(8, 0xc, 0xcf, 0x9b);
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res_strips(SCRIPT[SCRIPT_PC + 1], SCRIPT[SCRIPT_PC + 2], g_res_base_dialogue + g_dialogue_picture_base + SCRIPT[SCRIPT_PC], 9);
        gfx_set_clip(0, 0, 0x18f, 0x13f);
        g_cursor_busy = 0;
        SCRIPT_PC += 3;
        break;
    case OP_DRAW_PICTURE_MIRROR:
        gfx_set_draw_page(g_draw_page);
        tmp = res_get(g_res_base_dialogue + g_dialogue_picture_base + SCRIPT[SCRIPT_PC], 9);
        gfx_mirror_picture(tmp);
        gfx_draw_resource_picture(SCRIPT[SCRIPT_PC + 1], SCRIPT[SCRIPT_PC + 2], g_res_base_dialogue + g_dialogue_picture_base + SCRIPT[SCRIPT_PC], 9);
        gfx_mirror_picture(tmp);
        SCRIPT_PC += 3;
        break;
    case OP_DRAW_PICTURE_RANDOM:
        gfx_set_draw_page(g_draw_page);
        { int r, x, y, p, c; gfx_draw_resource_picture(SCRIPT[SCRIPT_PC + 2], SCRIPT[SCRIPT_PC + 3], (r = RND(SCRIPT[SCRIPT_PC + 1]), p = SCRIPT_PC, c = p, p = c, x = SCRIPT[p], y = g_res_base_dialogue + g_dialogue_picture_base, c = y, y = c, c = y, y = c, c = y, y = c, x += y, x += r, x), 9); } /* STANDIN: sum built in one comma argument: A + B (y, 3 copies out and back) first in EAX, x = SCRIPT[SCRIPT_PC] + y + r in EDX, SCRIPT_PC (p) EAX */
        SCRIPT_PC += 4;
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
            sys_wait_ticks(4, 0);
            sys_frame_mark();
        }
        break;
    case OP_CALL:
        g_dialogue_in_call = 1;
        k = SCRIPT[SCRIPT_PC++];
        tmp = SCRIPT_PC;
        SCRIPT_PC = k;
        while (!script_step()) ;
        g_dialogue_in_call = 0;
        SCRIPT_PC = tmp;
        break;
    case OP_FINISH: g_dialogue_done = 1; break;
    case OP_PLAY_SOUND:
        count = SCRIPT[SCRIPT_PC++];
        if (count != 3 && count != 0x88) snd_sfx_play(g_snd_base_script + count);
        break;
    case OP_PLAY_MUSIC:
        if (g_dialogue_id != 0x1a) {
            snd_music_wait_fade();
            snd_music_set_tempo(0x64);
            snd_music_set_volume(0x37);
            { int w, c; w = SCRIPT[SCRIPT_PC++]; c = w; w = c; snd_music_play_fade(w, 1, MUSIC_FADE_TIME); } /* STANDIN: word named + copy out and back: word EAX first, SCRIPT_PC EDX */
        } else SCRIPT_PC++;
        break;
    case OP_PLAY_CINE:
        { int pc, c, w; pc = SCRIPT_PC; c = pc; pc = c; w = SCRIPT[pc++]; SCRIPT_PC = pc; cine_play(w); } /* STANDIN: SCRIPT_PC named per case + copy out and back: SCRIPT_PC load allocated first (EAX) */
        g_dialogue_done = 1;
        return STEP_END;
    }
    return STEP_CONTINUE;
}

#undef g_dialogue_answers
#undef script_words
#undef res_get
#undef SCRIPT
#undef SCRIPT_PC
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

extern int gfx_draw_text_wrapped(int mode, int x, int y, int step, int w, char *str, int f);
/* dialogue_speak_answer: the player chose answer `answer`: pick a random member able to speak (not gone, dead, paralysed
   or in state 0x40; the choice cycles through the party from a random start), show the party panel with the others greyed
   out, print the speaker's name and the answer text in the speech box and make that member the speaker
   (g_dialogue_speaker). */
int rand(void); void *memset(void *, int, unsigned);
extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), text_draw_centred(int, int, int, char *, int), text_draw_char(int, int); extern void gfx_page_show_with_item(int, short, unsigned char);
#include "records.h"
#define g_dialogue_answer_text ((char (*)[256])g_dialogue_answer_text)   /* STANDIN: view of the answer text buffer as an array of 256-byte strings */
#define party_records ((struct party_member *)&g_party)
 extern int g_res_base_dialogue, g_dialogue_speaker, g_draw_page;  extern struct cursor_state g_cursor;
void dialogue_speak_answer(int answer)
{
    int roll, k, speaker;
    roll = (unsigned)(rand() * 6) >> 15;
    for (k = 0, speaker = 0; k < roll + 4; k++) {
        if (!(party_records[k % PARTY_SIZE].status & (MEMBER_GONE | MEMBER_DEAD | MEMBER_PARALYSED | MEMBER_STATE_0040))) speaker = k;
    }
    speaker %= PARTY_SIZE;
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < PARTY_SIZE; k++) {
        if (k != speaker) g_dialogue_member_greyed[k] = 1;
    }
    dialogue_draw_party_panel();
    memset(g_dialogue_member_greyed, 0, 0x10);
    gfx_draw_resource_picture(0xdc, 0, g_res_base_dialogue + 2, 9);
    text_draw_centred(0xe7, 0, 0x140, party_records[speaker].name, 1);
    text_draw_char(0x3a, 1);
    gfx_draw_text_wrapped(0, 0xf6, 0x1f, 0xa, 0x10a, g_dialogue_answer_text[answer], 1);
    g_dialogue_speaker = speaker;
    gfx_page_show_with_item(g_draw_page, g_cursor.held_item, g_cursor.held_identified);
    g_draw_page ^= 1;
    gfx_set_draw_page(g_draw_page);
}

#undef g_dialogue_answer_text
#undef party_records
/* dialogue_draw_party_panel: draw the party panel of the dialogue screen: for each member in the party the portrait
   (tinted by the status icon; greyed out members use tint 0) and a hit-point bar below it (hp relative to the maximum,
   in three colours), then a marker in each empty slot. */
#include "records.h"
extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *);

#define party_records ((struct party_member *)&g_party)
extern int g_dialogue_member_greyed[];
extern unsigned char g_status_tint_0_2[];
#define g_status_tint_0_2 ((char (*)[256])g_status_tint_0_2)   /* STANDIN: view of the tint tables as an array of 256-byte colour remaps */
void dialogue_draw_party_panel(void)
{
    int k, y, portrait, tint, bar_len;
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < PARTY_SIZE; k++) {
        if (party_records[k].status >= MEMBER_GONE) continue;
        portrait = g_res_base_portraits + party_records[k].sex * 0x17 + (signed char)party_records[k].face;
        if (party_records[k].status & MEMBER_POSSESSED) portrait += 0x2e;
        tint = party_status_icon(k);
        if (g_dialogue_member_greyed[k]) tint = 0;
        y = k * 0x50 + 0xd + (k >= 2);
        gfx_draw_res_remap(0, 0x136, y, portrait, 1, (unsigned char *)g_status_tint_0_2[tint]);
        if (party_records[k].status & MEMBER_DEAD) continue;
        pf_video_fill_rect(0x136, y + 0x30, 0x50, 6, 0);
        bar_len = ((party_records[k].hp_max >> 1) + party_effective_hp(k) * 0x50) / party_records[k].hp_max;
        y += 0x31;
        if (bar_len > 0x50) pf_video_fill_rect(0x136, y, 0x50, 4, 0x1b);
        else if (bar_len > 0x14) pf_video_fill_rect(0x50 - bar_len + 0x136, y, bar_len, 4, 0x43);
        else pf_video_fill_rect(0x50 - bar_len + 0x136, y, bar_len, 4, 0x57);
    }
    gfx_draw_res(0, 0x136, 0x8e, g_res_base_dialogue + 6, 9);
    for (k = 0; k < PARTY_SIZE; k++) {
        if (party_records[k].status & MEMBER_GONE) {
            y = k * 0x50 + k / 2 + 0xb;
            gfx_draw_resource_picture(0x134, y, g_res_base_dialogue + 4, 9);
        }
    }
}

#undef party_records
#undef g_status_tint_0_2
#define TM T28_TM
/* dialogue_run_timers: run the script of every dialogue timer (op 15) whose due tick has passed, then reschedule it. */
struct TM { int script, period, due; };
#define timer_records ((struct TM *)g_dialogue_timers) /* STANDIN: view of the timer table with this function's member names */
extern unsigned pf_ticks(void);  extern int g_dialogue_pc;
void dialogue_run_timers(void)
{
    int k, saved_pc;
    for (k = 0; k < DIALOGUE_TIMERS; k++) {
        if (timer_records[k].script != -1) {
            if (pf_ticks() > (unsigned)timer_records[k].due) {
                saved_pc = g_dialogue_pc;
                g_dialogue_pc = timer_records[k].script;
                while (script_step() == 0) ;
                g_dialogue_pc = saved_pc;
                timer_records[k].due = pf_ticks() + timer_records[k].period;
            }
        }
    }
}

#undef timer_records
#undef TM
#define g_dialogue_answers ((unsigned short (*)[2])g_dialogue_answers)   /* STANDIN: view of the answer slots as pairs of unsigned shorts */
#define gfx_page_show_with_item ((void (*)(int, int, int))gfx_page_show_with_item)   /* STANDIN: cast view of the prototype that reproduces the original call code */
/* dialogue_answer_menu: the answer menu of the dialogue (script stop code 2): list the answers, highlight the one under the
   mouse, and on a click (left button) let the speaker say it and run the script from its target position; repeat until
   the script ends the dialogue or aborts.  A right click leaves the menu.
   NOTE (original behaviour): the test of the mouse column (y < 0x17 && y > 0x129) can never be true, so the answer is
   found from the row alone. */

extern int g_draw_page, g_dialogue_answer_count, g_dialogue_pc; extern short g_held_item, g_mouse_col; extern unsigned char g_held_item_flag, g_dialogue_menu_active, g_dialogue_abort, g_dialogue_done;

void dialogue_answer_menu(void)
{
    int hover, slot, buttons, mouse_col;
    dialogue_load_answers();
    hover = -1;
    dialogue_draw_answers(hover, 1);
    gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
    g_draw_page ^= 1;
    gfx_set_draw_page(g_draw_page);
    g_dialogue_menu_active = 1;
    for (;;) {
        while (mouse_poll_buttons()) dialogue_run_timers();
        while ((buttons = mouse_poll_buttons()) == 0) {
            dialogue_run_timers();
            mouse_col = g_mouse_col;
            slot = g_mouse.x;
            if ((mouse_col < 0x17 && mouse_col > 0x129) || slot < 0xdd || slot >= 0x12a - (DIALOGUE_ANSWER_SLOTS - g_dialogue_answer_count) * 0x16) slot = -1;
            else {
                slot = (slot - 0xdd) / 0x16;
                if (slot < 0 || slot > 3) slot = -1;
                if (g_dialogue_answers[slot][0] == ANSWER_EMPTY) slot = -1;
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
        g_dialogue_pc = g_dialogue_answers[hover][1];
        while (!script_step()) ;
        if (g_dialogue_abort || g_dialogue_done) break;
        dialogue_draw_party_panel();
        dialogue_draw_answers(-1, 1);
        gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
        g_draw_page ^= 1;
        hover = -1;
        gfx_set_draw_page(g_draw_page);
    }
    ui_click_flush();
}

#undef g_dialogue_answers
#undef gfx_page_show_with_item
/* story_dissolve_fixture_4e: story effect: the first fixture of type 0x4e is removed from the fixture list and five floor
   items (types 0x52, 0x5c, 0x5f, 0x66, 0x69: the dissolve effects) are created at its position.  The count is a member
   of the level header so that it is not cached in a register.
   NOTE (original behaviour): the count is not decremented after the records move up, and the move copies two records
   more than the list holds behind the removed one. */
#include "world.h"
void *memmove(void *, const void *, unsigned);

#define g_fixture0_type (*(unsigned short *)((char *)&g_fixtures + 14)) /* STANDIN: view, g_fixtures + 0xe */
extern char g_fixtures[];
#define g_fixture0_col_frac ((char *)((char *)&g_fixtures + 4)) /* STANDIN: view, g_fixtures + 0x4 (column of fixture 0) */
 extern char g_fixtures[]; 
void story_dissolve_fixture_4e(void)
{
    int k;
    for (k = 0; k < B00075618_b1.n_fixtures; k++) {
        if (*(unsigned short *)((char *)&g_fixture0_type + k * FIXTURE_RECORD_SIZE) == 0x4e) {
            floor_item_drop(0x80, 0x52, 0, *(int *)(g_fixture0_col_frac + k * FIXTURE_RECORD_SIZE), *(int *)(g_fixtures + k * FIXTURE_RECORD_SIZE), 0, 0);
            floor_item_drop(0x80, 0x5c, 0, *(int *)(g_fixture0_col_frac + k * FIXTURE_RECORD_SIZE), *(int *)(g_fixtures + k * FIXTURE_RECORD_SIZE), 0, 0);
            floor_item_drop(0x80, 0x5f, 0, *(int *)(g_fixture0_col_frac + k * FIXTURE_RECORD_SIZE), *(int *)(g_fixtures + k * FIXTURE_RECORD_SIZE), 0, 0);
            floor_item_drop(0x80, 0x66, 0, *(int *)(g_fixture0_col_frac + k * FIXTURE_RECORD_SIZE), *(int *)(g_fixtures + k * FIXTURE_RECORD_SIZE), 0, 0);
            floor_item_drop(0x80, 0x69, 0, *(int *)(g_fixture0_col_frac + k * FIXTURE_RECORD_SIZE), *(int *)(g_fixtures + k * FIXTURE_RECORD_SIZE), 0, 0);
            memmove(g_fixtures + k * FIXTURE_RECORD_SIZE, g_fixtures + (k + 1) * FIXTURE_RECORD_SIZE, (B00075618_b1.n_fixtures - k + 1) * FIXTURE_RECORD_SIZE);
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

extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *);

extern int g_dialogue_member_greyed[];
extern unsigned char g_status_tint_0_2[];

#undef g_status_tint_0_2
#undef party_records

/* dialogue_draw_screen_frame: draw the two background panels of the dialogue screen and the party panel (no caller; the
   compiler places the head of dialogue_draw_party_panel behind this function's tail jump). */

void dialogue_draw_screen_frame(void)
{
    gfx_set_draw_page(g_draw_page);
    gfx_draw_resource_picture(0, 0, g_res_base_dialogue, 9);
    gfx_draw_resource_picture(0xc8, 0, g_res_base_dialogue + 1, 9);
    dialogue_draw_party_panel();
}

extern int party_find_npc(const char *name);
/* dialogue_start_encounter: run dialogue `encounter`: remember and fade out the music (except for dialogue 0x1c), reset the
   dialogue state (flags, bases, timers, text remap, answers), switch to the dialogue screen, load the script and play it
   (dialogue_play).  Afterwards apply the story consequences of some dialogues (0x1f: open a wall of the level map; 0x14:
   if quest flag 0x26 became set move the party to level 6; 0x12, 0x20 and 0x25: queue a story event), restore the music,
   redraw the game screen and the previous UI state. */
#include "world.h"
#define g_dialogue_answers ((struct dialogue_answer_view2 *)g_dialogue_answers)   /* STANDIN: view of the answer slots as signed shorts */
#define g_dialogue_text_remap ((unsigned char *)g_dialogue_text_remap)   /* STANDIN: view of the remap table as bytes */
#define gfx_set_draw_page ((void (*)(int))gfx_set_draw_page)   /* STANDIN: cast view of the prototype (int page) that reproduces the original call code */
/* a level map cell: the low 6 bits are the wall */
struct level_cell { unsigned short wall : 6, other : 10; };
/* the timer table with element -1 as origin (script position, period, due tick) */
struct dialogue_timer_view { int script, period, due; };
struct dialogue_answer_view2 { short text_id, script_pc; };

extern unsigned char g_ui_screen;
extern int g_pending_story_event;
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view, g_party_x + 0x2 */
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view, g_party_y + 0x2 */

#define g_dialogue_timer_m1 ((struct dialogue_timer_view *)((char *)&g_dialogue_timers - 12)) /* STANDIN: view, g_dialogue_timers - 12 (element -1 of the table: the code indexes from 1) */

extern struct level_cell g_level_map[];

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
    for (k = 0; k < DIALOGUE_TIMERS;) g_dialogue_timer_m1[++k].script = -1;
    for (k = 0; k < 0x100; k++) g_dialogue_text_remap[k] = k;
    for (k = 0; k < DIALOGUE_ANSWER_SLOTS; k++) g_dialogue_answers[k].text_id = -1;
    g_dialogue_text_remap_hi = 0x45;
    g_dialogue_id = encounter;
    dialogue_load_script(encounter);
    gfx_set_draw_page((unsigned char)g_draw_page);
    gfx_draw_resource_picture(0, 0, g_res_base_dialogue, 9);
    gfx_draw_resource_picture(0xc8, 0, g_res_base_dialogue + 1, 9);
    dialogue_draw_party_panel();
    dialogue_play();
    if (encounter == 0x1f && quest_flag_test(0x3f)) g_level_map[B00075618_b1.width * 0x71 + 0x49].wall = 0;
    if (encounter == 0x14 && !was_flag_set && quest_flag_test(0x26) == 1) {
        g_party_col = 0x3c;
        g_party_row = 4;
        *(short *)&g_party_y = 0x8000;
        *(short *)&g_party_x = 0x8000;
        g_party_facing = 0xb4;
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

#undef g_dialogue_answers
#undef g_dialogue_text_remap
#undef gfx_set_draw_page

/* Initialised data of the module. */
char *g_drop_member_prompt = "You need to drop one of your party members.  Who will it be?";
unsigned char g_dialogue_in_call = 0;
unsigned char g_pad_00057fb9[3] = { 0x73, 0x74, 0x28 };   /* filler bytes before the next name (alignment in the original: compiler buffer contents); STANDIN: exists only to reproduce the original data layout */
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
char g_dialogue_text_remap[27] = { 0 };
unsigned char g_dialogue_text_remap_hi = 0;
unsigned char g_dialogue_text_remap_tail[228] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
unsigned char g_dialogue_done = 0;
unsigned char g_dialogue_abort = 0;
unsigned char g_dialogue_menu_active = 0;
unsigned char g_pad_00058103[1] = { 0 };   /* filler bytes before the next name (alignment in the original: compiler buffer contents); STANDIN: exists only to reproduce the original data layout */
struct named_npc g_named_npc_table[10] = {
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

