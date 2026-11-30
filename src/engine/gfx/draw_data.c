/* @modular CODE1 */
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
#include "c1res.h"
#include "vmode.h"
#include "pfcodes.h"
#pragma pack(1)
#pragma pack()
#pragma pack()
/* @fragment CODE1:m164b0:29 */

/* Module data (graphics state record, clip record stack and its depth counter). */
int g_dos_error_code = 0;   /* type from another module's declaration */
struct video_mode g_vmode = { 0 };
/* @modular CODE2 */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2pf.h"
#include "c2res.h"
/* @fragment CODE2:m390d0:29 */

/* Module data (graphics state). */
/* the video state record: g_vmode, src/engine/gfx/vstate.c (include/c2state.h, lane 4.A1) */
/* @fragment CODE1:m164b0:30 CODE2:m390d0:30 */
struct CLIP_INFO g_clip_rec_stack[4] = { 0 };
int g_clip_rec_depth = 0;
/* @fragment CODE1:m164b0:31 */
#include "sizes.h"
/* @fragment CODE2:m390d0:31 */

