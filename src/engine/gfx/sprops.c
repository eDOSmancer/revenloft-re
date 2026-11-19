/* @modular CODE1 CODE2 */
/* The engine's side of the sprite-set loader of res (res_sprite_load, lzss_put_byte, src/res/sprite.c): the loader
   decodes the sprites and calls these two hooks instead of reaching into the engine and the video code by name.
     progress  at each point where the loader polled the quit key (before each raw / run-length sprite, after each
               LZSS row): the engine polls it (sys_poll_quit), so a quit request is still seen while a set loads
     store     each unpacked sprite in chunky form (index, bytes, buffer, set, key colour): the engine converts it
               into the planar form of the screen inside the set (gfx_sprite_store_chunky)
   The hooks are registered by this definition (a static initialiser: the loader works before any start-up code has
   run, and the order of calls is the one the loader had with the calls written out).  The table lies in the code
   segment, so that the data layout of the program (and of the relinked test programs) does not move. */
extern void sys_poll_quit(void), gfx_sprite_store_chunky(int, int, unsigned char *, void *, int);
struct res_sprite_ops { void (*progress)(void); void (*store)(int index, int bytes, unsigned char *chunky, void *set, int key); };
struct res_sprite_ops __based(__segname("_CODE")) g_res_sprite_ops = { sys_poll_quit, gfx_sprite_store_chunky };
