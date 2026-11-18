/* Class 1 / 2 unit test, CODE.1 (Watcom 9.5b): the small and the state-transforming functions of the character
   generator m10010 and its helper modules m15880 (colour search), m15d90 (starting equipment) and m150c0 (cursor record),
   from the unmodified objects of the build with generated stubs (docs/REFACTOR.md, 5.5).
   The test is one executable made of five parts (the CODE.1 test batch of the runner is limited to 12 tests, so the
   parts are linked as test-side files instead of five manifest lines):
     p_kd.c      FUN_00015880 FUN_000159ac FUN_00015a34 FUN_00015b64            (first: it needs the tree not yet built)
     p_chgn.c    FUN_0001035c FUN_00011ee4 FUN_00011f24 FUN_00012198 FUN_000128e4 FUN_000144e4 FUN_00014b00
     p_palmap.c  FUN_00014a0c FUN_00014b18   (with a fake of the assembler FUN_0001cbd4)
     p_equip.c   FUN_00015d90 FUN_00015f4c
     p_curpos.c  FUN_0001527c */
#include <stdio.h>
#include "t.h"
/* covers: FUN_00015880 FUN_000159ac FUN_00015a34 FUN_00015b64 FUN_0001035c FUN_00011ee4 FUN_00011f24 FUN_00012198 FUN_000128e4 FUN_000144e4 FUN_00014b00 FUN_00014a0c FUN_00014b18 FUN_00015d90 FUN_00015f4c FUN_0001527c */
extern int part_kd(void), part_chgn(void), part_palmap(void), part_equip(void), part_curpos(void);
int main(void)
{
    t_line("== kd"); part_kd();
    t_line("== chgn"); part_chgn();
    t_line("== palmap"); part_palmap();
    t_line("== equip"); part_equip();
    t_line("== curpos"); part_curpos();
    return t_done();
}
