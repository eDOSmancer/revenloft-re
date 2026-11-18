/* Class 1 / 2 unit test, CODE.1 (Watcom 9.5b): the small and the state-transforming functions of the character
   generator m10010 and its helper modules m15880 (colour search), m15d90 (starting equipment) and m150c0 (cursor record),
   from the unmodified objects of the build with generated stubs (docs/REFACTOR.md, 5.5).
   The test is one executable made of five parts (the CODE.1 test batch of the runner is limited to 12 tests, so the
   parts are linked as test-side files instead of five manifest lines):
     p_kd.c      colormatch_insert colormatch_find_grey colormatch_build colormatch_nearest            (first: it needs the tree not yet built)
     p_chgn.c    chargen_hit_test chargen_swap_bytes chargen_order_classes chargen_allowed_classes chargen_allowed_alignments chargen_bounce_step chargen_init_text_map
     p_palmap.c  chargen_build_fade_tables chargen_build_grey_tables   (with a fake of the assembler gfx_set_colour_map)
     p_equip.c   chargen_class_combo chargen_assign_start_equipment
     p_curpos.c  cursor_get_state */
#include <stdio.h>
#include "t.h"
/* covers: colormatch_insert colormatch_find_grey colormatch_build colormatch_nearest chargen_hit_test chargen_swap_bytes chargen_order_classes chargen_allowed_classes chargen_allowed_alignments chargen_bounce_step chargen_init_text_map chargen_build_fade_tables chargen_build_grey_tables chargen_class_combo chargen_assign_start_equipment cursor_get_state */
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
