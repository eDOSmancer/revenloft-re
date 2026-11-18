/* Input script of the fake platform modules (docs/REFACTOR.md, section 5.6): tests/fake/script.c.
   The script is the file SCRIPT.TXT in the current directory, one event per line, consumed strictly in order:
     click X Y      a left click at the game's position (X, Y) as the game's own variables hold it
     key N [S]      one key code as the game's key reader returns it (decimal, or 'c' for a character); S: shift
                    bits held with it (CODE.2: 1 / 2 shift, 4 Alt, 8 Ctrl).  CODE.2 holds the key for one main-loop
                    iteration
     keys TEXT      the characters of TEXT, one key each (upper case as typed)
     enter          key code 13
     tick N         set the virtual clock to N when this line is reached
     quit           (CODE.2) the fake keyboard raises the quit request
     wait N         nothing is delivered for N virtual ticks
     frames N       (CODE.2) nothing is delivered for N main-loop iterations
     call F [N]     (CODE.2) at the end of a main-loop iteration the fake keyboard calls a game function:
                    load (FUN_00017938), save N (FUN_000166e8(N)), savelevel (FUN_000271fc(level)), dump (state
                    and screen CRCs to DUMP.TXT), exit N (exit(N))
   Every event is written to FAKE.LOG when it is delivered.  When the program waits for an event the script does not
   have (or the script is exhausted), the fake writes a line to FAKE.LOG and ends the program with exit code 0x60+k. */
#ifndef FK_SCRIPT_H
#define FK_SCRIPT_H
enum { FK_NONE, FK_CLICK, FK_KEY, FK_QUIT, FK_CALL, FK_END };
enum { FK_LOAD = 1, FK_SAVE, FK_SAVELEVEL, FK_DUMP, FK_EXIT };
extern unsigned long fk_clock;              /* the virtual clock */
extern unsigned long fk_frames;             /* main-loop iterations (CODE.2: counted by the fake keyboard) */
void fk_frame(void);
int fk_next(void);                          /* kind of the next pending event (FK_END when exhausted) */
int fk_arg(int k);                          /* argument k of the next event */
void fk_pop(void);                          /* consume it (and log it) */
void fk_log(const char *fmt, ...);
void fk_fail(int code, const char *why);    /* log and exit(0x60 + code) */
void fk_stall(void);                        /* called by every poll that delivered nothing: ends a run that waits forever */
#endif
