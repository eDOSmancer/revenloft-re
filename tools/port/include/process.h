/* host shim of Watcom's <process.h> (tools/port/compat.h): spawnl with P_WAIT (tools/port/host/dosshim.c) */
#ifndef PORT_PROCESS_H
#define PORT_PROCESS_H
#include <unistd.h>
#define P_WAIT 0
#define P_NOWAIT 1
int spawnl(int mode, const char *path, const char *arg0, ...);
#endif
