#ifndef YORB_EXT2_H
#define YORB_EXT2_H

#include <stddef.h>
#include <stdint.h>

typedef int (*yorb_ext2_read_sectors_fn)(
    void *context, uint64_t lba, uint32_t sector_count, void *buffer);

typedef struct {
    yorb_ext2_read_sectors_fn read_sectors;
    void *context;
    uint64_t partition_lba;
    uint64_t disk_sector_count;
} yorb_ext2_device_t;

typedef struct {
    yorb_ext2_device_t device;
    uint32_t block_size, blocks_count, inodes_count;
    uint32_t blocks_per_group, inodes_per_group, first_data_block;
    uint32_t groups_count, feature_incompat, feature_ro_compat;
    uint16_t inode_size;
    int mounted;
} yorb_ext2_t;

/* Read-only classic ext2: 1/2/4 KiB blocks and direct through triple-indirect
 * block maps. disk_sector_count is the total sector count of the device. */
int yorb_ext2_mount(yorb_ext2_t *fs, const yorb_ext2_device_t *device);
int yorb_ext2_stat(yorb_ext2_t *fs, const char *path,
                   uint64_t *size_out, uint16_t *mode_out);
int yorb_ext2_read_file(yorb_ext2_t *fs, const char *path,
                        void *destination, size_t capacity,
                        size_t *bytes_read_out);
const char *yorb_ext2_error(int code);

#endif
