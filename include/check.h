/* Compile-time checks for C89: SIZE_CHECK(tag, n) fails to compile ("array dimension must be positive") unless
   sizeof(struct tag) == n.  It declares an extern array no code names: no code, no data, no external reference in
   the object (verified by the SHA-1 of both programs). */
#ifndef _CHECK_H
#define _CHECK_H
#define SIZE_CHECK(tag, n) extern char size_check_##tag[sizeof(struct tag) == (n) ? 1 : -1]
#endif
