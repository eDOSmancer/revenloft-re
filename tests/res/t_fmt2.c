/* Unit test of the file formats on the game's own files, CODE.2, modular-only, data (docs/REFACTOR.md 6.4 step 3.5):
   res/save_fmt.c and res/level_fmt.c on memory buffers holding files the original program wrote (vectors from the game
   directory: the sample save SAVE01\SAVE.DAT, its level file SAVE01\LEV022.DAT, and LEVELS.DAT).
   save       SAVE.DAT read into a struct save_image (the container capacities from the game's own table,
              g_container_types of inventory_data.c) and written again: the same bytes; the values read
   work file  LEV022.DAT read section by section and written again with the level writer: the same bytes from offset
              1 on (byte 0 is never written), the section offsets equal the file's
   LEVELS.DAT every level: header, map, the column list, the 11-byte records (decoded and encoded again: the same
              bytes), scripts, automap and notes: the level's sizes and CRCs of the values read
   The expected file is local (it holds values of the game's files); the checks are equalities with the vectors. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
#include "save_fmt.h"
#include "lev_fmt.h"
extern struct container_type g_container_types[62];

/* the RAM file: a vector, or the output */
static unsigned char *file; static long fsize, fpos, fcap; static int writes;
int pf_file_read(void *p, unsigned n, int fd)
{
    long r = fsize - fpos; if (r > (long)n) r = (long)n; if (r < 0) r = 0;
    memcpy(p, file + fpos, (unsigned)r); fpos += r; return (int)r;
}
int pf_file_write(void *p, unsigned n, int fd)
{
    if (fpos + (long)n > fcap) return 0;
    memcpy(file + fpos, p, n); fpos += n; if (fpos > fsize) fsize = fpos; writes++; return (int)n;
}
long pf_file_seek(long off, int whence, int fd) { fpos = whence == 0 ? off : fpos + off; return fpos; }
static void sink(void *p, int n, int fd) { pf_file_write(p, (unsigned)n, fd); }

static unsigned char *load(const char *dir, const char *name, long *n)
{
    char path[80]; FILE *f; unsigned char *p;
    sprintf(path, "%s%s", dir, name); f = fopen(path, "rb");
    if (!f) { t_line("%s missing", name); *n = 0; return 0; }
    fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET);
    p = malloc((unsigned)*n + 16); fread(p, 1, (unsigned)*n, f); fclose(f);
    return p;
}
static void use(unsigned char *p, long n, long cap) { file = p; fsize = n; fcap = cap; fpos = 0; }

static struct save_image img;
static struct level_header lh;
static unsigned short map[128 * 128];
static unsigned char *wall[128], *door[128]; static short nwall[128], ndoor[128];
static struct placed_object mon[100], fix[450], flo[300];
static unsigned char scripts[LEVEL_SCRIPTS_BYTES], cells[128 * 128], notes[0x800], doors_moving;

int main(int argc, char **argv)
{
    const char *g = argv[argc - 1]; long n, nout; unsigned char *v, *out; int k, t, i, len; short cnt; struct level_writer w;
    out = malloc(0x10000);
    /* ---- SAVE.DAT */
    v = load(g, "SAVE01\\SAVE.DAT", &n);
    if (v) {
        memset(&img, 0, sizeof img);
        for (t = 0; t < SAVE_CONTAINER_TYPES; t++) { img.container_capacity[t] = g_container_types[t].capacity; img.container_listed[t] = 1; }
        use(v, n, n); memcpy(img.name, v, SAVE_NAME_BYTES); save_fmt_read(1, &img, SAVE_NAME, SAVE_END);
        t_line("save size=%ld crc=%08lx read to %ld got=%d,%d,%d", n, t_crc(0, v, (unsigned)n), fpos, img.got_charges, img.got_template[9], img.got_open);
        t_line("  level=%ld pos=%lx,%lx facing=%ld counts=%d,%d,%ld,%d ticks=%lu tod=%lx held=%d/%d missiles=%ld panels=%ld,%ld clock=%ld light=%ld,%ld", img.level, img.party_x, img.party_y, img.facing,
               img.detect_undead, img.detect_enemies, img.see_illusions, img.detect_magic, img.ticks, img.time_of_day, img.held_item, img.held_flag, img.missile_count, img.spellpanel_member[0],
               img.spellpanel_member[1], img.game_clock, img.ambient_level, img.light_boost);
        for (k = 0; k < 4; k++) t_line("  member %d name=%.16s status=%04x hp=%d/%d level=%d,%d,%d xp=%d inv0=%d caster=%d effects=%08x", k, img.party[k].name, img.party[k].status, img.party[k].hp, img.party[k].hp_max,
                                        img.party[k].level[0], img.party[k].level[1], img.party[k].level[2], img.party[k].xp[0], img.party[k].inv[0], img.party[k].caster, img.party[k].effects);
        t_line("  crc flags=%08lx slots=%08lx masks=%08lx charges=%08lx templates=%08lx open=%08lx", t_crc(0, img.quest_flags, SAVE_QUEST_BYTES), t_crc(0, img.container_slots, sizeof img.container_slots),
               t_crc(0, img.container_mask, sizeof img.container_mask), t_crc(0, img.item_charges, SAVE_CHARGES_BYTES), t_crc(0, img.npc_templates, sizeof img.npc_templates), t_crc(0, img.open_container, SAVE_OPEN_BYTES));
        use(out, 0, 0x10000); k = save_fmt_write(1, &img, SAVE_NAME, SAVE_END); nout = fsize;
        t_line("save written returned %d size=%ld crc=%08lx", k, nout, t_crc(0, out, (unsigned)nout));
        t_check("save: written = the file", nout == n && memcmp(out, v, (unsigned)n) == 0, 1);
        free(v);
    }
    /* ---- LEV022.DAT, the work form */
    v = load(g, "SAVE01\\LEV022.DAT", &n);
    if (v) {
        use(v, n, n); level_fmt_seek_work(1); level_fmt_get_header(1, &lh);
        for (k = 0; k < lh.height; k++) level_fmt_get_map_row(1, map + lh.width * k, lh.width);
        for (k = 0; k < lh.width; k++) { nwall[k] = 0; level_fmt_get_count(1, &nwall[k]); wall[k] = malloc(nwall[k] * 10 + 1); if (nwall[k]) level_fmt_get_cell_objects(1, wall[k], nwall[k]); }
        level_fmt_get_byte(1, &doors_moving);
        for (k = 0; k < lh.width; k++) { ndoor[k] = 0; level_fmt_get_count(1, &ndoor[k]); door[k] = malloc(ndoor[k] * 10 + 1); if (ndoor[k]) level_fmt_get_cell_objects(1, door[k], ndoor[k]); }
        level_fmt_get_objects(1, mon, lh.n_monsters); level_fmt_get_count(1, &cnt); level_fmt_get_objects(1, fix, lh.n_fixtures); level_fmt_get_objects(1, flo, lh.n_floor_items);
        level_fmt_get_scripts(1, scripts); level_fmt_skip_automap_size(1); level_fmt_get_automap_cells(1, cells, lh.width * lh.height); len = 0; level_fmt_get_notes_length(1, &len);
        if (len < 0x7ff) level_fmt_get_notes(1, notes, len);
        t_line("work size=%ld crc=%08lx read to %ld: %dx%d monsters=%d fixtures=%d (count %d) floor=%d music=%d sky=%d fog=%d notes=%d", n, t_crc(0, v, (unsigned)n), fpos, lh.width, lh.height,
               lh.n_monsters, lh.n_fixtures, cnt, lh.n_floor_items, lh.music, lh.sky_set, lh.fog_range, len);
        t_line("  crc map=%08lx monsters=%08lx fixtures=%08lx floor=%08lx scripts=%08lx cells=%08lx", t_crc(0, map, lh.width * lh.height * 2), t_crc(0, mon, lh.n_monsters * sizeof mon[0]),
               t_crc(0, fix, lh.n_fixtures * sizeof fix[0]), t_crc(0, flo, lh.n_floor_items * sizeof flo[0]), t_crc(0, scripts, sizeof scripts), t_crc(0, cells, lh.width * lh.height));
        use(out, 0, 0x10000); memset(out, 0, 0x10000);
        level_fmt_begin(&w, 1, sink); level_fmt_put_header(&w, &lh); level_fmt_put_map(&w, map, lh.width, lh.height);
        for (k = 0; k < lh.width; k++) level_fmt_put_cell_list(&w, wall[k], nwall[k]);
        level_fmt_put_byte(&w, &doors_moving);
        for (k = 0; k < lh.width; k++) level_fmt_put_cell_list(&w, door[k], ndoor[k]);
        level_fmt_put_objects(&w, LEVEL_SEC_MONSTERS, mon, lh.n_monsters, 0); level_fmt_put_objects(&w, LEVEL_SEC_FIXTURES, fix, lh.n_fixtures, 1);
        level_fmt_put_objects(&w, LEVEL_SEC_FLOOR_ITEMS, flo, lh.n_floor_items, 0); level_fmt_put_scripts(&w, scripts); level_fmt_put_automap_size(&w, lh.width, lh.height);
        level_fmt_put_automap_cells(&w, cells, lh.width * lh.height); level_fmt_put_notes(&w, notes, len); level_fmt_end(&w); nout = fsize;
        t_line("work written size=%ld crc from 1=%08lx (file %08lx) byte 0: %02x / %02x", nout, t_crc(0, out + 1, (unsigned)nout - 1), t_crc(0, v + 1, (unsigned)n - 1), out[0], v[0]);
        t_check("work file: written = the file from offset 1", nout == n && memcmp(out + 1, v + 1, (unsigned)n - 1) == 0, 1);
        for (k = 0; k < lh.width; k++) { free(wall[k]); free(door[k]); }
        free(v);
    }
    /* ---- LEVELS.DAT */
    v = load(g, "LEVELS.DAT", &n);
    if (v) {
        unsigned long all = 0; int level, bad = 0;
        t_line("levels size=%ld crc=%08lx count=%lu", n, t_crc(0, v, (unsigned)n), fmt_get32(v));
        for (level = 0; level < 32; level++) {
            struct level_file_record r; unsigned char enc[LEVEL_FILE_RECORD_BYTES]; unsigned char entry[10]; long at; int lists = 0, objects; unsigned long c = 0;
            use(v, n, n); level_fmt_seek_pristine(1, level); at = fpos; level_fmt_get_header(1, &lh);
            for (k = 0; k < lh.height; k++) level_fmt_get_map_row(1, map + lh.width * k, lh.width);
            c = t_crc(c, map, lh.width * lh.height * 2);
            for (k = 0; k < lh.width; k++) { cnt = 0; level_fmt_get_count(1, &cnt); for (i = 0; i < cnt; i++) { level_fmt_get_cell_objects(1, entry, 1); c = t_crc(c, entry, 10); lists++; } }
            objects = lh.n_monsters + lh.n_fixtures + lh.n_floor_items;
            for (k = 0; k < objects; k++) {
                long p = fpos; memset(&r, 0, sizeof r); level_fmt_get_record(1, &r); level_fmt_record_encode(&r, enc);
                if (memcmp(enc, v + p, LEVEL_FILE_RECORD_BYTES)) bad++;
                c = t_crc_long(c, r.type); c = t_crc_long(c, r.col_cell); c = t_crc_long(c, r.col_frac); c = t_crc_long(c, r.row_cell); c = t_crc_long(c, r.row_frac); c = t_crc_long(c, r.facing);
            }
            level_fmt_get_scripts(1, scripts); level_fmt_skip_automap_size(1); level_fmt_get_automap_cells(1, cells, lh.width * lh.height); len = 0; level_fmt_get_notes_length(1, &len);
            if (len < 0x7ff) level_fmt_get_notes(1, notes, len);
            c = t_crc(c, scripts, sizeof scripts); c = t_crc(c, cells, lh.width * lh.height);
            { unsigned char hb[LEVEL_HEADER_BYTES]; level_fmt_header_encode(&lh, hb); if (memcmp(hb, v + at, LEVEL_HEADER_BYTES)) bad++; }
            t_line("level %2d at %6lx..%6lx %3dx%-3d lists=%-4d monsters=%-3d fixtures=%-3d floor=%-3d music=%d notes=%d crc=%08lx", level, at, fpos, lh.width, lh.height, lists, lh.n_monsters, lh.n_fixtures,
                   lh.n_floor_items, lh.music, len, c);
            all = t_crc_long(all, (long)c);
        }
        t_line("levels crc=%08lx", all);
        t_check("levels: headers and records encode to the file's bytes", bad, 0);
        free(v);
    }
    return t_done();
}
