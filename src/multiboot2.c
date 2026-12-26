#include "yorb_multiboot2.h"
#include <string.h>
#define MB2_INFO_HEADER 8u
#define MB2_TAG_HEADER 8u
#define MB2_TAG_CMDLINE 1u
#define MB2_TAG_MMAP 6u
#define MB2_TAG_END 0u
static size_t align8(size_t n) { return (n + 7u) & ~(size_t)7u; }
static void put32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
static void put64(uint8_t *p, uint64_t v) {
    put32(p,(uint32_t)v); put32(p+4,(uint32_t)(v>>32));
}
int yorb_multiboot2_build(void *buffer, size_t capacity,
                          const yorb_e820_entry_t *map, size_t count,
                          const char *cmdline, size_t *output_size) {
    uint8_t *out=(uint8_t *)buffer;
    size_t off=MB2_INFO_HEADER, cmdlen=0, mmap_size, tag_size, i;
    if (!out || !map || !count || !output_size || count > (SIZE_MAX-16u)/24u)
        return -1;
    if (cmdline) cmdlen=strlen(cmdline)+1u;
    if (cmdline) {
        if (cmdlen > UINT32_MAX-8u) return -1;
        tag_size=8u+cmdlen;
        if (off > capacity || align8(tag_size) > capacity-off) return -1;
        put32(out+off,MB2_TAG_CMDLINE); put32(out+off+4,(uint32_t)tag_size);
        memcpy(out+off+8,cmdline,cmdlen);
        off += align8(tag_size);
    }
    mmap_size=16u+count*24u;
    if (mmap_size > UINT32_MAX || off > capacity ||
        align8(mmap_size) > capacity-off || off+align8(mmap_size)>capacity-8u)
        return -1;
    put32(out+off,MB2_TAG_MMAP); put32(out+off+4,(uint32_t)mmap_size);
    put32(out+off+8,24u); put32(out+off+12,0u);
    for (i=0;i<count;i++) {
        uint8_t *e=out+off+16u+i*24u;
        put64(e,map[i].base); put64(e+8,map[i].length);
        put32(e+16,map[i].type); put32(e+20,0u);
    }
    off += align8(mmap_size);
    if (off > capacity || capacity-off < 8u || off+8u > UINT32_MAX) return -1;
    put32(out+off,MB2_TAG_END); put32(out+off+4,8u); off+=8u;
    put32(out,(uint32_t)off); put32(out+4,0u);
    *output_size=off;
    return 0;
}
