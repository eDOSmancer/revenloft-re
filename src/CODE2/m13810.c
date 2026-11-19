/* @fragment CODE2:m13810:1 */
#include "farproc.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2world.h"
/* Loader of the SINTAB resource: trigonometric tables, view metrics, shade table and the tile (wall bitmap) pool.
   Entry points: sintab_load (once at start-up), sintab_free (release of the pool). */

/* Releases the pool block that holds the tile data loaded from SINTAB. */
extern void mem_free(void *); extern void *g_sintab_pool;
void sintab_free(void) { mem_free(g_sintab_pool); }

/* Pool block and its size (size is read from the SINTAB file). */
void *g_sintab_pool = 0;
int g_sintab_pool_size = 0;

#define g_sintab_pool (*(int *)&g_sintab_pool)
/* Bump allocator inside the SINTAB pool: returns the address pool + used_bytes and advances the
   running total by size bytes.  Nothing is ever freed individually. */
int sintab_pool_alloc(int size) { static int used = 0; int addr = g_sintab_pool + used; used += size; return addr; }

#undef g_sintab_pool
#define g_sintab_pool (*(char **)&g_sintab_pool)
/* Note: sintab_pool_alloc is called, not expanded inline, because its counter is a block-scope static
   (the compiler does not inline functions that declare a static variable).

   Reads the whole SINTAB file: the sine/cosine tables, the view metrics, the shade table, and the tile
   bitmaps.  The tile bitmaps are stored in the pool, one entry per tile (each prefixed by a 16-bit size);
   the per-tile pointer table starts at g_tile_data_ptr + 4; after a tile is read its pointer is
   advanced by 0x204 bytes (the meaning of that offset is not established). */
extern int pf_file_open_read(char *); extern void *mem_alloc(int); extern void pf_file_read(void *, unsigned, int), pf_file_close(int);
extern int g_tile_data_ptr;
#define g_scaler_code_1 (*(int *)((char *)&g_tile_data_ptr + 4)) /* STANDIN: view of the second word of the tile pointer table, exists only to reproduce the original code generation */
extern char *g_sintab_block_a, *g_sintab_block_a_part, *g_sintab_block_b, *g_shade_table; extern char g_sintab_table_dl[], g_sintab_table_hm[], g_sintab_table_400[]; extern int g_sintab_param1, g_sintab_param2, g_sintab_param3, g_sintab_param4, g_sintab_param5, g_view_scale, g_sintab_param7, g_view_param_a, g_sintab_tile_count, g_sintab_shade_max, g_sintab_param12, g_sintab_pool_size, g_view_scale_table, g_tile_data_ptr;
void sintab_load(void)
{
    int file, tile, off, size; char *data;
    file = pf_file_open_read("SINTAB");
    g_sintab_block_a = mem_alloc(0x708);
    pf_file_read(g_sintab_block_a, 0x708, file);
    g_sintab_block_a_part = g_sintab_block_a + 0x168;
    g_sintab_block_b = mem_alloc(0xe10);
    pf_file_read(g_sintab_block_b, 0xe10, file);
    pf_file_read(g_sintab_table_dl, 0x100, file);
    pf_file_read(g_sintab_table_hm, 0x100, file);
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
    g_view_scale_table = 0;
    tile = 0;
    if (g_sintab_tile_count > 0) {
        off = 4;
        do {
            size = 0;
            pf_file_read(&size, 2, file);
            data = (char *)sintab_pool_alloc(size);
            *(char **)((char *)&g_tile_data_ptr + off) = data;
            *(int *)((char *)&g_view_scale_table + off) = off;
            tile++;
            pf_file_read(data, size, file);
            data = *(char **)((char *)&g_tile_data_ptr + off);
            off += 4;
            data += 0x204;
            *(char **)((char *)&g_tile_data_ptr + off - 4) = data;
        } while (tile < g_sintab_tile_count);
    }
    g_tile_data_ptr = g_scaler_code_1;
    pf_file_close(file);
}

#undef g_sintab_pool
