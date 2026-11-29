/* @modular CODE2 */
/* The save-slot directory service (include/resfiles.h; docs/REFACTOR.md 4.3 pf_dir_*; lane 4.V1): the save slots
   SAVEnn and the work directory as directories of files - made, emptied, checked and copied one into the other.  The
   game's save code (src/game/save/save.c) decides which directory and what a failure means; the directory and
   file calls are here, over the platform's (src/platform/dos/services.c, file.c).  Each function makes the calls
   the game made before it, in its order.  Made in phase 4: no original, no row in the symbol database. */
#include <string.h>
#include "resfiles.h"
#include "pf_file.h"

extern int pf_dir_make(const char *path);
extern int pf_file_open_read(const char *name), pf_file_open_rw(const char *name), pf_file_create(const char *name);
extern void pf_file_delete(const char *name), pf_file_close(int fd);
extern int pf_file_read(void *buf, unsigned count, int fd), pf_file_write(void *buf, unsigned count, int fd);
extern long pf_file_size(const char *name);
extern void *pf_mem_alloc(int size);
extern void pf_mem_free(void *p);

/* Deletes every file of the current directory: the request (drive 0 = current, eleven '?') is built in the
   caller's buffer `request` and handed to the platform. */
void res_dir_delete_files(char *request)
{
    request[0] = 0;
    strncpy(request + 1, "???????????", 11);
    pf_file_delete_fcb(request);
}

/* Goes into the directory `dir` and back: RES_SLOT_OK, RES_SLOT_MISSING when it cannot be entered, RES_SLOT_NO_WAY_BACK
   when ".." fails after it. */
int res_slot_check(const char *dir)
{
    if (pf_dir_change(dir)) return RES_SLOT_MISSING;
    if (pf_dir_change("..")) return RES_SLOT_NO_WAY_BACK;
    return RES_SLOT_OK;
}

/* Deletes every file of the directory `dir` (res_dir_delete_files, the request in `request`): RES_SLOT_OK,
   RES_SLOT_MISSING (nothing deleted) when it cannot be entered, RES_SLOT_NO_WAY_BACK when ".." fails after the
   delete. */
int res_slot_clear(const char *dir, char *request)
{
    if (pf_dir_change(dir)) return RES_SLOT_MISSING;
    res_dir_delete_files(request);
    if (pf_dir_change("..")) return RES_SLOT_NO_WAY_BACK;
    return RES_SLOT_OK;
}

/* Makes the directory `dir` (an existing one is kept) and empties it, as res_slot_clear. */
int res_slot_prepare(const char *dir, char *request)
{
    pf_dir_make(dir);
    return res_slot_clear(dir, request);
}

/* Copies every file of the directory `from` into the directory `to` (a file of the same name there is replaced):
   each file read completely into memory, the destination replaced and written.  Returns 1 when a file cannot be
   read or written (nothing after it is copied), 0 when done or when `from` holds no file. */
int res_slot_copy(const char *from, const char *to)
{
    struct pf_find found; int size, fd; void *buffer; char mask[160], from_path[160], to_path[160];
    strcpy(mask, from);
    strcat(mask, "\\*.*");
    if (!pf_find_open(mask, &found)) return 0;
    do {
        strcpy(from_path, from);
        strcat(from_path, "\\");
        strcat(from_path, found.name);
        size = (int)pf_file_size(from_path);
        fd = pf_file_open_read(from_path);
        if (fd == -1) return 1;
        buffer = pf_mem_alloc(size);
        pf_file_read(buffer, size, fd);
        pf_file_close(fd);
        strcpy(to_path, to);
        strcat(to_path, "\\");
        strcat(to_path, found.name);
        pf_file_delete(to_path);
        pf_file_close(pf_file_create(to_path));
        fd = pf_file_open_rw(to_path);
        if (fd == -1) {
            pf_mem_free(buffer);
            return 1;
        }
        if (pf_file_write(buffer, size, fd) != size) {
            pf_mem_free(buffer);
            pf_file_close(fd);
            return 1;
        }
        pf_file_close(fd);
        pf_mem_free(buffer);
    } while (pf_find_more(&found));
    return 0;
}
