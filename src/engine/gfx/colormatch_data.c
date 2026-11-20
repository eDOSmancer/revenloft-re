/* @fragment CODE1:m15880:1 */
#pragma pack(1)
struct KD { unsigned char grb[3]; short palette_index; short left, right; };
#pragma pack()
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct KD g_colormatch_tree[258]; /* 258 nodes of 9 bytes; the three words 0x388fc-0x38900 are the links of node 257 */
short g_colormatch_stack[512];
/* BSS end */
/* @modular CODE1 */
#include "c1color.h"
extern struct KD g_colormatch_tree[];
#pragma pack()
#pragma pack(1)
#pragma pack()
#pragma pack()
#pragma pack(1)
#pragma pack()
extern struct KD g_colormatch_tree[];
extern short g_colormatch_stack[];
/* @fragment CODE1:m15880:3 */

#pragma pack()

/* Search stack pointer, "tree built" flag, count of nodes visited by the last search. */
short g_colormatch_sp = 0, g_colormatch_ready = 0, g_colormatch_visited = 0;
