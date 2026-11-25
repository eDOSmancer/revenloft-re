/* @modular CODE2 */
/* The start of a new party (docs/REFACTOR.md 4.6, game/party/newparty.c): CHARS read into the party through the record
   codec, then the run-time part of every member set up.  Moved here from src/res/gamedata.c by lane 4.M1 (game rules
   in a resource file, docs/refactor/reclass.csv), in their order there; compiled with that module's options (m26810,
   link/modular/CODE2/order.txt).  The table g_newparty_mage_clear_spells stays defined in gamedata.c (data layout). */
#include <string.h>
#include "c2state.h"
#include "c2svc.h"
#include "c2party.h"
#include "c2spbook.h"
#include "codes.h"
#include "records.h"
#include "res_fmt.h"

/* Clears the starting spells of a new mage, member i: for each spell level row of g_newparty_mage_clear_spells the listed
   spell indices (4 per row, -1 = none) have both nibbles of their slot in the mage spell area cleared. */
void party_clear_start_spells(int member)
{
    int level_row, j, spell;
    for (level_row = 0; level_row < 5; level_row++)
        for (j = 0; j < 4; j++)
            if ((spell = g_newparty_mage_clear_spells[level_row][j]) != -1) {
                g->party[member].mage_spell[level_row][spell].memorised = 0;
                g->party[member].mage_spell[level_row][spell].left = 0;
            }
}

/* Initialises a new party after the character file was read: members 2 and 3 marked gone (status 0x8000), members 0 and 1
   present.  For every member the run-time part of the record and some work values are cleared and the spell areas filled
   with 0xff; for a present member the base armour class is set to 10, the THAC0 comes from advance_thac0, the caster bits
   are set from the classes (paladin 4, mage 2, priest 1) with the starting spellbooks (spellbook_init_paladin / _cleric),
   and a mage gets item 0xa6 (the spellbook) in the first inventory slot and the starting spells cleared
   (party_clear_start_spells).  The run-time part of members 0 and 1 is cleared up to the next member's record. */
void party_init_new(void)
{
    int member; struct party_member *m;
    g->party[0].status = 0;
    g->party[1].status = 0;
    g->party[2].status = 0x8000;
    g->party[3].status = 0x8000;
    memset(g->party[0].hand_cooldown, 0, (char *)&g->party[1] - (char *)g->party[0].hand_cooldown);
    memset(g->party[1].hand_cooldown, 0, (char *)&g->party[2] - (char *)g->party[1].hand_cooldown);
    for (member = 0; member < 4; member++) {
        m = &g->party[member];
        memset(m->mage_spell, 0xff, 0x50);
        memset(m->priest_spell, 0xff, 0x50);
        m->temp_hp = 0;
        m->armour_absorb = 0;
        m->hand_ready[0] = 0;
        m->hand_ready[1] = 0;
        m->hand_ready[2] = 0;
        m->identified = 0;
        if (m->status & 0x8000) continue;
        m->ac_base = 10;
        m->thac0 = advance_thac0(member);
        m->caster = 0;
        if (m->cls[0] == CLASS_PALADIN) {
            m->caster |= CASTER_PALADIN;
            spellbook_init_paladin(member, m->level[0]);
        }
        if (m->cls[0] == CLASS_MAGE || m->cls[1] == CLASS_MAGE || m->cls[2] == CLASS_MAGE) {
            m->inv[0] = 0xa6;
            m->caster |= CASTER_MAGE;
            party_clear_start_spells(member);
        }
        if (m->cls[0] == CLASS_CLERIC) {
            m->caster |= CASTER_PRIEST;
            spellbook_init_cleric(member, m->level[0]);
        }
        if (m->cls[1] == CLASS_CLERIC) {
            m->caster |= CASTER_PRIEST;
            spellbook_init_cleric(member, m->level[1]);
        }
        if (m->cls[2] == CLASS_CLERIC) {
            m->caster |= CASTER_PRIEST;
            spellbook_init_cleric(member, m->level[2]);
        }
    }
}

/* Reads the character file CHARS (the four member records, 0x920 bytes; res/record_fmt.c) into the party and
   initialises it (party_init_new). */
void party_load_chars(void)
{
    int handle = res_file_open_read("CHARS");
    chars_fmt_read(handle, g->party);
    res_file_close(handle);
    party_init_new();
}
