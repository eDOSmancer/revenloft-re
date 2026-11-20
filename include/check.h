/* Compile-time checks for C89: SIZE_CHECK(tag, n) fails to compile ("array dimension must be positive") unless
   sizeof(struct tag) == n.  It declares an extern array no code names: no code, no data, no external reference in
   the object (verified by the SHA-1 of both programs). */
#ifndef _CHECK_H
#define _CHECK_H
#define SIZE_CHECK(tag, n) extern char size_check_##tag[sizeof(struct tag) == (n) ? 1 : -1]
/* OFFSET_CHECK(tag, member, off): the same for the offset of a member (not a bit-field); lane 4.T0 */
#ifdef __GNUC__
#define CHECK_OFFSET_OF(tag, m) __builtin_offsetof(struct tag, m)
#else
#define CHECK_OFFSET_OF(tag, m) ((unsigned long)&((struct tag *)0)->m)
#endif
#define OFFSET_CHECK(tag, m, off) extern char offset_check_##tag##_##m[CHECK_OFFSET_OF(tag, m) == (off) ? 1 : -1]
#endif
