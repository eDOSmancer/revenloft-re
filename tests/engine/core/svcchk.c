/* t_svc.c: the layout of the directory search record in both headers (struct res_find, include/res_svc.h, is the
   game's view of struct pf_find, include/pf_file.h, which the platform fills through the pass-throughs). */
#include <stddef.h>
#include "pf_file.h"
#include "res_svc.h"
void svc_layout(int *out)
{
    out[0] = sizeof(struct res_find); out[1] = sizeof(struct pf_find);
    out[2] = offsetof(struct res_find, name); out[3] = offsetof(struct pf_find, name);
    out[4] = sizeof(((struct res_find *)0)->name); out[5] = sizeof(((struct pf_find *)0)->name);
}
