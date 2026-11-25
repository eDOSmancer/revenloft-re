/* res_svc.h - the resource layer's file service for the game (docs/REFACTOR.md 6.4, step 3.14): the record of a
   directory search, with the layout of struct pf_find (include/pf_file.h, which the platform fills; test svc checks
   it).  The pass-throughs of src/res/filesvc.c / slotsvc.c that used it were deleted by lane 4.V5 (no caller: the
   save-slot directory service of src/res/slotdir.c, lane 4.V1, calls the platform). */
#ifndef RES_SVC_H
#define RES_SVC_H

struct res_find { char backend[30]; char name[13]; };      /* name: the file found; backend: the platform's search state */

#endif
