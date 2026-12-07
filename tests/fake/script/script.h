/* Input script of the fake platform modules (docs/REFACTOR.md, section 5.6): tests/fake/script/script.c.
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
     rclick X Y     (CODE.2) the same with the right button
     until SYM W V T   no further event before the W-byte variable SYM equals V; the run ends (0x64) if the virtual
                    clock passes T more ticks first
   Commands: run in order where the game is quiet (CODE.2: at the main loop's Space latch, once per iteration, or when
   a loop of the game polls the mouse 1000 times without an iteration; CODE.1: whenever the fakes poll); results go to
   DUMP.TXT.  SYM is any symbol of the relinked map (original or new name): tools/refactor/relink.py replaces it by
   @<LE object>:<offset> and puts an `anchor` line first, from which fk_addr() finds the run-time address.
     call SYM [A..]  call a game function (up to 4 int arguments; values may be numbers or SYM/W[*K], see val);
                     FAKE.LOG gets "returned V", its result - except for a function named by a line `void SYM`
                     anywhere in the script (read with the script, not an event: a function without a result, whose
                     eax is what its code happened to leave there; lane 5.B)
     set SYM W V     write V into W bytes at SYM        copy DST SRC N   copy N bytes
     val LABEL SYM W print the W-byte value             crc LABEL SYM N  CRC-32 of N bytes (N: number or SYM/W[*K]:
     crcp LABEL SYM N  the same through the pointer SYM     the W-byte value at SYM, times K)
     srand N         reseed the C library generator     file NAME        size and CRC-32 of a file
     note TEXT       a marker line                      auto R C K       answers for waits the script does not
                                                        serve: a click at (R, C) after 2000 mouse polls without
                                                        an iteration, key K for a key wait inside a command
     (CODE.2) dump  state and screen CRCs;  screen LABEL  CRCs of the shown page;  res G  every entry of resource
                    group G loaded by the game, type and CRC per entry
   Every event is written to FAKE.LOG when it is delivered.  When the program waits for an event the script does not
   have (or the script is exhausted), the fake writes a line to FAKE.LOG and ends the program with exit code 0x60+k. */
#ifndef FK_SCRIPT_H
#define FK_SCRIPT_H
enum { FK_NONE, FK_CLICK, FK_KEY, FK_QUIT, FK_CALL, FK_END, FK_CMD };
#define FK_RIGHT 0x4000                     /* in the row of a click event: the right button */
enum { FK_LOAD = 1, FK_SAVE, FK_SAVELEVEL, FK_DUMP, FK_EXIT };
extern unsigned long fk_clock;              /* the virtual clock */
extern unsigned long fk_frames;             /* main-loop iterations (CODE.2: counted by the fake keyboard) */
void fk_frame(void);
int fk_next(void);                          /* kind of the next pending event (FK_END when exhausted) */
int fk_arg(int k);                          /* argument k of the next event */
void fk_pop(void);                          /* consume it (and log it) */
void fk_log(const char *fmt, ...);
void fk_fail(int code, const char *why);    /* log and exit(0x60 + code) */
void fk_stall(void);
/* commands and generic access (symbols resolved by the host: tools/refactor/relink.py writes @S:hex) */
extern int fk_cmd_ok;
extern int fk_in_cmd, fk_auto_row, fk_auto_col, fk_auto_key;   /* auto answers (CODE.2 fakes) */                       /* set where commands may run (CODE.2: the main loop's quiet point) */
void fk_anchor(void);
unsigned char *fk_addr(const char *tok);
long fk_value(const char *tok);
int fk_is_command(const char *w);
void fk_command(const char *line);
void fk_out(const char *fmt, ...);
unsigned long fk_crc(unsigned long c, const unsigned char *p, unsigned long n);
int fk_program_command(const char *w, int n, char a[5][48]);   /* per program (irq fake): 1 if it knew the command */
/* the fake platform backend (src/platform/fake) and the harness of the integration runs (tests/fake/script/prog_c*.c) */
extern int fk_frozen;                       /* (CODE.2) a command runs: the virtual clock stands still */
extern int fk_auto_keys;                    /* (CODE.2) auto keys answered in the current command */
void fk_quiet_point(void);                  /* (CODE.2) the main loop's quiet point: the script's call events */
void fk_count(int k);                       /* (CODE.2) calls of the fake entry points (progress lines) */
void fk_cover_init(void);                        /* called by every poll that delivered nothing: ends a run that waits forever */
#endif
