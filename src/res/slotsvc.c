/* @modular CODE2 */
/* The resource layer's save-slot directory calls for the game of CODE.2 (docs/REFACTOR.md 6.4, step 3.14; 4.3
   pf_dir_*): directory search, change of directory and the FCB delete of the save slot code (save.c), over the
   platform's services (src/platform/dos/services.c).  Pass-throughs as in filesvc.c (see there: the stack's view of
   every prototype, no header, link/modular/callmap.txt, verified by gate b); declared for the callers in
   include/res_svc.h.  Phase 4: a save-slot directory service (copy, clear, list a slot) - src/res/slotdir.c (lane 4.V1); the game calls
   none of these any more, they stay for the test svc of the pass-throughs. */
extern int pf_dir_change(void *path);
extern int pf_find_open(void *pattern, void *find), pf_find_more(void *find);
extern void pf_file_delete_fcb(void *request);
int res_dir_change(void *path) { return pf_dir_change(path); }
int res_find_open(void *pattern, void *find) { return pf_find_open(pattern, find); }
int res_find_more(void *find) { return pf_find_more(find); }
void res_file_delete_fcb(void *request) { pf_file_delete_fcb(request); }
