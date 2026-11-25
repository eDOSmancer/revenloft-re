/* @modular CODE2 */
/* Word-wrapped text output (docs/REFACTOR.md 4.6, engine/gfx/text.c), used by the dialogues, the cut-scene captions
   and the item texts.  Moved here from src/game/script/dialogue.c by lane 4.M1 (engine code in a game file,
   docs/refactor/reclass.csv); compiled with that module's options (m23f70, link/modular/CODE2/order.txt). */
#include "c2text.h"

/* gfx_draw_text_wrapped: print `text` word-wrapped to max_width in `font`, one line after the other.  x is advanced by
   line_step per line, y stays; with centred == 1 each line is
   centred in the 0x140 wide screen instead.  The text is cut in place (a 0 is written at each line end and restored).
   A byte 1 in the text ends a line like a 0 ends the text (B067).  Returns the number of lines printed. */
int gfx_draw_text_wrapped(int centred, int x, int y, int line_step, int max_width, char *text, int font)
{
    int lines, space_width, line_width, word_width, line_done;
    char *line_end, *scan, saved_char;
    lines = 0; line_done = 0; space_width = 0;
    if (*text) {
        line_end = text;
        for (;;) {
            if (line_done) {
                saved_char = *line_end;
                *line_end = 0;
                if (centred == 1) text_draw_centred(x, 0, 0x140, text, font);
                else text_draw_at(x, y, text, font);
                lines++;
                if (saved_char == 0) break;
                x += line_step;
                line_done = 0;
                space_width = 0;
                *line_end = saved_char;
                text = line_end + 1;
                while (*text == ' ') text++;
            }
            line_width = word_width = 0;
            scan = text;
            for (;;) {
                line_width += word_width;
                line_end = scan;
                word_width = space_width;
                while (*scan != ' ' && *scan != 0 && *scan != 1) word_width += text_char_width(*scan++, font);
                if (line_width + word_width > max_width) {
                    line_end--;
                    break;
                }
                if (*scan == 0 || *scan == 1) {
                    line_end = scan;
                    break;
                }
                space_width = text_char_width(' ', font);
                scan++;
            }
            line_done = 1;
        }
    }
    return lines;
}
