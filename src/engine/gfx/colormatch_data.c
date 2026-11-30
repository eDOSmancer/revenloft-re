/* @fragment CODE1:m15880:1 */
#include "c1color.h"
/* Uninitialised data of this module. */
struct KD g_colormatch_tree[258]; /* 258 nodes of 9 bytes; the three words 0x388fc-0x38900 are the links of node 257 */
short g_colormatch_stack[512];
/* BSS end */
/* @modular CODE1 */
#include "c1color.h"
#pragma pack()
#pragma pack(1)
#pragma pack()
#pragma pack()
#pragma pack(1)
#pragma pack()
/* @fragment CODE1:m15880:3 */

#pragma pack()

/* Search stack pointer, "tree built" flag, count of nodes visited by the last search. */
short g_colormatch_sp = 0, g_colormatch_ready = 0, g_colormatch_visited = 0;
