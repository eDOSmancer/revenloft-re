/* @modular CODE1 CODE2 */
/* The engine's side of the sprite-set loader of res (res_sprite_load, lzss_put_byte, src/res/sprite.c): the loader
   decodes the sprites and calls these two hooks instead of reaching into the engine and the video code by name.
     progress  at each point where the loader polled the quit key (before each raw / run-length sprite, after each
               LZSS row): the engine polls it (sys_poll_quit), so a quit request is still seen while a set loads
     store     each unpacked sprite in chunky form (index, bytes, buffer, set, key colour): the engine converts it
               into the planar form of the screen inside the set (pf_video_sprite_store_chunky)
   The hooks are registered by this definition (a static initialiser: the loader works before any start-up code has
   run, and the order of calls is the one the loader had with the calls written out). */
extern void sys_poll_quit(void), pf_video_sprite_store_chunky(unsigned, unsigned, unsigned char *, unsigned char *, unsigned);   /* the type of c1gfx.h / c2gfx.h: this file serves both programs and includes no program header */
struct res_sprite_ops { void (*progress)(void); void (*store)(int index, int bytes, unsigned char *chunky, void *set, int key); };
/* the store hook's view of pf_video_sprite_store_chunky (the loader's int / void * words; the routine's unsigned /
   unsigned char *: the same dwords) */
struct res_sprite_ops g_res_sprite_ops = { sys_poll_quit, (void (*)(int, int, unsigned char *, void *, int))pf_video_sprite_store_chunky };
