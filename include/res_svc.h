/* res_svc.h - the resource layer's file service for the game (docs/REFACTOR.md 6.4, step 3.14; src/res/filesvc.c).
   Pass-throughs of the platform's file functions (link/modular/callmap.txt); the functions both programs have are
   declared per program in c1svc.h / c2svc.h with the types the game gave the platform functions, or locally where a
   game file declares them; this header holds the portable part: the record of a directory search (the layout of
   struct pf_find, include/pf_file.h, which the platform fills) and the save-slot directory calls of CODE.2. */
#ifndef RES_SVC_H
#define RES_SVC_H

struct res_find { char backend[30]; char name[13]; };      /* name: the file found; backend: the platform's search state */
extern int res_find_open(const char *pattern, struct res_find *f);   /* normal files: 1 = found (f->name), 0 = none */
extern int res_find_more(struct res_find *f);              /* the next match: 1 = found, 0 = no more */
extern int res_dir_change(const char *path);               /* 0 = done */
extern void res_file_delete_fcb(const char *request);      /* deletes the files a request names: drive byte (0 =
                                                              current), 11 name bytes with '?' wildcards */

#endif
