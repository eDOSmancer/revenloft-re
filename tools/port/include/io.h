/* host shim of Watcom's <io.h> (tools/port/compat.h): the POSIX calls from the host library, the rest declared
   (tools/port/host/dosshim.c) */
#ifndef PORT_IO_H
#define PORT_IO_H
#include <unistd.h>
#include <fcntl.h>
#ifndef O_BINARY
#define O_BINARY 0
#endif
#ifndef O_TEXT
#define O_TEXT 0
#endif
int creat(const char *, int);   /* Watcom's prototype: port_creat (tools/port/compat.h) */
long tell(int fd);
long filelength(int fd);
int eof(int fd);
#endif
