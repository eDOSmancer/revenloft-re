/* @modular CODE1 CODE2 */
/* The resource layer's table of what it asks of the program above it (include/res_host.h; docs/REFACTOR.md 4.1
   rule 1, 6.4 step 3.13): the clock of the cache's use stamps, the sound system's block loaders and freers, the quit
   key switch of the font loader and (CODE.2) the sound resource types read from INIT.  The defaults need nothing
   above res: the platform's raw tick, no sound system (no block loaded, nothing freed, the types not recorded), the
   quit key disabled and not switched.  The engine registers its functions (sys_register_hooks,
   src/engine/core/hostreg.c) as the first statement of CODE.1 main / CODE.2 game_init, before the first resource is
   loaded.  Made in phase 3: no original. */
#include "res_host.h"

extern unsigned pf_ticks(void);

static void *host_no_block(void *header, int fd) { (void)header; (void)fd; return 0; }
static void host_free_nothing(void *block) { (void)block; }
static int host_quit_disabled(void) { return 0; }
static void host_nothing(void) { }
static void host_ignore_value(int value) { (void)value; }

static struct res_host_ops host_table = {
    pf_ticks, host_no_block, host_no_block, host_free_nothing, host_free_nothing,
    host_quit_disabled, host_nothing, host_nothing, host_ignore_value, host_ignore_value, host_ignore_value
};

void res_set_host_ops(const struct res_host_ops *ops)
{
    if (ops->ticks) host_table.ticks = ops->ticks;
    if (ops->music_load) host_table.music_load = ops->music_load;
    if (ops->sfx_load) host_table.sfx_load = ops->sfx_load;
    if (ops->music_free) host_table.music_free = ops->music_free;
    if (ops->sfx_free) host_table.sfx_free = ops->sfx_free;
    if (ops->quit_enabled) host_table.quit_enabled = ops->quit_enabled;
    if (ops->quit_disable) host_table.quit_disable = ops->quit_disable;
    if (ops->quit_enable) host_table.quit_enable = ops->quit_enable;
    if (ops->sfx_set_res_type) host_table.sfx_set_res_type = ops->sfx_set_res_type;
    if (ops->music_set_res_type) host_table.music_set_res_type = ops->music_set_res_type;
    if (ops->music_set_alt_offset) host_table.music_set_alt_offset = ops->music_set_alt_offset;
}

unsigned res_host_ticks(void) { return host_table.ticks(); }
void *res_host_music_load(void *header, int fd) { return host_table.music_load(header, fd); }
void *res_host_sfx_load(void *header, int fd) { return host_table.sfx_load(header, fd); }
void res_host_music_free(void *block) { host_table.music_free(block); }
void res_host_sfx_free(void *block) { host_table.sfx_free(block); }
int res_host_quit_enabled(void) { return host_table.quit_enabled(); }
void res_host_quit_disable(void) { host_table.quit_disable(); }
void res_host_quit_enable(void) { host_table.quit_enable(); }
void res_host_sfx_set_res_type(int type) { host_table.sfx_set_res_type(type); }
void res_host_music_set_res_type(int type) { host_table.music_set_res_type(type); }
void res_host_music_set_alt_offset(int offset) { host_table.music_set_alt_offset(offset); }
