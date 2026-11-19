/* @modular CODE2 */
#include "farproc.h"
extern char g_numstr_buf[34];
#include "c2ail.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2lib.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2snd.h"
#include "c2text.h"
#include "keys.h"
#include "rescodes.h"
/* @fragment CODE2:m3e340:25 */

extern char *itoa(int, char *, int);
/* @modular CODE1 */
extern char g_numstr_buf[34];
#include "c1ail.h"
#include "c1app.h"
#include "c1chgen.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "c1res.h"
#include "c1snd.h"
#include "c1text.h"
#include "vmode.h"
#include "codes.h"
#include "keys.h"
#include "pfcodes.h"
#include "rescodes.h"
#include <i86.h>
#include <stdlib.h>
#include "records.h"
#include <i86.h>
/* @fragment CODE1:m184d0:23 CODE2:m3e340:26 */

/* Returns value as a decimal string in a shared buffer (g_numstr_buf, overwritten by the next call). */
char *str_int_to_dec(int value) { itoa(value, g_numstr_buf, 10); return g_numstr_buf; }
/* @fragment CODE2:m3e340:27 */

extern char *ltoa(long, char *, int);
/* @fragment CODE1:m184d0:24 CODE2:m3e340:28 */

/* Like str_int_to_dec for a long. */
char *str_long_to_dec(int value) { ltoa(value, g_numstr_buf, 10); return g_numstr_buf; }
/* @fragment CODE1:m184d0:25 */

/* Returns -1, 0 or 1 by the sign of value. */
int math_sign(int value) { if (value < 0) return -1; if (value > 0) return 1; return 0; }
/* @fragment CODE2:m3e340:29 */

/* Returns -1, 0 or 1 by the sign of value. */
int math_sign(int value)
{
    if (value < 0) return -1;
    if (value > 0) return 1;
    return 0;
}
