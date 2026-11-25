/* @modular CODE2 */
/* Small files of the game of CODE.2 (include/resfiles.h; lane 4.V1): GAME.OPT (the option bytes as one block), the
   automap text file AUTOMAPS\AUTOnnn.MAP and the dialogue scripts of the resource files.  The game applies and edits
   the contents (src/game/ui/menu.c, automap.c, src/game/script/dialogue.c); the file calls are here, the same the game
   made before, in its order.  Made in phase 4: no original, no row in the symbol database. */
#include "resfiles.h"
#include "c2res.h"

extern int pf_file_open_read(const char *name), pf_file_open_rw(const char *name), pf_file_create(const char *name);
extern void pf_file_delete(const char *name), pf_file_close(int fd);
extern int pf_file_read(void *buf, unsigned count, int fd), pf_file_write(void *buf, unsigned count, int fd);
extern void pf_file_seek_entry(int index, int fd);

/* Replaces the file `name` by an empty one and opens it for writing: the handle, or -1. */
static int replace(const char *name)
{
    pf_file_delete(name);
    pf_file_close(pf_file_create(name));
    return pf_file_open_rw(name);
}

/* Reads the option bytes of the file `name` into `options`; returns 0 (and reads nothing) when the file does not
   exist. */
int res_options_read(const char *name, unsigned char *options)
{
    int fd = pf_file_open_read(name);
    if (fd == -1) return 0;
    pf_file_read(options, RES_OPTIONS_BYTES, fd);
    pf_file_close(fd);
    return 1;
}

/* Writes the option bytes to the file `name`, replacing it; returns -1 when the new file cannot be opened. */
int res_options_write(const char *name, const unsigned char *options)
{
    int fd = replace(name);
    if (fd == -1) return -1;
    pf_file_write((void *)options, RES_OPTIONS_BYTES, fd);
    pf_file_close(fd);
    return 0;
}

/* The automap text file: replaced and opened for writing (the handle, or -1), written line by line by the automap's
   printer code (automap_print), closed. */
int res_automap_create(const char *name) { return replace(name); }
void res_automap_close(int fd) { pf_file_close(fd); }

/* Reads dialogue script `entry` of the resource group `group` into `words`: a 16-bit word count, then that many
   words. */
void res_script_load(int group, int entry, void *words)
{
    int count = 0, fd = res_group_file(group);
    pf_file_seek_entry(entry, fd);
    pf_file_read(&count, 2, fd);
    pf_file_read(words, count * 2, fd);
}
