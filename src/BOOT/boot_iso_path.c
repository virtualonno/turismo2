#include <strings.h>
#include "boot_iso_path.h"
#include "boot_course_resources.h"
#include <memory.h>
#include "boot_iso_reader.h"

extern char *crt_strncpy_no_pad(char *dst, const char *src, int limit);

/* Resolve components from the current ISO directory. A path consisting only of a slash returns the saved root record. Intermediate components must have directory flag 0x02. */
unsigned char *boot_resolve_iso_path(unsigned char *ctx, char *path)
{
    struct Record {
        unsigned char length, attrLength;
        unsigned int extent;
        unsigned char pad[19];
        unsigned char flags;
    } __attribute__((packed));
    struct Record *dir = (struct Record *)(34 + ctx);
    char part[256];
    char *slash;
    int len;

    ctx[68] = 0;
    if (*path == '/') {
        if (!path[1])
            return ctx;
        path++;
    }
    for (;;) {
        slash = boot_find_char_before_nul(path, '/');
        len = slash ? slash - path : strlen(path);
        crt_strncpy_no_pad(part, path, len);
        part[len] = 0;
        dir = (struct Record *)boot_find_iso_directory_record(ctx, dir->extent, part);
        if (!slash || !dir)
            return (unsigned char *)dir;
        path = slash + 1;
        if (!(dir->flags & 2)) {
            ctx[68] = 3;
            return 0;
        }
    }
}

struct IsoReader;
extern char *crt_strcat(char *dest, const char *src);
extern int crt_strncasecmp(const signed char *lhs, const signed char *rhs, unsigned int count);

/* Append the ISO version suffix ;1 and compare using each record's identifier length. Return a pointer into the sector buffer or the split-record scratch area at offset 69. A zero record length sets status 3 and ends the search. */
unsigned char *boot_find_iso_directory_record(unsigned char *ctx, unsigned int sector, char *name)
{
    char filename[260];
    unsigned char *buf, *end, *rec, *next;
    int first, rest;

    strcpy(filename, name);
    crt_strcat(filename, ";1");
    rest = first = 0;
    ctx[68] = 0;
    for (;;) {
        buf = (unsigned char *)boot_read_cached_iso_sector((struct IsoReader *)ctx, sector);
        if (!buf)
            return 0;
        rec = buf + rest;
        end = buf + 2048;
        if (rest) {
            bcopy(buf, (unsigned char *)(first + (unsigned int)ctx) + 69, rest);
            if (!crt_strncasecmp((signed char *)ctx + 102, (signed char *)filename, ctx[101]))
                return ctx + 69;
        }
        for (;;) {
            if (!rec[0]) {
                ctx[68] = 3;
                return 0;
            }
            next = rec + rec[0];
            if (next <= end) {
                if (!crt_strncasecmp((signed char *)rec + 33, (signed char *)filename, rec[32]))
                    return rec;
            } else {
                first = end - rec;
                rest = next - end;
                bcopy(rec, ctx + 69, first);
                break;
            }
            rec = next;
        }
    }
}
