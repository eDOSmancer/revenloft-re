/* @modular CODE1 */
/* A reader of the INIT table (CODE.1; CODE.2's twin is in src/res/gamedata.c).  Moved here from
   src/game/chargen/chargen.c by lane 4.M1 (a resource reader in a game file, docs/REFACTOR.md 6.4 "Phase 3 exit");
   compiled with that module's options (m10010, link/modular/CODE1/order.txt). */
#include "c1svc.h"

/* Reads the 16-bit entry number `index` of the open table file `f` and returns it. */
int res_init_read_entry(int index, int f)
{
    res_file_seek(index * 2, 0, f);
    res_file_read((void *)&f, 2, f); /* STANDIN: the entry is read over the file parameter itself (the high half of the handle stays: chgen6 load_init.s1 reads with the handle -1) */
    return f;
}
