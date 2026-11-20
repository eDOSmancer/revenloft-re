/* res_host.h - what the resource layer asks of the program above it (docs/REFACTOR.md 4.1 rule 1, phase 3 step 3.13).
   Until step 3.13 the cache and the loaders called the engine by name: res_load the clock for its use stamps and the
   sound system's block loaders, res_release the sound system's block freers, res_font_load the quit-key switch around
   the glyph load, CODE.2 res_load_game_data the sound system's resource type setters.  Now they call the res_host_*
   functions below, which forward to the table of src/res/reshost.c.  The defaults are the defined unregistered state
   and need nothing above res: the use stamps come from the platform's raw tick (pf_ticks), there is no sound system
   (a music or sound-effect block is not loaded - the loaders' result when their device is not ready - and nothing is
   freed; the sound types are not recorded), the quit key counts as disabled and is not switched.  The engine
   registers its functions (sys_register_hooks, src/engine/core/hostreg.c) as the first statement of the program.
   The fatal errors of res go to the platform's pf_host_fatal (include/pf_host.h). */
#ifndef RES_HOST_H
#define RES_HOST_H

struct res_host_ops {
    unsigned (*ticks)(void);                        /* the clock of the use stamps */
    void *(*music_load)(void *header, int fd);      /* resource type 3: a music block */
    void *(*sfx_load)(void *header, int fd);        /* resource type 4: a sound-effect block */
    void (*music_free)(void *block);
    void (*sfx_free)(void *block);
    int (*quit_enabled)(void);                      /* the quit key, switched off while a font is loaded */
    void (*quit_disable)(void);
    void (*quit_enable)(void);
    void (*sfx_set_res_type)(int type);             /* CODE.2: the resource types of the sound groups (INIT) */
    void (*music_set_res_type)(int type);
    void (*music_set_alt_offset)(int offset);
};

/* Takes the non-zero members of ops into the table (a member left 0 keeps what is there; the table is copied). */
extern void res_set_host_ops(const struct res_host_ops *ops);

extern unsigned res_host_ticks(void);
extern void *res_host_music_load(void *header, int fd);
extern void *res_host_sfx_load(void *header, int fd);
extern void res_host_music_free(void *block);
extern void res_host_sfx_free(void *block);
extern int res_host_quit_enabled(void);
extern void res_host_quit_disable(void);
extern void res_host_quit_enable(void);
extern void res_host_sfx_set_res_type(int type);
extern void res_host_music_set_res_type(int type);
extern void res_host_music_set_alt_offset(int offset);

#endif
