/* @host */
/* isofs.h - a CD image as a drive of the DOS file model (src/platform/host/isofs.c, lane 6.B) and the hook of the model
   (src/platform/host/dosfs.c pf_dosfs_mount_ops) it is mounted with. */
#ifndef PF_ISOFS_H
#define PF_ISOFS_H
#include <stddef.h>

/* a drive whose files come from elsewhere than a host directory: root is a host directory (the mirror) that the
   model's paths of the drive lie below; resolve gives the host path of a '/'-separated path relative to the drive's
   root (1: it exists - a file there is ready to be opened, a directory made), list calls add for each entry of a
   directory (name, directory?, size, modification time) and returns 0 when it is no directory */
struct pf_dosfs_drive_ops {
    void *ctx;
    int (*resolve)(void *ctx, const char *rel, char *out, size_t n);
    int (*list)(void *ctx, const char *rel, void (*add)(void *arg, const char *name, int dir, unsigned long size, long mtime), void *arg);
};
void pf_dosfs_mount_ops(int drive, const char *root, const struct pf_dosfs_drive_ops *ops);

struct pfiso;
struct pfiso_entry { char name[256]; int dir; unsigned long extent, size; long mtime; };
struct pfiso *pfiso_open(const char *image);          /* .iso, raw .bin / .gog, .cue / .ins; 0 if no ISO 9660 image */
void pfiso_close(struct pfiso *m);
int pfiso_lookup(struct pfiso *m, const char *path, struct pfiso_entry *out);
int pfiso_list(struct pfiso *m, const struct pfiso_entry *dir, int (*cb)(void *, const struct pfiso_entry *), void *arg);
long pfiso_read(struct pfiso *m, const struct pfiso_entry *e, unsigned long off, void *buf, unsigned long n);
int pfiso_mount(int drive, const char *image);        /* the image as drive (0 = A:); 1 on success */
int pfiso_probe(const char *image, const char *sub);  /* 1: an image whose root holds the directory sub */
int pfiso_exists_ci(char *path, size_t n);            /* path exists, or a case-insensitive match beside it (path rewritten) */
#endif
