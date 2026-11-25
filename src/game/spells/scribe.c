/* @modular CODE2 */
#include "c2state.h"
/* Scribing a spell scroll into a mage's spell book (docs/REFACTOR.md 6.5, lane 4.U4): the state part of
   member_scribe_scroll (src/game/ui/inventory.c), which keeps the quest flag, the message of the description bar and
   its time.  Made in phase 4: no original, no row in the symbol database. */
#include "codes.h"
#include "records.h"
#include "chars.h"
#include "c2spbook.h"
#include "c2scrn.h"

/* Can member `member` scribe the mage scroll `scroll` (items 0xa7 .. 0xc9, one per mage spell of levels 1 - 6)?
   Stores the spell level (0 - 5) and the index of the spell in its level in *level / *index and returns
   SCRIBE_NOT_UNDERSTOOD when the member already knows as many spells of the level as the intelligence allows
   (g_mage_max_spells_by_int), SCRIBE_KNOWN when the spell is in the book, else SCRIBE_NEW.
   NOTE (original behaviour, B063): a scroll above 201 matches no level; *index is then left unset and the level is 6
   (the reads past the table are not probed). */
int member_scribe_check(int member, int scroll, int *level, int *index)
{
    int scroll_range[6][2] = { { 173, 167 }, { 179, 174 }, { 189, 180 }, { 193, 190 }, { 195, 194 }, { 201, 196 } }; /* per spell level: last and first scroll item */
    struct party_member *pm = &g->party[member];
    int spell_level, k, known_count;
    for (spell_level = 0; spell_level < 6; spell_level++) {
        if (scroll <= scroll_range[spell_level][0]) {
            *index = scroll - scroll_range[spell_level][1];
            break;
        }
    }
    *level = spell_level;
    for (known_count = k = 0; k < 10; k++)
        if (pm->mage_spell[spell_level][k].memorised != 0xf) known_count++;
    if (known_count == g_mage_max_spells_by_int[pm->ability[ABIL_INT][AB_CUR]]) return SCRIBE_NOT_UNDERSTOOD;
    if (pm->mage_spell[spell_level][*index].memorised == 0xf) return SCRIBE_NEW;
    return SCRIBE_KNOWN;
}

/* Member `member` learns mage spell `index` of level `level`: the book cell becomes known, 0 memorised, 0 casts. */
void member_learn_spell(int member, int level, int index)
{
    g->party[member].mage_spell[level][index].memorised = 0;
    g->party[member].mage_spell[level][index].left = 0;
}
