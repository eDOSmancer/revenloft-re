/* Call log for driver-side fakes of class 3 tests (docs/REFACTOR.md 5.5): a fake calls lg("name", n, arg1 .. argn),
   the driver prints the log after each case with lg_dump(id) and clears it with lg_reset().  Arguments are ints;
   a fake that receives a pointer logs what it points to, never the address (addresses move with the link layout).
   The log keeps the first LG_MAX calls and counts the rest. */
#ifndef LG_H
#define LG_H
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#define LG_MAX 400
static char lg_text[LG_MAX][64]; static int lg_n;
static void lg_reset(void) { lg_n = 0; }
static void lg(const char *name, int n, ...)
{
    va_list a; int k; char *p;
    if (lg_n < LG_MAX) { p = lg_text[lg_n]; p += sprintf(p, "%s(", name); va_start(a, n);
        for (k = 0; k < n; k++) p += sprintf(p, k ? ",%d" : "%d", va_arg(a, int)); va_end(a); strcpy(p, ")"); }
    lg_n++;
}
/* a call with a text argument (a file name, a message): the text is logged, never its address */
static void lg_s(const char *name, const char *text)
{
    if (lg_n < LG_MAX) sprintf(lg_text[lg_n], "%s(\"%.40s\")", name, text);
    lg_n++;
}
static void lg_dump(const char *id)
{
    int k; static char w[LG_MAX * 64]; w[0] = 0;
    for (k = 0; k < lg_n && k < LG_MAX; k++) { if (k) strcat(w, " "); strcat(w, lg_text[k]); }
    if (lg_n > LG_MAX) sprintf(w + strlen(w), " ...+%d", lg_n - LG_MAX);
    t_line("%s calls=%d%s%s", id, lg_n, lg_n ? ": " : "", w); lg_reset();
}
#endif
