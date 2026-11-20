/* host shim of Watcom's <malloc.h> (tools/port/compat.h): the host header plus Watcom's heap queries */
#ifndef PORT_MALLOC_H
#define PORT_MALLOC_H
#include_next <malloc.h>
unsigned _memmax(void);
unsigned _memavl(void);
#endif
