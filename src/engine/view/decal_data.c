/* @fragment CODE2:m44bb0:1 */
#include "farproc.h"
#include "records.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct decal_corner g_decal_far_corner[32];
struct decal_corner g_decal_near_corner[32];
unsigned char g_decal_far_valid[32];
unsigned char g_decal_near_valid[32];
/* BSS end */
/* @modular CODE2 */
#include "c2menu.h"
#include "c2res.h"
#include "c2view.h"
#include "c2world.h"
#include "world.h"
extern struct decal_corner g_decal_near_corner[32], g_decal_far_corner[32]; extern unsigned char g_decal_near_valid[32], g_decal_far_valid[32];
