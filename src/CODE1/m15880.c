/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct KD g_colormatch_tree[258]; /* 258 nodes of 9 bytes; the three words 0x388fc-0x38900 are the links of node 257 */
short g_colormatch_stack[512];
/* BSS end */
/* Module: colormatch_insert, colormatch_find_grey, colormatch_build, colormatch_nearest */
/* ---- from build/var/mod/parts/p15880.c */
/* colormatch_insert: insert colour v as node n into the RGB k-d tree rooted at node 0 (axis cycles r, g, b) */
#pragma pack(1)
struct KD { unsigned char c[3]; short idx; short left, right; };
#pragma pack()
extern struct KD g_colormatch_tree[];
void colormatch_insert(struct KD v, short n) { short prev = 0, cur = g_colormatch_tree[0].right, axis = -1, side = 1; g_colormatch_tree[n].c[1] = v.c[1]; g_colormatch_tree[n].c[0] = v.c[0]; g_colormatch_tree[n].c[2] = v.c[2]; g_colormatch_tree[n].idx = v.idx; g_colormatch_tree[n].left = g_colormatch_tree[n].right = 0x101; while (cur != 0x101) { prev = cur; if (axis == 2) axis = 0; else axis++; side = 0; if (v.c[axis] >= g_colormatch_tree[cur].c[axis]) { cur = g_colormatch_tree[cur].right; side = 1; } else cur = g_colormatch_tree[cur].left; } if (!side) g_colormatch_tree[prev].left = n; else g_colormatch_tree[prev].right = n; }

#pragma pack()
/* ---- from build/var/mod/parts/p159ac.c */
/* colormatch_find_grey: index of the palette entry closest to (31,31,31); all 16-bit arithmetic */
short colormatch_find_grey(unsigned char *pal) { short best, t, bd, g, r, b, d, k; best = 0; bd = 0x200; for (k = 0; k < 0x300; k += 3) { r = pal[k]; g = pal[k + 1]; b = pal[k + 2]; t = (r - 0x1f) * (r - 0x1f); d = t + (g - 0x1f) * (g - 0x1f) + (b - 0x1f) * (b - 0x1f); if (d < bd) { bd = d; best = k / 3; } } return best; }

/* ---- from build/var/mod/parts/p15a34.c */
extern void colormatch_insert(struct KD v, short n); /* module prototype */
extern short colormatch_find_grey(unsigned char *pal); /* module prototype */
#define colormatch_insert ((void (*)(struct PE, int))colormatch_insert)
#pragma pack(1)
struct PE { unsigned char g, r, b; short idx; short x, y; };
#pragma pack()
#define g_colormatch_root_idx (*(short *)((char *)&g_colormatch_tree + 3)) /* STANDIN: a name of its own in the original image, 3 bytes into g_colormatch_tree */
#define g_colormatch_root_left (*(short *)((char *)&g_colormatch_tree + 5)) /* STANDIN: a name of its own in the original image, 5 bytes into g_colormatch_tree */
#define g_colormatch_root_right (*(short *)((char *)&g_colormatch_tree + 7)) /* STANDIN: a name of its own in the original image, 7 bytes into g_colormatch_tree */
extern short g_colormatch_ready;
 
/* colormatch_build @ 00015a34: feed every palette entry to colormatch_insert, from the start index down to 0 and then up to 255 */
void colormatch_build(unsigned char *pal)
{
    volatile struct PE e; int i, j, n;
    n = 1;
    g_colormatch_root_idx = -1;
    g_colormatch_root_left = 0x101;
    g_colormatch_root_right = 0x101;
    g_colormatch_tree[257].idx = -1;
    g_colormatch_tree[257].left = 0x101;
    g_colormatch_tree[257].right = 0x101;
    e.x = 0;
    e.y = 0;
    i = ((int (*)(unsigned char *))colormatch_find_grey)(pal);   /* TODO types: the original call does not sign-extend the short result */
    j = i + n;
    for (; (short)i > -1; i--) {
        e.r = pal[(short)(i * 3)];
        e.g = pal[(short)(i * 3) + 1];
        e.b = pal[(short)(i * 3) + 2];
        e.idx = i;
        colormatch_insert(*(struct PE *)&e, (short)n);
        n++;
    }
    for (; (short)j < 0x100; j++) {
        e.r = pal[(short)(j * 3)];
        e.g = pal[(short)(j * 3) + 1];
        e.b = pal[(short)(j * 3) + 2];
        e.idx = j;
        colormatch_insert(*(struct PE *)&e, (short)n);
        n++;
    }
    g_colormatch_ready = 1;
}

#undef colormatch_insert
#pragma pack()
/* ---- from build/var/mod/parts/p15b64.c */
#pragma pack(1)
/* struct KD: defined above */
#pragma pack()
extern struct KD g_colormatch_tree[];
extern short g_colormatch_sp, g_colormatch_ready, g_colormatch_visited, g_colormatch_stack[];

short colormatch_nearest(unsigned char r, unsigned char g, unsigned char b, short d)
{
    short lim[3][2];
    short best, bestn, n, axis, v, dist, cr, cg, cb;

    best = 0x2e83;
    bestn = 0x101;
    if (g_colormatch_ready == 0) return -1;
    g_colormatch_sp = 0;
    g_colormatch_visited = 0;
    lim[1][0] = r - d;
    lim[1][1] = r + d;
    lim[0][0] = g - d;
    lim[0][1] = g + d;
    lim[2][0] = b - d;
    lim[2][1] = b + d;
    g_colormatch_stack[g_colormatch_sp++] = -1;
    g_colormatch_stack[g_colormatch_sp++] = 0;
    while (g_colormatch_sp != 0 && best != 0) {
        n = g_colormatch_tree[g_colormatch_stack[--g_colormatch_sp]].right;
        axis = g_colormatch_stack[--g_colormatch_sp];
        while (n != 0x101 && best != 0) {
            g_colormatch_visited++;
            if (axis == 2) axis = 0; else axis++;
            v = g_colormatch_tree[n].c[axis];
            if (v > lim[axis][0]) {
                if (v <= lim[axis][1]) {
                    g_colormatch_stack[g_colormatch_sp++] = axis;
                    g_colormatch_stack[g_colormatch_sp++] = n;
                    cr = g_colormatch_tree[n].c[1];
                    cg = g_colormatch_tree[n].c[0];
                    cb = g_colormatch_tree[n].c[2];
                    dist = (cr - r) * (cr - r) + (cg - g) * (cg - g) + (cb - b) * (cb - b);
                    if (dist < best) {
                        best = dist;
                        bestn = n;
                    }
                }
                n = g_colormatch_tree[n].left;
            } else
                n = g_colormatch_tree[n].right;
        }
    }
    return g_colormatch_tree[bestn].idx;
}

#pragma pack()

/* ---- module data: _DATA 00030980-00030986 (docs/data/dataown.CODE1.csv; tools/data2c.py) */
short g_colormatch_sp = 0, g_colormatch_ready = 0, g_colormatch_visited = 0;
