/* @modular CODE2 */
/* g_level_env, the environment of each level (include/c2state.h, struct level_env_table; lane 4.A1c): defined here and
   nowhere else (a state object's definitions file holds nothing else: the tests replace it by a generated object). */
#include "c2state.h"

struct level_env_table g_level_env = {
    {   /* palette set, ambient shade, shade boost */
        { 4, 10, 3 }, { 4, 10, 3 }, { 4, 10, 3 }, { 2, 10, 3 }, { 2, 10, 3 }, { 3, 10, 3 },
        { 3, 10, 3 }, { 2, 10, 3 }, { 4, 0, 0 }, { 2, 10, 3 }, { 3, 10, 3 }, { 3, 0, 0 },
        { 2, 10, 3 }, { 2, 10, 3 }, { 2, 10, 3 }, { 4, 10, 3 }, { 4, 0, 0 }, { 4, 0, 0 },
        { 3, 0, 0 }, { 4, 10, 3 }, { 3, 10, 3 }, { 3, 10, 3 }, { 4, 0, 0 }, { 3, 0, 0 },
        { 3, 0, 0 }, { 4, 0, 0 }, { 4, 0, 0 }, { 3, 10, 3 }, { 2, 10, 3 }, { 0, 10, 3 },
        { 3, 10, 3 }, { 4, 0, 0 }, { 4, 10, 3 }
    },
    0
};
