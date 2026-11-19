/* @modular CODE1 */
/* The resource cache's reclaim hook of the allocator (mem_alloc, src/platform/dos/mem.c): when malloc fails, mem_alloc
   calls g_mem_reclaim(stage) and retries; stage starts at 0 and is advanced by mem_alloc each time the hook returns 0,
   and the failure at stage 2 is fatal (mem_fatal_error).  The hook first releases the least recently used unlocked
   resource (res_evict_lru(1): return 1, the stage stays); when there is none it makes room by the stage's step:
     stage 0   unlock all resources but the UI font (res_unlock_all_but_font)
     stage 1   CODE.1: release everything and reload the UI font (res_reload_ui_font);
               CODE.2: release everything (res_release_all)
   and returns 0.  The cache registers it by this definition (a static initialiser, so that mem_alloc sees it from the
   first allocation on, as it saw the calls written out before); the pointer lies in the code segment, so that the
   data layout does not move. */
extern int res_evict_lru(int); extern void res_unlock_all_but_font(void), res_reload_ui_font(void);
int res_mem_reclaim(int stage)
{
    if (res_evict_lru(1)) return 1;
    if (stage == 0) res_unlock_all_but_font();
    else if (stage == 1) res_reload_ui_font();
    return 0;
}
int (* __based(__segname("_CODE")) g_mem_reclaim)(int stage) = res_mem_reclaim;
/* @modular CODE2 */
extern int res_evict_lru(int); extern void res_unlock_all_but_font(void), res_release_all(void);
int res_mem_reclaim(int stage)
{
    if (res_evict_lru(1)) return 1;
    if (stage == 0) res_unlock_all_but_font();
    else if (stage == 1) res_release_all();
    return 0;
}
int (* __based(__segname("_CODE")) g_mem_reclaim)(int stage) = res_mem_reclaim;
