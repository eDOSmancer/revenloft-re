/* Pointer storage of the game's 32-bit data model (phase 5, lane 5.U; docs/refactor/bits64-inventory.md section 4).
   A pointer the game stores - in a data object, a member of a record or state object, a heap record - is declared
   with one of the slot types below and accessed through P32_GET / P32_SET; a pointer in a local, a parameter or a
   return value stays a plain pointer.  For the original compilers, Open Watcom 2 and the 32-bit host builds every
   macro is the plain C it stands for (no object changes); in the 64-bit build (tools/port/sdlprog.py --bits=64 defines
   PF_P32_SLOTS) a slot is four bytes holding an address below 2 GB, so that the data keep the sizes and places of the
   DOS layout.
     P32T(T)          a stored T *, T one of the names of the list below (char, uchar = unsigned char, short, ushort,
                     int, void)
     P32S(tag)       a stored struct tag *;  P32SP(tag): a stored struct tag ** whose elements are stored pointers too
                     (an array of P32S(tag): each element read with P32_GET, written with P32_SET; lane 5.X)
     P32_FN(name, ret, params, sig)  the declarator of a stored function pointer `ret (*name) params`; sig names the
                     function type in the list (void: void (void); void_int_int: void (int, int))
     P32_IRQ(name)   (lane 6.I) a saved interrupt vector `void (__interrupt __far *name)()` of the DOS backend (its
                     objects are compiled natively by the host test programs, tools/port/hosttest.py --m64)
   In the 64-bit build each slot type is a named union (the same type in every declaration of an object); using it as
   a pointer is an error, so the compiler finds every access that is not converted.  A new pointed-to type is added to
   both lists. */
#ifndef _P32_H
#define _P32_H
#ifdef PF_P32_SLOTS
/* an address as an integer: a 64-bit type not spelled `long` (the game's long is 32 bits there, PORT_LONG32) */
typedef unsigned int p32_addr __attribute__((mode(DI)));
#define P32_UNION(tag, T)   union __attribute__((packed)) tag { unsigned int p32_v; T *p32_t[0]; }
P32_UNION(p32_char, char); P32_UNION(p32_uchar, unsigned char); P32_UNION(p32_short, short);
P32_UNION(p32_ushort, unsigned short); P32_UNION(p32_int, int); P32_UNION(p32_void, void);
P32_UNION(p32_s_res_group, struct res_group); P32_UNION(p32_s_res_entry, struct res_entry);
P32_UNION(p32_s_game_config, struct game_config); P32_UNION(p32_s_placed_object, struct placed_object);
P32_UNION(p32_s_LSP, struct LSP); P32_UNION(p32_s_doll_hotspot, struct doll_hotspot);
P32_UNION(p32_s_monster_type, struct monster_type); P32_UNION(p32_s_item_type, struct item_type);
P32_UNION(p32_s_SKY, struct SKY); P32_UNION(p32_sp_SKY, union p32_s_SKY);   /* lane 5.X: the elements are slots */
P32_UNION(p32_s_sprite_set, struct sprite_set);    /* lane 5.X: the font block's glyph sprite set (rescodes.h) */
union __attribute__((packed)) p32_f_void { unsigned int p32_v; void (*p32_t[0])(void); };
union __attribute__((packed)) p32_f_void_int_int { unsigned int p32_v; void (*p32_t[0])(int, int); };
union __attribute__((packed)) p32_f_irq { unsigned int p32_v; void (*p32_t[0])(); };   /* lane 6.I: a saved interrupt vector */
#define P32_IRQ(name)       union p32_f_irq name
#define P32T(T)              union p32_##T
#define P32S(tag)           union p32_s_##tag
#define P32SP(tag)          union p32_sp_##tag
#define P32_FN(name, ret, params, sig) union p32_f_##sig name
#define P32_T(x)            __typeof__((x).p32_t[0])
#define P32_GET(x)          ((P32_T(x))(p32_addr)(x).p32_v)
#define P32_SET(x, v)       __extension__ ({ P32_T(x) p32_v_ = (v); (x).p32_v = p32_narrow((const void *)p32_v_); p32_v_; })
#define P32_POSTINC(x)      __extension__ ({ P32_T(x) p32_o_ = P32_GET(x); P32_SET(x, p32_o_ + 1); p32_o_; })
#define P32_POSTDEC(x)      __extension__ ({ P32_T(x) p32_o_ = P32_GET(x); P32_SET(x, p32_o_ - 1); p32_o_; })
#define P32_ADD(x, n)       P32_SET(x, P32_GET(x) + (n))
#define P32_INIT(v)         { 0 }       /* the 64-bit build takes initialised slots from the 32-bit compile (sdlprog.py) */
/* an unsigned 32-bit offset that the original adds to an address relying on the 32-bit wrap (an index of -1 held in
   an unsigned: B1120): as a signed offset, the same address below 2 GB */
#define P32_IDX(e)          ((int)(e))
/* an address that does not fit is stopped where it is stored (the program's memory lies below 2 GB) */
extern void p32_fault(const void *p);
static __inline__ unsigned int p32_narrow(const void *p)
{
    p32_addr a = (p32_addr)p;
    if (a >> 31) p32_fault(p);
    return (unsigned int)a;
}
#else
#define P32T(T)              P32_T_##T *
#define P32_T_char          char
#define P32_T_uchar         unsigned char
#define P32_T_short         short
#define P32_T_ushort        unsigned short
#define P32_T_int           int
#define P32_T_void          void
#define P32S(tag)           struct tag *
#define P32SP(tag)          struct tag **
#define P32_FN(name, ret, params, sig) ret (*name) params
#define P32_IRQ(name)       void (__interrupt __far *name)()
#define P32_GET(x)          (x)
#define P32_SET(x, v)       ((x) = (v))
#define P32_POSTINC(x)      ((x)++)
#define P32_POSTDEC(x)      ((x)--)
#define P32_ADD(x, n)       ((x) += (n))
#define P32_INIT(v)         v
#define P32_IDX(e)          (e)
#endif
#endif
