/* Test framework, region copies (lane 4.X1): a module's data region (t_region) as bytes in the reference's order.
   A driver that saves a region, restores it or looks at single bytes of it must not take [lo, hi) as memory: in the
   modular configuration an object of the region may live elsewhere (a member of a state object), and the runner then
   describes the region as a view (tests/t.c, "Views": the reference's sequence of objects, each read where it is now;
   lo and hi are then only the key of the view).  These four functions give the driver the region as the reference
   has it, whichever way it is laid out; without a view (the reference configuration, and every region whose objects
   all still lie in their file) they are the plain memory operations the drivers used before, byte for byte.
   A file of its own, linked by the tests that need it (manifest link=tregio.c): tests/t.c is part of every test's
   key, and a change there would stale every mutation record. */
#include <string.h>

struct t_viewseg { const unsigned char *p; unsigned n; };
struct t_viewdef { const unsigned char *lo, *hi; const struct t_viewseg *seg; };
extern const struct t_viewdef t_views[];   /* generated (STUBS.C), terminated by lo == 0 */

static const struct t_viewseg *region_view(const unsigned char *lo, const unsigned char *hi)
{
    const struct t_viewdef *v;
    for (v = t_views; v->lo; v++) if (v->lo == lo && v->hi == hi) return v->seg;
    return 0;
}

/* the size of the region in bytes (the reference's: hi - lo there) */
unsigned t_region_size(const unsigned char *lo, const unsigned char *hi)
{
    const struct t_viewseg *v = region_view(lo, hi); unsigned n = 0;
    if (!v) return (unsigned)(hi - lo);
    for (; v->n; v++) n += v->n;
    return n;
}

/* copies the region to buf (t_region_size bytes, the reference's order; an object that no longer exists reads as
   zeros); returns the size */
unsigned t_region_get(const unsigned char *lo, const unsigned char *hi, unsigned char *buf)
{
    const struct t_viewseg *v = region_view(lo, hi); unsigned n = 0;
    if (!v) { n = (unsigned)(hi - lo); memcpy(buf, lo, n); return n; }
    for (; v->n; v++) {
        if (v->p) memcpy(buf + n, v->p, v->n); else memset(buf + n, 0, v->n);
        n += v->n;
    }
    return n;
}

/* writes buf (as t_region_get filled it) back into the region */
void t_region_put(unsigned char *lo, unsigned char *hi, const unsigned char *buf)
{
    const struct t_viewseg *v = region_view(lo, hi); unsigned n = 0;
    if (!v) { memcpy(lo, buf, (unsigned)(hi - lo)); return; }
    for (; v->n; v++) {
        if (v->p) memcpy((unsigned char *)v->p, buf + n, v->n);
        n += v->n;
    }
}

/* the offset in the region (as t_region_get lays it out) of the byte at address p, or -1 when p is not in it */
long t_region_offset(const unsigned char *lo, const unsigned char *hi, const void *p)
{
    const struct t_viewseg *v = region_view(lo, hi); unsigned n = 0; const unsigned char *q = (const unsigned char *)p;
    if (!v) return q >= lo && q < hi ? (long)(q - lo) : -1L;
    for (; v->n; v++) {
        if (v->p && q >= v->p && q < v->p + v->n) return (long)(n + (unsigned)(q - v->p));
        n += v->n;
    }
    return -1L;
}

/* the address of the region's first byte as it lies now (lo without a view) */
const unsigned char *t_region_base(const unsigned char *lo, const unsigned char *hi)
{
    const struct t_viewseg *v = region_view(lo, hi);
    if (!v) return lo;
    for (; v->n; v++) if (v->p) return v->p;
    return lo;
}
