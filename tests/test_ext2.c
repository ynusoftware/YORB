#include "yorb_ext2.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SECTORS 64u
static uint8_t disk[SECTORS * 512u];

static void put16(uint8_t *p, uint16_t v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }
static void put32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8);
    p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
static int mock_read(void *ctx, uint64_t lba, uint32_t count, void *out) {
    (void)ctx;
    if (lba > SECTORS || count > SECTORS - lba) return -1;
    memcpy(out, disk + (size_t)lba * 512u, (size_t)count * 512u);
    return 0;
}

int main(void) {
    yorb_ext2_t fs;
    yorb_ext2_device_t dev = { mock_read, NULL, 0, SECTORS };
    uint8_t *sb = disk + 1024u;

    memset(disk, 0, sizeof(disk));
    put32(sb + 0, 32);       /* inodes_count */
    put32(sb + 4, 64);       /* blocks_count */
    put32(sb + 20, 1);       /* first_data_block: 1 KiB blocks */
    put32(sb + 24, 0);       /* log_block_size */
    put32(sb + 32, 63);      /* blocks_per_group */
    put32(sb + 40, 32);      /* inodes_per_group */
    put16(sb + 56, 0xEF53);  /* ext2 magic */
    put32(sb + 76, 1);       /* dynamic revision */
    put32(sb + 84, 11);      /* first non-reserved inode */
    put16(sb + 88, 128);     /* inode size */

    assert(yorb_ext2_mount(&fs, &dev) == 0);
    assert(fs.mounted);
    assert(fs.block_size == 1024);
    assert(fs.groups_count == 1);

    put16(sb + 56, 0);
    assert(yorb_ext2_mount(&fs, &dev) == -3);

    puts("ext2 mount tests passed");
    return 0;
}
