/* @modular CODE1 CODE2 */
/* The resource layer's file service for the game (docs/REFACTOR.md 6.4, step 3.14; 4.1 rule 2: files reach the game
   from res).  The game calls these instead of the platform's file functions (include/pf_file.h, c1pf.h / c2pf.h);
   each is a pass-through: it hands the platform function the caller's arguments unchanged and returns its result.
   link/modular/callmap.txt lists every pair; gate b (tools/refactor/lediff.py --callmap) verifies from the linked
   code that each function here is exactly `jmp P` or `push` x k, `call P`, `add esp, 4k`, `ret` and counts a call of
   it as a call of P, so a game function whose only change is the call target stays equivalent.
   Declared for the callers in include/c1svc.h / c2svc.h and res_svc.h (the record of a directory search); the game
   files that declare a function locally keep the type they gave the platform function.  The prototypes here are the
   stack's view - every argument one dword (int or pointer), the result in EAX - so that the compiler re-pushes the
   argument words as they are (a char or short parameter would be extended again); the functions are compiled with
   -3s -ox -s.  Phase 4 replaces the pass-throughs by readers / writers per file kind (options, automap, the save
   slot directory, CHARS, INIT; docs/REFACTOR.md 6.4, "Phase 3 exit"). */

extern int pf_file_open_read(void *name), pf_file_open_rw(void *name), pf_file_create(void *name);
extern void pf_file_delete(void *name), pf_file_close(int fd);
extern int pf_file_read(void *buf, int count, int fd), pf_file_seek(int pos, int whence, int fd);

int res_file_open_read(void *name) { return pf_file_open_read(name); }
int res_file_open_rw(void *name) { return pf_file_open_rw(name); }
int res_file_create(void *name) { return pf_file_create(name); }
void res_file_delete(void *name) { pf_file_delete(name); }
void res_file_close(int fd) { pf_file_close(fd); }
int res_file_read(void *buf, int count, int fd) { return pf_file_read(buf, count, fd); }
int res_file_seek(int pos, int whence, int fd) { return pf_file_seek(pos, whence, fd); }
/* @modular CODE2 */
extern int pf_file_write(void *buf, int count, int fd), pf_file_size(void *name);
extern void pf_file_seek_entry(int index, int fd);
extern int pf_dir_make(void *path), pf_dir_change(void *path);
extern int pf_find_open(void *pattern, void *find), pf_find_more(void *find);
extern void pf_file_delete_fcb(void *request);

int res_file_write(void *buf, int count, int fd) { return pf_file_write(buf, count, fd); }
int res_file_size(void *name) { return pf_file_size(name); }
void res_file_seek_entry(int index, int fd) { pf_file_seek_entry(index, fd); }
int res_dir_make(void *path) { return pf_dir_make(path); }
int res_dir_change(void *path) { return pf_dir_change(path); }
int res_find_open(void *pattern, void *find) { return pf_find_open(pattern, find); }
int res_find_more(void *find) { return pf_find_more(find); }
void res_file_delete_fcb(void *request) { pf_file_delete_fcb(request); }
