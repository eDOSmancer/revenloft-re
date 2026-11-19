/* Test harness of the CODE.1 integration runs (docs/REFACTOR.md 5.6): CODE.1 has no program-specific script command
   (tests/fake/script/script.c asks fk_program_command for the commands it does not know itself). */
#include "script.h"
int fk_program_command(const char *w, int n, char a[5][48]) { w = w; n = n; a = a; return 0; }
