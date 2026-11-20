/* host shim of Watcom's <conio.h> (tools/port/compat.h): port I/O as declarations (tools/port/host/dosshim.c) */
#ifndef PORT_CONIO_H
#define PORT_CONIO_H
unsigned inp(unsigned port);
unsigned inpw(unsigned port);
unsigned outp(unsigned port, unsigned value);
unsigned outpw(unsigned port, unsigned value);
int getch(void);
int kbhit(void);
#endif
