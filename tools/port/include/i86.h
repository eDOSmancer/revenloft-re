/* host shim of Watcom's <i86.h> (tools/port/compat.h): the register structures with Watcom's 386 layout and the
   interrupt calls as declarations; tools/port/host/dosshim.c implements them as recorded no-ops */
#ifndef PORT_I86_H
#define PORT_I86_H
struct DWORDREGS { unsigned int eax, ebx, ecx, edx, esi, edi, cflag; };
struct WORDREGS { unsigned short ax, _1, bx, _2, cx, _3, dx, _4, si, _5, di, _6; unsigned int cflag; };
struct BYTEREGS { unsigned char al, ah; unsigned short _1; unsigned char bl, bh; unsigned short _2;
                  unsigned char cl, ch; unsigned short _3; unsigned char dl, dh; unsigned short _4; };
union REGS { struct DWORDREGS x; struct WORDREGS w; struct BYTEREGS h; };
struct SREGS { unsigned short es, cs, ss, ds, fs, gs; };
int int386(int intno, const union REGS *in, union REGS *out);       /* const as Open Watcom 2 declares them */
int int386x(int intno, const union REGS *in, union REGS *out, struct SREGS *seg);
void segread(struct SREGS *seg);
void _disable(void);
void _enable(void);
void delay(unsigned ms);
void sound(unsigned hz);
void nosound(void);
/* a near pointer of the flat model: FP_SEG the data selector (as DOS/4GW gives DS; tools/port/host/dosshim.c segread), FP_OFF
   the low 32 bits of the address */
#define FP_SEG(p) ((unsigned short)0x178)
#define FP_OFF(p) ((unsigned)(unsigned long)(p))
#define MK_FP(s, o) ((void *)(unsigned long)(o))
#endif
