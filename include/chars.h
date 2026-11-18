/* Party / character records: 4 records of 0x248 bytes at B000718e0_iO (loaded from CHARS, 0x920 bytes).
   The record is struct PC of records.h; the accessors below are older byte-offset forms that some functions need. */
#define CHAR_REC(i)        ((char *)&B000718e0_iO + (i) * 0x248)
#include "records.h"
extern struct PC B000718e0_iO[4];
#define CH_CLASS_S(i)      (*((signed char *)&g_member0_class0 + (i) * 0x248))   /* +0x15 */
#define CH_TYPE(i)         (*((unsigned char *)&g_member0_abilities + (i) * 0x248)) /* +0x33 */
#define CH_LEVEL(i)        (*((unsigned char *)&g_member0_byte3f + (i) * 0x248)) /* +0x3f */
#define CH_LVLIDX(i)       (*(short *)((char *)&g_member0_level + (i) * 0x248))  /* +0x20 */
#define g_member0_level (*(short *)((char *)&B000718e0_iO + 32)) /* STANDIN: view, B000718e0_iO + 0x20 */
#define g_member0_abilities (*(unsigned char *)((char *)&B000718e0_iO + 51)) /* STANDIN: view, B000718e0_iO + 0x33 */
#define g_member0_byte3f (*(unsigned char *)((char *)&B000718e0_iO + 63)) /* STANDIN: view, B000718e0_iO + 0x3f */
#define g_member0_class0 (*(signed char *)((char *)&B000718e0_iO + 21)) /* STANDIN: view, B000718e0_iO + 0x15 */
  
