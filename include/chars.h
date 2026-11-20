/* Party / character records: 4 records of 0x248 bytes at g_party (loaded from CHARS, 0x920 bytes).
   The record is struct party_member of records.h; the accessors below are older byte-offset forms that some functions need. */
#ifndef _CHARS_H
#define _CHARS_H
#include "c2state.h"
#define CHAR_REC(i)        ((char *)&g->party + (i) * 0x248)
#include "records.h"
#define CH_CLASS_S(i)      (*((signed char *)&g_member0_class0 + (i) * 0x248))   /* +0x15 */
#define CH_STR(i)         (*((unsigned char *)&g_member0_str + (i) * 0x248)) /* +0x33 */
#define CH_STR_PCT(i)        (*((unsigned char *)&g_member0_str_pct + (i) * 0x248)) /* +0x3f */
#define CH_LVLIDX(i)       (*(short *)((char *)&g_member0_level + (i) * 0x248))  /* +0x20 */
#define g_member0_level (*(short *)((char *)&g->party + 32)) /* STANDIN: view, g_party + 0x20 */
#define g_member0_str (*(unsigned char *)((char *)&g->party + 51)) /* STANDIN: view, g_party + 0x33 */
#define g_member0_str_pct (*(unsigned char *)((char *)&g->party + 63)) /* STANDIN: view, g_party + 0x3f */
#define g_member0_class0 (*(signed char *)((char *)&g->party + 21)) /* STANDIN: view, g_party + 0x15 */
  
#endif
