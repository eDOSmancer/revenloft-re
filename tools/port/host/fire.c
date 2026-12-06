/* tools/port/host/fire.c - host stand-ins of the assembler fakes of the integration runs (tests/fake/script/fire.asm,
   cover.asm), for tools/port/hostprog.py.  Test scaffolding.
   fk_fire: the fake mouse driver's event, which fire.asm delivers with a far call into the game's callback stub
   pf_mouse_callback_stub (AX event mask, BX buttons, CX / DX position, SI 0); on the host the host backend's
   callback (src/platform/host/mousecb.c) takes the same registers as arguments.
   fk_exc3 / fk_ds: the executed-function coverage's INT 3 handler (cover.asm) - not armed on the host (no XI entry runs
   fk_cover_init; tools/port/hostprog.py runs no coverage). */
extern void pf_mouse_callback_host(int ax, int bx, int cx, int dx, int si);
void fk_fire(int ax, int bx, int cx, int dx) { pf_mouse_callback_host(ax, bx, cx, dx, 0); }
void fk_exc3(void) { }
unsigned short fk_ds;
