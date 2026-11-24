/* @modular CODE1 */
#include "c1color.h"
/* @fragment CODE1:m15880:2 */
#include "c1color.h"
/* Nearest-colour search over the 256-colour palette with a 3-dimensional k-d tree.
   The tree has 258 nodes: node 0 is a sentinel whose right link is the root, node 257 is the nil node
   (a link value of 0x101 means "no child"). Colour components are stored in the order green, red, blue
   and the splitting axis cycles through them in that order from level to level.
   Main entry points: colormatch_build (once per palette), colormatch_nearest (query). */
#define COLORMATCH_NIL 0x101 /* link value of "no child" (= node 257, the nil node) */
#define COLORMATCH_DIST_MAX 0x2e83 /* 3 * 63 * 63: largest squared distance of two palette colours */
/* Inserts the colour `colour` (components in grb order, with its palette index) as node `node` into the
   tree: walks down from the root, going right when the component on the current axis is >= the node's,
   else left, and links the new node at the end of the path. */
void colormatch_insert(struct KD colour, short node) { short parent = 0, cur = g_colormatch_tree[0].right, axis = -1, went_right = 1; g_colormatch_tree[node].grb[1] = colour.grb[1]; g_colormatch_tree[node].grb[0] = colour.grb[0]; g_colormatch_tree[node].grb[2] = colour.grb[2]; g_colormatch_tree[node].palette_index = colour.palette_index; g_colormatch_tree[node].left = g_colormatch_tree[node].right = COLORMATCH_NIL; while (cur != COLORMATCH_NIL) { parent = cur; if (axis == 2) axis = 0; else axis++; went_right = 0; if (colour.grb[axis] >= g_colormatch_tree[cur].grb[axis]) { cur = g_colormatch_tree[cur].right; went_right = 1; } else cur = g_colormatch_tree[cur].left; } if (!went_right) g_colormatch_tree[parent].left = node; else g_colormatch_tree[parent].right = node; }

#pragma pack()
/* Returns the index of the palette entry of `pal` (RGB triples) closest to the mid grey (31,31,31),
   considering only entries within squared distance 0x200; 0 if there is none. The first colour
   inserted into the tree, so the root is a neutral colour. All arithmetic is 16-bit. */
short colormatch_find_grey(unsigned char *pal) { short best, t, best_dist, g, r, b, dist, k; best = 0; best_dist = 0x200; for (k = 0; k < 0x300; k += 3) { r = pal[k]; g = pal[k + 1]; b = pal[k + 2]; t = (r - 0x1f) * (r - 0x1f); dist = t + (g - 0x1f) * (g - 0x1f) + (b - 0x1f) * (b - 0x1f); if (dist < best_dist) { best_dist = dist; best = k / 3; } } return best; }

/* ---- from build/var/mod/parts/p15a34.c */

/* Builds the k-d tree over the 256-colour palette `pal` (RGB triples) and sets g_colormatch_ready.
   Resets the sentinel and nil nodes, then inserts the mid-grey entry (colormatch_find_grey) first as the
   root, then the entries below it down to index 0, then the entries above it up to index 255. */
void colormatch_build(unsigned char *pal)
{
    struct KD colour; int grey, i, node;
    g_colormatch_tree[0].palette_index = -1;
    g_colormatch_tree[0].left = COLORMATCH_NIL;
    g_colormatch_tree[0].right = COLORMATCH_NIL;
    g_colormatch_tree[257].palette_index = -1;
    g_colormatch_tree[257].left = COLORMATCH_NIL;
    g_colormatch_tree[257].right = COLORMATCH_NIL;
    colour.left = 0;
    colour.right = 0;
    grey = colormatch_find_grey(pal);
    node = 1;
    for (i = grey; i >= 0; i--) {
        colour.grb[1] = pal[i * 3];
        colour.grb[0] = pal[i * 3 + 1];
        colour.grb[2] = pal[i * 3 + 2];
        colour.palette_index = i;
        colormatch_insert(colour, node++);
    }
    for (i = grey + 1; i < 0x100; i++) {
        colour.grb[1] = pal[i * 3];
        colour.grb[0] = pal[i * 3 + 1];
        colour.grb[2] = pal[i * 3 + 2];
        colour.palette_index = i;
        colormatch_insert(colour, node++);
    }
    g_colormatch_ready = 1;
}

#pragma pack()
#pragma pack(1)
#pragma pack()

/* Returns the palette index of the colour nearest to (r, g, b) (squared Euclidean distance), or -1 if
   the tree has not been built. Only nodes inside the window of +-`range` around the colour on every axis
   are considered; an exact match ends the search at once. The search walks down the tree with an explicit
   stack of (axis, node) pairs (g_colormatch_stack) and counts the visited nodes in g_colormatch_visited. */
short colormatch_nearest(unsigned char r, unsigned char g, unsigned char b, short range)
{
    short window[3][2];
    short best_dist, best_node, node, axis, comp, dist, node_r, node_g, node_b;

    best_dist = COLORMATCH_DIST_MAX;
    best_node = COLORMATCH_NIL;
    if (g_colormatch_ready == 0) return -1;
    g_colormatch_sp = 0;
    g_colormatch_visited = 0;
    window[1][0] = r - range;
    window[1][1] = r + range;
    window[0][0] = g - range;
    window[0][1] = g + range;
    window[2][0] = b - range;
    window[2][1] = b + range;
    g_colormatch_stack[g_colormatch_sp++] = -1;
    g_colormatch_stack[g_colormatch_sp++] = 0;
    while (g_colormatch_sp != 0 && best_dist != 0) {
        node = g_colormatch_tree[g_colormatch_stack[--g_colormatch_sp]].right;
        axis = g_colormatch_stack[--g_colormatch_sp];
        while (node != COLORMATCH_NIL && best_dist != 0) {
            g_colormatch_visited++;
            if (axis == 2) axis = 0; else axis++;
            comp = g_colormatch_tree[node].grb[axis];
            if (comp > window[axis][0]) {
                if (comp <= window[axis][1]) {
                    g_colormatch_stack[g_colormatch_sp++] = axis;
                    g_colormatch_stack[g_colormatch_sp++] = node;
                    node_r = g_colormatch_tree[node].grb[1];
                    node_g = g_colormatch_tree[node].grb[0];
                    node_b = g_colormatch_tree[node].grb[2];
                    dist = (node_r - r) * (node_r - r) + (node_g - g) * (node_g - g) + (node_b - b) * (node_b - b);
                    if (dist < best_dist) {
                        best_dist = dist;
                        best_node = node;
                    }
                }
                node = g_colormatch_tree[node].left;
            } else
                node = g_colormatch_tree[node].right;
        }
    }
    return g_colormatch_tree[best_node].palette_index;
}
