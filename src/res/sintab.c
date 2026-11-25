/* @fragment CODE2:m13810:1 */
#include "c2state.h"
#include "farproc.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2world.h"
/* Loader of the SINTAB resource: trigonometric tables, view metrics, shade table and the tile (wall bitmap) pool.
   Entry points: sintab_load (once at start-up), sintab_free (release of the pool). */

/* Releases the pool block that holds the tile data loaded from SINTAB. */
void sintab_free(void) { mem_free(g_sintab_pool); }

/* Pool block and its size (size is read from the SINTAB file). */
void *g_sintab_pool = 0;
int g_sintab_pool_size = 0;

/* Bump allocator inside the SINTAB pool: returns the address pool + used_bytes and advances the
   running total by size bytes.  Nothing is ever freed individually.  (The address is returned as an int: c2res.h.) */
int sintab_pool_alloc(int size) { static int used = 0; int addr = (int)((char *)g_sintab_pool + used); used += size; return addr; }

/* Note: sintab_pool_alloc is called, not expanded inline, because its counter is a block-scope static
   (the compiler does not inline functions that declare a static variable).

   Reads the whole SINTAB file: the sine/cosine tables, the view metrics, the shade table, and the tile
   bitmaps.  The tile bitmaps are stored in the pool, one entry per tile (each prefixed by a 16-bit size);
   tile k (from 1) is g_tile_data_ptr[k] and its scale table entry 4 k; after a tile is read its pointer is
   advanced by 0x204 bytes (the meaning of that offset is not established); entry 0 repeats tile 1. */
extern struct sintab_masks g_sintab_block_a_part; extern int g_sintab_param1, g_sintab_param2, g_sintab_param3, g_sintab_param4, g_sintab_param5, g_view_scale, g_sintab_param7, g_view_param_a, g_sintab_tile_count, g_sintab_shade_max, g_sintab_param12, g_sintab_pool_size;
void sintab_load(void)
{
    int file, tile, size;
    file = pf_file_open_read("SINTAB");
    g_sintab_block_a = mem_alloc(0x708);
    pf_file_read(g_sintab_block_a, 0x708, file);
    g_sintab_block_a_part.cos_table = (int *)((char *)g_sintab_block_a + 0x168);
    g_sintab_block_b = mem_alloc(0xe10);
    pf_file_read(g_sintab_block_b, 0xe10, file);
    pf_file_read(g->sintab_table_dl, 0x100, file);
    pf_file_read(g->sintab_table_hm, 0x100, file);
    pf_file_read(&g_sintab_param1, 4, file);
    pf_file_read(&g_sintab_param2, 4, file);
    pf_file_read(&g_sintab_param3, 4, file);
    pf_file_read(&g_sintab_param4, 4, file);
    pf_file_read(&g_sintab_param5, 4, file);
    pf_file_read(&g_view_scale, 4, file);
    pf_file_read(&g_sintab_param7, 4, file);
    pf_file_read(&g_view_param_a, 4, file);
    pf_file_read(g_sintab_table_400, 0x400, file);
    pf_file_read(&g_sintab_tile_count, 4, file);
    pf_file_read(&g_sintab_shade_max, 4, file);
    pf_file_read(&g_sintab_param12, 4, file);
    g_shade_table = mem_alloc((g_sintab_shade_max + 1) * 2);
    pf_file_read(g_shade_table, (g_sintab_shade_max + 1) * 2, file);
    pf_file_read(&g_sintab_pool_size, 4, file);
    g_sintab_pool = mem_alloc(g_sintab_pool_size);
    g->view_scale_table[0] = 0;
    for (tile = 1; tile <= g_sintab_tile_count; tile++) {
        size = 0;
        pf_file_read(&size, 2, file);
        g->tile_data_ptr[tile] = (char *)sintab_pool_alloc(size);
        g->view_scale_table[tile] = tile * 4;
        pf_file_read(g->tile_data_ptr[tile], size, file);
        g->tile_data_ptr[tile] += 0x204;
    }
    g->tile_data_ptr[0] = g->tile_data_ptr[1];
    pf_file_close(file);
}
