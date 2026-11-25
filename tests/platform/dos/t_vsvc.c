/* Unit test, CODE.2, modular-only (lane 4.V3, docs/REFACTOR.md 6.5): the platform and engine services made in phase 4
   for the drawing and printer calls.  pf_video_page_base (src/platform/dos/vpage.c): the linear address of a display
   page, the mode X layout 0xa0000 + page * 0x8000 that view_render_scene computed itself at tag phase3 (vscene's base=
   field: 000a0000 for page 0, 000a8000 for page 1), all 32 bits for pages 0 .. 3 and -1.  pf_printer_stream
   (src/platform/dos/printer.c): the C library's stdprn, which automap_click passed to automap_print at tag phase3;
   eng_printer_stream (src/engine/core/syssvc.c): the platform's stream.  New functions (phase 4): no reference and no
   phase 3 build to take a golden from, so the expectations are properties (t_check) and the expected file was
   written from the modular build. */
/* covers: pf_video_page_base pf_printer_stream eng_printer_stream */
#include <stdio.h>
#include "t.h"
extern unsigned long pf_video_page_base(int page);
extern FILE *pf_printer_stream(void), *eng_printer_stream(void);
int main(void)
{
    static const int pages[5] = { 0, 1, 2, 3, -1 };
    int k;
    for (k = 0; k < 5; k++) {
        unsigned long a = pf_video_page_base(pages[k]);
        t_line("page.%d base=%08lx", pages[k], a);
        t_check("page base is the phase 3 expression (page << 15) + 0xa0000", (long)a, (long)((pages[k] << 15) + 0xa0000));
    }
    t_check("page 0 at 0xa0000", (long)pf_video_page_base(0), 0xa0000L);
    t_check("page 1 at 0xa8000", (long)pf_video_page_base(1), 0xa8000L);
    t_line("printer stream=stdprn %d engine=platform %d", pf_printer_stream() == stdprn, eng_printer_stream() == pf_printer_stream());
    t_check("the platform's printer stream is stdprn", pf_printer_stream() == stdprn, 1);
    t_check("the engine hands out the platform's stream", eng_printer_stream() == stdprn, 1);
    return t_done();
}
