/* Party / character records: 4 records of 0x248 bytes at g_party (loaded from CHARS, 0x920 bytes).
   The record is struct party_member of records.h; CHAR_REC is the byte address of record i. */
#ifndef _CHARS_H
#define _CHARS_H
#include "c2state.h"
#define CHAR_REC(i)        ((char *)&g->party + (i) * 0x248)
#include "records.h"
  
#endif
