/* Pointer storage of the game's 32-bit data model (phase 5, lane 5.U; docs/refactor/bits64-inventory.md section 4).
   A pointer the game stores - in a data object, a member of a record or state object, a heap record - is declared
   P32(T) (a stored pointer to T) and accessed through P32_GET / P32_SET; a pointer in a local, a parameter or a
   return value stays a plain pointer.  For the original compilers, Open Watcom 2 and the 32-bit host builds every
   macro is the plain C it replaces (no object changes); in the 64-bit build (tools/port/sdlprog.py --bits=64 defines
   PF_P32_SLOTS) the storage is a 4-byte slot holding an address below 2 GB, so that the data keep the sizes and places
   of the DOS layout.  A function pointer is stored through a function type: P32(hook_fn) for typedef void hook_fn(void). */
#ifndef _P32_H
#define _P32_H
#ifdef PF_P32_SLOTS
/* the slot: four bytes, the pointed-to type carried by a member of no size; used as a pointer it is an error, so the
   compiler finds every access that is not converted */
/* an address as an integer: a 64-bit type not spelled `long` (the game's long is 32 bits there, PORT_LONG32) */
typedef unsigned int p32_addr __attribute__((mode(DI)));
#define P32(T)              union __attribute__((packed)) { unsigned int p32_v; T *p32_t[0]; }
#define P32_T(x)            __typeof__((x).p32_t[0])
#define P32_GET(x)          ((P32_T(x))(p32_addr)(x).p32_v)
#define P32_SET(x, v)       __extension__ ({ P32_T(x) p32_v_ = (v); (x).p32_v = p32_narrow((const void *)p32_v_); p32_v_; })
#define P32_POSTINC(x)      __extension__ ({ P32_T(x) p32_o_ = P32_GET(x); P32_SET(x, p32_o_ + 1); p32_o_; })
#define P32_POSTDEC(x)      __extension__ ({ P32_T(x) p32_o_ = P32_GET(x); P32_SET(x, p32_o_ - 1); p32_o_; })
#define P32_ADD(x, n)       P32_SET(x, P32_GET(x) + (n))
#define P32_INIT(v)         { 0 }       /* the 64-bit build takes initialised slots from the 32-bit compile (sdlprog.py) */
/* an address that does not fit is stopped where it is stored (the program's memory lies below 2 GB) */
extern void p32_fault(const void *p);
static __inline__ unsigned int p32_narrow(const void *p)
{
    p32_addr a = (p32_addr)p;
    if (a >> 31) p32_fault(p);
    return (unsigned int)a;
}
#else
#define P32(T)              T *
#define P32_GET(x)          (x)
#define P32_SET(x, v)       ((x) = (v))
#define P32_POSTINC(x)      ((x)++)
#define P32_POSTDEC(x)      ((x)--)
#define P32_ADD(x, n)       ((x) += (n))
#define P32_INIT(v)         v
#endif
#endif
