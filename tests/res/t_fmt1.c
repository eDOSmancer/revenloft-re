/* Unit test of the record formats, CODE.2, modular-only (docs/REFACTOR.md 6.4 step 3.5): res/record_fmt.c, res/save_fmt.c,
   res/level_fmt.c on memory buffers, with synthetic records and files (no game data).
   records     party member, placed object, level header: for records filled with seeded bytes the encoded bytes are
               the record's memory bytes (the original wrote the records as blocks: the formats are the memory layout of
               its packed structures; this property is what ties the codecs to the files the original wrote) and decode
               gives the record back; the 11-byte LEVELS.DAT record against its fields
   save        save_fmt_write of an image of seeded values to a RAM file, save_fmt_read of it into a second image
               (the same values), the file calls (lengths) and the file CRC; reads of the file cut short keep the
               image's values for the bytes the file does not have
   level       a level written with the level writer to a RAM file (section offsets, size, CRC) and read back with
               the readers into the same values
   No reference test prints these values (the functions are new): what certifies them are the checks, each an
   equality with an independent construction - the memory bytes of the original's packed records (which it wrote and
   read as blocks), the save file put together block by block after docs/REFACTOR.md A.1 from the image's memory
   bytes, the values read back.  The printed CRCs pin the rest (file calls, cut reads) against later changes. */
/* covers: fmt_object_encode fmt_object_decode */
/* branch-review: fmt_object_encode CODE2 (4.H1)
 *   source: src/res/record_fmt.c at phase3; case ids of tests/expected/code2/fmt1.txt
 *   none:   straight-line code (each field put at its offset) - records (seeded records: encoded bytes = the memory bytes, bad=0)
 *   mutate-branches: 0 of 0 killed (CONFIG=modular; no conditional jump)
 */
/* branch-review: fmt_object_decode CODE2 (4.H1)
 *   source: src/res/record_fmt.c at phase3; case ids of tests/expected/code2/fmt1.txt
 *   none:   straight-line code (each field got from its offset) - records (decode gives the record back, bad=0)
 *   mutate-branches: 0 of 0 killed (CONFIG=modular; no conditional jump)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
#include "save_fmt.h"
#include "lev_fmt.h"

/* the RAM file */
static unsigned char file[0x9000]; static long fsize, fpos; static char calls[2000];
static void logc(char k, long n) { if (strlen(calls) < sizeof calls - 12) sprintf(calls + strlen(calls), "%c%ld ", k, n); }
int pf_file_read(void *p, unsigned n, int fd)
{
    long r = fsize - fpos; if (r > (long)n) r = (long)n; if (r < 0) r = 0;
    memcpy(p, file + fpos, (unsigned)r); fpos += r; logc('r', (long)n); return (int)r;
}
int pf_file_write(void *p, unsigned n, int fd)
{
    if (fpos + (long)n > (long)sizeof file) return 0;
    memcpy(file + fpos, p, n); fpos += n; if (fpos > fsize) fsize = fpos; logc('w', (long)n); return (int)n;
}
long pf_file_seek(long off, int whence, int fd) { fpos = whence == 0 ? off : fpos + off; logc('s', off); return fpos; }
static void sink(void *p, int n, int fd) { pf_file_write(p, (unsigned)n, fd); }

static void fill(void *p, unsigned n) { unsigned char *b = p; while (n--) *b++ = (unsigned char)t_rand(); }

static struct save_image a, b;

int main(void)
{
    static struct party_member m, m2; static struct placed_object o, o2; static struct level_header h, h2; struct level_file_record r, r2;
    static unsigned char buf[0x300]; int k, i, bad;
    t_seed(35);
    /* ---- records */
    for (k = bad = 0; k < 200; k++) {
        fill(&m, sizeof m); fmt_member_encode(&m, buf); if (memcmp(buf, &m, FMT_MEMBER_SIZE)) bad |= 1;
        fmt_member_decode(buf, &m2); if (memcmp(&m, &m2, sizeof m)) bad |= 2;
        fill(&o, sizeof o); fmt_object_encode(&o, buf); if (memcmp(buf, &o, FMT_OBJECT_SIZE)) bad |= 4;
        fmt_object_decode(buf, &o2); if (memcmp(&o, &o2, sizeof o)) bad |= 8;
        fill(&h, sizeof h); level_fmt_header_encode(&h, buf); if (memcmp(buf, &h, LEVEL_HEADER_BYTES)) bad |= 16;
        level_fmt_header_decode(buf, &h2); if (memcmp(&h, &h2, sizeof h)) bad |= 32;
    }
    t_line("records sizes member=%u object=%u header=%u bad=%d", (unsigned)sizeof m, (unsigned)sizeof o, (unsigned)sizeof h, bad);
    t_check("records: encode = memory bytes, decode = record", bad, 0);
    r.type = 0x1234; r.col_cell = -2; r.col_frac = 0x5678; r.row_cell = 7; r.row_frac = (short)0x9abc; r.facing = 0xde;
    level_fmt_record_encode(&r, buf); level_fmt_record_decode(buf, &r2);
    t_hex("record11", buf, LEVEL_FILE_RECORD_BYTES);
    t_check("record11 round trip", r2.type == r.type && r2.col_cell == r.col_cell && r2.col_frac == r.col_frac && r2.row_cell == r.row_cell && r2.row_frac == r.row_frac && r2.facing == r.facing, 1);

    /* ---- save */
    fill(&a, (unsigned)((char *)&a.charges_buffer - (char *)&a) + 2 * 4); a.missile_count = 3; a.charges_buffer = a.template_buffer = 0;
    for (k = 0; k < SAVE_CONTAINER_TYPES; k++) { a.container_capacity[k] = (unsigned char)(k % 5); a.container_listed[k] = 1; }
    calls[0] = 0; fsize = fpos = 0; k = save_fmt_write(1, &a, SAVE_NAME, SAVE_END);
    t_line("save.write returned %d size=%ld crc=%08lx calls crc=%08lx", k, fsize, t_crc(0, file, (unsigned)fsize), t_crc(0, calls, strlen(calls)));
    t_line("  calls %.200s", calls);
    { /* the same file built from the image by hand, after A.1 (little-endian fields, records as their memory bytes) */
      static unsigned char want[0x9000]; long n = 0; int t, s;
#define B(p, len) (memcpy(want + n, (p), (len)), n += (len))
      B(a.name, 0x32); B(a.quest_flags, 0x20); B(&a.level, 4); B(&a.party_x, 4); B(&a.party_y, 4); B(&a.facing, 4); B(&a.detect_undead, 2); B(&a.detect_enemies, 2);
      B(&a.see_illusions, 4); B(&a.detect_magic, 2); B(&a.ticks, 4); B(&a.time_of_day, 4); B(&a.held_item, 2); B(&a.held_flag, 1); B(a.party, 0x920); B(&a.missile_count, 4);
      B(a.missiles, 3 * 0x16); B(a.spellpanel_member, 8); B(&a.game_clock, 4);
      for (t = s = 0; t < SAVE_CONTAINER_TYPES; s += a.container_capacity[t], t++) { B(a.container_slots + s, a.container_capacity[t] * 2); B(&a.container_mask[t], 1); }
      B(&a.ambient_level, 4); B(&a.light_boost, 4); B(a.item_charges, 15); B(a.npc_templates, 0x16d0); B(a.open_container, 16);
#undef B
      t_check("save.write = the blocks of A.1", n == fsize && memcmp(want, file, (unsigned)n) == 0, 1); }
    { static unsigned char first[0x9000]; long n1 = fsize, c; static const long cutat[4] = { 0x77 + 0x300, -1, -2, -3 }; long tail = n1 - 16 - 0x16d0 - 15;
      memcpy(first, file, (unsigned)n1);
      memcpy(&b, &a, sizeof b); fill(&b.name, (unsigned)((char *)&b.got_charges - (char *)b.name)); for (k = 0; k < SAVE_CONTAINER_TYPES; k++) { b.container_capacity[k] = a.container_capacity[k]; b.container_listed[k] = 1; }
      calls[0] = 0; fpos = 0; save_fmt_read(1, &b, SAVE_NAME, SAVE_END);
      t_line("save.read calls crc=%08lx got=%d,%d,%d", t_crc(0, calls, strlen(calls)), b.got_charges, b.got_template[9], b.got_open);
      memcpy(b.name, a.name, sizeof b.name); fsize = fpos = 0; save_fmt_write(1, &b, SAVE_NAME, SAVE_END);
      t_check("save.read: the image back (written again: the same file)", fsize == n1 && memcmp(first, file, (unsigned)n1) == 0, 1);
      for (k = 0; k < 4; k++) {   /* cut: inside the party, after the charges, inside template 4, before the open container */
          c = cutat[k] >= 0 ? cutat[k] : cutat[k] == -1 ? tail + 15 : cutat[k] == -2 ? tail + 15 + 0x248 * 4 + 9 : n1 - 16;
          memcpy(&b, &a, sizeof b); for (i = 0; i < 4; i++) b.party[i].hp = (short)(1000 + i); b.npc_templates[4].hp = 99; b.open_container[1].item = 55; b.item_charges[3] = 0x77;
          memcpy(file, first, (unsigned)n1); fsize = c; fpos = 0; save_fmt_read(1, &b, SAVE_NAME, SAVE_END);
          t_line("save.cut.%d at %ld got=%d,%d,%d,%d hp=%d,%d,%d,%d template4.hp=%d open1=%d charge3=%02x", k, c, b.got_charges, b.got_template[3], b.got_template[4], b.got_open,
                 b.party[0].hp, b.party[1].hp, b.party[2].hp, b.party[3].hp, b.npc_templates[4].hp, b.open_container[1].item, b.item_charges[3]);
      }
    }

    /* ---- level */
    { static struct level_header lh, lh2; static unsigned short map[8 * 6], map2[8 * 6]; static struct placed_object mon[3], fix[2], fl[4], mon2[3], fix2[2], fl2[4];
      static unsigned char scripts[LEVEL_SCRIPTS_BYTES], scripts2[LEVEL_SCRIPTS_BYTES], cells[48], cells2[48], notes[40], notes2[40], list[3 * 10], list2[3 * 10], doors_moving = 1, dm2;
      struct level_writer w; short cnt; int len;
      fill(&lh, sizeof lh); lh.width = 8; lh.height = 6; lh.n_monsters = 3; lh.n_fixtures = 2; lh.n_floor_items = 4;
      fill(map, sizeof map); fill(mon, sizeof mon); fill(fix, sizeof fix); fill(fl, sizeof fl); fill(scripts, sizeof scripts); fill(cells, sizeof cells); fill(notes, sizeof notes); fill(list, sizeof list);
      memset(file, 0, sizeof file); calls[0] = 0; fsize = fpos = 0;
      level_fmt_begin(&w, 1, sink); level_fmt_put_header(&w, &lh); level_fmt_put_map(&w, map, 8, 6);
      for (k = 0; k < 8; k++) level_fmt_put_cell_list(&w, list, k == 2 ? 3 : 0);
      level_fmt_put_byte(&w, &doors_moving);
      for (k = 0; k < 8; k++) level_fmt_put_cell_list(&w, list, k == 5 ? 1 : 0);
      level_fmt_put_objects(&w, LEVEL_SEC_MONSTERS, mon, 3, 0); level_fmt_put_objects(&w, LEVEL_SEC_FIXTURES, fix, 2, 1); level_fmt_put_objects(&w, LEVEL_SEC_FLOOR_ITEMS, fl, 4, 0);
      level_fmt_put_scripts(&w, scripts); level_fmt_put_automap_size(&w, 8, 6); level_fmt_put_automap_cells(&w, cells, 48); level_fmt_put_notes(&w, notes, 40); level_fmt_end(&w);
      t_line("level.write size=%ld crc=%08lx calls crc=%08lx", fsize, t_crc(0, file, (unsigned)fsize), t_crc(0, calls, strlen(calls)));
      t_hex("  offsets", file + 1, 28);
      fpos = 0; level_fmt_seek_work(1); level_fmt_get_header(1, &lh2);
      for (k = 0; k < 6; k++) level_fmt_get_map_row(1, map2 + 8 * k, 8);
      for (k = 0; k < 8; k++) { cnt = 0; level_fmt_get_count(1, &cnt); if (cnt) level_fmt_get_cell_objects(1, list2, cnt); }
      level_fmt_get_byte(1, &dm2);
      for (k = 0; k < 8; k++) { cnt = 0; level_fmt_get_count(1, &cnt); if (cnt) level_fmt_get_cell_objects(1, list2, cnt); }
      level_fmt_get_objects(1, mon2, 3); level_fmt_get_count(1, &cnt); level_fmt_get_objects(1, fix2, 2); level_fmt_get_objects(1, fl2, 4);
      level_fmt_get_scripts(1, scripts2); level_fmt_skip_automap_size(1); level_fmt_get_automap_cells(1, cells2, 48); len = 0; level_fmt_get_notes_length(1, &len); level_fmt_get_notes(1, notes2, len);
      t_check("level.read: the same values", !memcmp(&lh, &lh2, sizeof lh) && !memcmp(map, map2, sizeof map) && !memcmp(mon, mon2, sizeof mon) && !memcmp(fix, fix2, sizeof fix) && !memcmp(fl, fl2, sizeof fl)
              && !memcmp(scripts, scripts2, sizeof scripts) && !memcmp(cells, cells2, sizeof cells) && !memcmp(notes, notes2, sizeof notes) && !memcmp(list, list2, 10) && dm2 == 1 && cnt == 2 && len == 40, 1);
      /* the pristine form: the index of LEVELS.DAT */
      memset(file, 0, 64); fmt_put32(file, 32); fmt_put32(file + 4 + 4 * 3, 0x200); fsize = 0x300; fpos = 0; calls[0] = 0;
      level_fmt_seek_pristine(1, 3); t_line("level.pristine position=%lx calls %s", fpos, calls);
    }
    return t_done();
}
