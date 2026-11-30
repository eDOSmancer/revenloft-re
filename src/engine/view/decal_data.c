/* @fragment CODE2:m44bb0:1 */
#include "records.h"
/* Uninitialised data of this module. */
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
extern unsigned char g_decal_near_valid[32], g_decal_far_valid[32];
