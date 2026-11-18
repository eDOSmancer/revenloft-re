/* Input script of the fake platform modules, see script.h.  Compiled with the program's own compiler. */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <fcntl.h>
#include <io.h>
#include "script.h"

#define FK_MAX 512
static int ev_kind[FK_MAX], ev_a[FK_MAX], ev_b[FK_MAX], nev, pos = -1;
static int logf = -1;
unsigned long fk_clock;
static long stall;
unsigned long fk_frames;
void fk_frame(void) { fk_frames++; }

void fk_log(const char *fmt, ...)
{
    va_list a; char buf[200]; int n, h;
    /* low-level I/O, opened and closed per line: DOSBox-X keeps written data in host buffers until the file is
       closed, and a run that is killed (a hang) would otherwise leave an empty log */
    h = open("FAKE.LOG", O_WRONLY | O_CREAT | (logf < 0 ? O_TRUNC : O_APPEND) | O_BINARY, 0666);
    if (h < 0) return;
    logf = 1;
    va_start(a, fmt); n = vsprintf(buf, fmt, a); va_end(a);
    buf[n++] = '\r'; buf[n++] = '\n'; write(h, buf, n); close(h);
}

void fk_fail(int code, const char *why)
{
    fk_log("stop %d: %s (event %d of %d, clock %lu)", code, why, pos, nev, fk_clock);
    exit(0x60 + code);
}

static void add(int k, int a, int b) { if (nev < FK_MAX) { ev_kind[nev] = k; ev_a[nev] = a; ev_b[nev] = b; nev++; } }

static void load(void)
{
    char line[160], w[16], rest[140]; int a, b, k; FILE *f = fopen("SCRIPT.TXT", "r");
    pos = 0;
    if (!f) { fk_log("no SCRIPT.TXT"); return; }
    while (fgets(line, sizeof line, f)) {
        rest[0] = 0; w[0] = 0;
        if (sscanf(line, "%15s %139[^\r\n]", w, rest) < 1 || w[0] == '#') continue;
        if (!strcmp(w, "click") && sscanf(rest, "%d %d", &a, &b) == 2) add(FK_CLICK, a, b);
        else if (!strcmp(w, "key")) { b = 0; sscanf(rest[0] == '\'' ? rest + 3 : rest, rest[0] == '\'' ? "%d" : "%*d %d", &b); add(FK_KEY, rest[0] == '\'' ? (unsigned char)rest[1] : atoi(rest), b); }
        else if (!strcmp(w, "keys")) for (k = 0; rest[k]; k++) add(FK_KEY, (unsigned char)rest[k], 0);
        else if (!strcmp(w, "enter")) add(FK_KEY, 13, 0);
        else if (!strcmp(w, "tick")) add(-1, atoi(rest), 0);
        else if (!strcmp(w, "wait")) add(-2, atoi(rest), 0);
        else if (!strcmp(w, "quit")) add(FK_QUIT, 0, 0);
        else if (!strcmp(w, "frames")) add(-3, atoi(rest), 0);
        else if (!strcmp(w, "call")) {
            static const char *const calls[] = { "", "load", "save", "savelevel", "dump", "exit" };
            char nm[16]; a = 0; nm[0] = 0; sscanf(rest, "%15s %d", nm, &a);
            for (k = 1; k < 6; k++) if (!strcmp(nm, calls[k])) add(FK_CALL, k, a);
        }
    }
    fclose(f);
    fk_log("script: %d events", nev);
}

int fk_next(void)
{
    if (pos < 0) load();
    for (;;) {
        if (pos >= nev) return FK_END;
        if (ev_kind[pos] == -1) { fk_clock = (unsigned long)ev_a[pos]; fk_log("%d tick %d", pos, ev_a[pos]); pos++; continue; }
        if (ev_kind[pos] == -2) {                   /* wait N: the event is the clock reaching its end */
            if (ev_b[pos] == 0) { ev_b[pos] = 1; ev_a[pos] += (int)fk_clock; }
            if ((long)fk_clock < ev_a[pos]) return FK_NONE;
            fk_log("%d waited to %lu", pos, fk_clock); pos++; continue;
        }
        if (ev_kind[pos] == -3) {                   /* frames N: N calls of fk_frame() */
            if (ev_b[pos] == 0) { ev_b[pos] = 1; ev_a[pos] += (int)fk_frames; }
            if ((long)fk_frames < ev_a[pos]) return FK_NONE;
            fk_log("%d frames to %lu clock %lu", pos, fk_frames, fk_clock); pos++; continue;
        }
        return ev_kind[pos];
    }
}

int fk_arg(int k) { return k ? ev_b[pos] : ev_a[pos]; }

void fk_pop(void)
{
    if (ev_kind[pos] == FK_CLICK) fk_log("%d click %d %d clock %lu", pos, ev_a[pos], ev_b[pos], fk_clock);
    else if (ev_kind[pos] == FK_KEY) fk_log("%d key %d clock %lu", pos, ev_a[pos], fk_clock);
    else if (ev_kind[pos] == FK_CALL) fk_log("%d call %d %d frame %lu clock %lu", pos, ev_a[pos], ev_b[pos], fk_frames, fk_clock);
    else fk_log("%d event %d clock %lu", pos, ev_kind[pos], fk_clock);
    pos++; stall = 0;
}

void fk_stall(void)
{
    if (++stall > 300000L) fk_fail(fk_next() == FK_END ? 1 : 2, fk_next() == FK_END ? "script exhausted, the program still waits for input" : "the program does not take the next event");
}
