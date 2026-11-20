/* host shim of Watcom's <direct.h> (tools/port/compat.h): Watcom's one-argument mkdir */
#ifndef PORT_DIRECT_H
#define PORT_DIRECT_H
#include <unistd.h>
int port_mkdir(const char *path);
#define mkdir(p) port_mkdir(p)
#endif
