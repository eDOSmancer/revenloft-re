/* @modular CODE2 */
/* g_switch_tables, the tables of the wall switches, doors and locks (include/c2state.h, struct switch_tables; lane 4.A1c): defined here and
   nowhere else (a state object's definitions file holds nothing else: the tests replace it by a generated object). */
#include "c2state.h"

struct switch_tables g_switch_tables = {
    {   /* hit: texture, u0, v0, u1, v1 */
        { 0x64, 28, 26, 39, 37 }, { 0xd1, 16, 45, 26, 69 }, { 0xd7, 0, 84, 8, 104 }, { 0x142, 28, 26, 39, 37 },
        { 0x149, 28, 26, 39, 37 }, { 0x14d, 28, 27, 37, 38 }, { 0x153, 28, 26, 39, 37 }, { 0x155, 4, 40, 16, 60 },
        { 0x157, 28, 20, 38, 81 }, { 0x169, 28, 75, 38, 95 }, { 0x16b, 28, 26, 39, 37 }, { 0x17e, 5, 64, 15, 88 },
        { 0x180, 28, 26, 39, 37 }, { 0x189, 28, 26, 39, 58 }, { 0x18e, 0, 78, 10, 103 }, { 0x1bd, 29, 29, 39, 69 },
        { 0x240, 16, 70, 28, 85 }, { 0xffff, 255, 255, 255, 255 }
    },
    {   /* door_sound: wall type, sound */
        { 0x195, 14 }, { 0x20, 15 }, { 0x9c, 15 }, { 0x119, 16 }, { 0x130, 16 }, { 0x2e, 17 }, { 0x3c, 17 }, { 0xb5, 17 },
        { 0xb7, 17 }, { 0xeb, 17 }, { 0xf0, 17 }, { 0x1cc, 17 }, { 0x122, 17 }, { 0x193, 17 }, { 0x1c2, 17 }, { 0x1c4, 17 },
        { 0x1c6, 17 }, { 0x1c8, 17 }, { 0x1ca, 17 }, { 0x134, 18 }, { 0x167, 18 }, { 0x1a2, 18 }, { 0x24, 19 }, { 0x83, 19 },
        { 0x87, 19 }, { 0xcf, 19 }, { 0x109, 19 }, { 0x10b, 19 }, { 0x13f, 19 }, { 0x191, 19 }, { 0xb9, 21 }, { 0xbb, 21 },
        { 0xd5, 21 }, { 0xfd, 21 }
    },
    {   /* lock_wall_types */
        0x14b, 0x14c, 0x152, 0x160, 0x161, 0x162, 0x163, 0x176, 0x177, 0x17a, 0x17b, 0x17c, 0x17d, 0x18c, 0x1a1, 0x1d6,
        0x1d7, 0x1d8, 0x1d9, 0x1da, 0x1db, 0x1dc, 0x1dd, -1
    },
    {   /* sound: wall type, sound */
        { 0x64, 3 }, { 0xd7, 3 }, { 0x142, 3 }, { 0x149, 3 }, { 0x14d, 3 }, { 0x153, 3 },
        { 0x155, 3 }, { 0x16b, 3 }, { 0x180, 3 }, { 0x18e, 3 }, { 0xd1, 4 }, { 0x169, 4 },
        { 0x240, 4 }, { 0x157, 5 }, { 0x17e, 5 }, { 0x189, 5 }, { 0x1bd, 5 }
    }
};
