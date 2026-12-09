/* @host */
/* locate.h - where the game's files are (src/app/sdl/locate.c, lane 6.B) */
#ifndef PF_LOCATE_H
#define PF_LOCATE_H
#include <stddef.h>
struct pfl_info { unsigned char on_cd[13]; int drive; char path[96]; };   /* INFO.DAT: drive 0 = A:, -1 none */
enum { PFL_CD_NONE, PFL_CD_DIR, PFL_CD_IMAGE };
int pfl_match(const char *dir, const char *name, char *out, size_t n);
int pfl_resolve(const char *dir, const char *rel, char *out, size_t n);
int pfl_info(const char *gamedir, struct pfl_info *inf);
int pfl_game_ok(const char *dir, char *missing, size_t n);
const char *pfl_find_game(const char *opt, const char *exe_dir, const char *cwd, const char *env, char *report, size_t n);
int pfl_cd_ok(const char *root, const struct pfl_info *inf);
int pfl_find_cd(const char *gamedir, const char *opt, const char *env, char *out, size_t n, char *report, size_t rn);
#endif
