#include "yorb_ext2.h"

#include <string.h>

enum { E_ARG=-1, E_IO=-2, E_MAGIC=-3, E_UNSUPPORTED=-4,
       E_CORRUPT=-5, E_NOT_FOUND=-6, E_NOT_FILE=-7, E_SMALL=-8 };

#define EXT2_MAGIC 0xEF53u
#define EXT2_ROOT_INO 2u
#define EXT2_FILETYPE 0x0002u
#define EXT2_INCOMPAT_SUPPORTED EXT2_FILETYPE
#define EXT2_LARGE_FILE 0x0002u
#define S_IFMT  0xF000u
#define S_IFREG 0x8000u
#define S_IFDIR 0x4000u

static uint16_t u16(const uint8_t *p) {
    return (uint16_t)p[0] | (uint16_t)((uint16_t)p[1] << 8);
}
static uint32_t u32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int block_read(yorb_ext2_t *fs, uint32_t block, uint8_t *out) {
    uint32_t sectors = fs->block_size / 512u;
    uint64_t lba;
    if (block >= fs->blocks_count) return E_CORRUPT;
    lba = fs->device.partition_lba + (uint64_t)block * sectors;
    if (lba > fs->device.disk_sector_count ||
        sectors > fs->device.disk_sector_count - lba) return E_CORRUPT;
    return fs->device.read_sectors(fs->device.context, lba, sectors, out)
        == 0 ? 0 : E_IO;
}

int yorb_ext2_mount(yorb_ext2_t *fs, const yorb_ext2_device_t *dev) {
    uint8_t sb[1024];
    uint32_t log_block, rev, incompat, first_ino;
    uint64_t data_blocks, groups_b;
    if (!fs || !dev || !dev->read_sectors ||
        dev->partition_lba > dev->disk_sector_count ||
        dev->disk_sector_count - dev->partition_lba < 4u) return E_ARG;
    memset(fs, 0, sizeof(*fs));
    fs->device = *dev;
    if (dev->read_sectors(dev->context, dev->partition_lba + 2u, 2u, sb) != 0)
        return E_IO;
    if (u16(sb + 56) != EXT2_MAGIC) return E_MAGIC;

    log_block = u32(sb + 24);
    if (log_block > 2u) return E_UNSUPPORTED;
    fs->block_size = 1024u << log_block;
    fs->inodes_count = u32(sb);
    fs->blocks_count = u32(sb + 4);
    fs->first_data_block = u32(sb + 20);
    fs->blocks_per_group = u32(sb + 32);
    fs->inodes_per_group = u32(sb + 40);
    rev = u32(sb + 76);
    fs->inode_size = rev == 0 ? 128u : u16(sb + 88);
    fs->feature_incompat = rev == 0 ? 0u : u32(sb + 96);
    fs->feature_ro_compat = rev == 0 ? 0u : u32(sb + 100);
    incompat = fs->feature_incompat;
    first_ino = rev == 0 ? 11u : u32(sb + 84);

    if (rev > 1u || !fs->blocks_count || !fs->inodes_count ||
        !fs->blocks_per_group || !fs->inodes_per_group ||
        fs->first_data_block != (fs->block_size == 1024u ? 1u : 0u) ||
        fs->inode_size < 128u || fs->inode_size > 256u ||
        (fs->inode_size & 3u) || fs->block_size % fs->inode_size)
        return E_CORRUPT;
    if ((incompat & ~EXT2_INCOMPAT_SUPPORTED) != 0u ||
        (fs->feature_ro_compat & ~(0x0001u | EXT2_LARGE_FILE)) != 0u)
        return E_UNSUPPORTED;
    if (first_ino < 11u && rev != 0u) return E_CORRUPT;

    data_blocks = (uint64_t)fs->blocks_count - fs->first_data_block;
    groups_b = (data_blocks + fs->blocks_per_group - 1u) / fs->blocks_per_group;
    if (!data_blocks || !groups_b || groups_b > UINT32_MAX)
        return E_CORRUPT;
    fs->groups_count = (uint32_t)groups_b;
    fs->mounted = 1;
    return 0;
}

static int inode_read(yorb_ext2_t *fs, uint32_t ino, uint8_t *inode,
                      uint8_t *scratch) {
    uint32_t group, index, gd_block, gd_off, table;
    uint64_t gd_byte, inode_byte;
    int rc;
    if (!ino || ino > fs->inodes_count) return E_NOT_FOUND;
    group = (ino - 1u) / fs->inodes_per_group;
    index = (ino - 1u) % fs->inodes_per_group;
    if (group >= fs->groups_count) return E_CORRUPT;
    gd_byte = (uint64_t)group * 32u;
    gd_block = (fs->block_size == 1024u ? 2u : 1u) +
               (uint32_t)(gd_byte / fs->block_size);
    gd_off = (uint32_t)(gd_byte % fs->block_size);
    rc = block_read(fs, gd_block, scratch);
    if (rc) return rc;
    table = u32(scratch + gd_off + 8u);
    if (!table || table >= fs->blocks_count) return E_CORRUPT;
    inode_byte = (uint64_t)index * fs->inode_size;
    rc = block_read(fs, table + (uint32_t)(inode_byte / fs->block_size), scratch);
    if (rc) return rc;
    memcpy(inode, scratch + (uint32_t)(inode_byte % fs->block_size),
           fs->inode_size);
    return 0;
}

static int map_block(yorb_ext2_t *fs, const uint8_t *ino, uint64_t logical,
                     uint32_t *physical, uint8_t *scratch) {
    uint64_t n = fs->block_size / 4u, divisor, index;
    uint32_t ptr;
    int depth, rc, i;
    if (logical < 12u) {
        *physical = u32(ino + 40u + (uint32_t)logical * 4u);
        return 0;
    }
    logical -= 12u;
    if (logical < n) { ptr = u32(ino + 88u); depth = 1; }
    else if ((logical -= n) < n*n) { ptr = u32(ino + 92u); depth = 2; }
    else {
        logical -= n*n;
        if (logical >= n*n*n) return E_UNSUPPORTED;
        ptr = u32(ino + 96u); depth = 3;
    }
    if (!ptr) { *physical = 0; return 0; }
    while (depth) {
        divisor = 1u;
        for (i = 1; i < depth; ++i) divisor *= n;
        index = logical / divisor;
        logical %= divisor;
        if (index >= n) return E_CORRUPT;
        rc = block_read(fs, ptr, scratch);
        if (rc) return rc;
        ptr = u32(scratch + (uint32_t)index * 4u);
        if (!ptr) { *physical = 0; return 0; }
        --depth;
    }
    if (ptr >= fs->blocks_count) return E_CORRUPT;
    *physical = ptr;
    return 0;
}

static int inode_read_bytes(yorb_ext2_t *fs, const uint8_t *ino,
                            uint64_t offset, uint8_t *out, size_t length,
                            uint8_t *scratch, uint8_t *data) {
    while (length) {
        uint32_t within = (uint32_t)(offset % fs->block_size), physical;
        size_t amount = fs->block_size - within;
        int rc;
        if (amount > length) amount = length;
        rc = map_block(fs, ino, offset / fs->block_size, &physical, scratch);
        if (rc) return rc;
        if (!physical) memset(out, 0, amount);
        else {
            rc = block_read(fs, physical, data);
            if (rc) return rc;
            memcpy(out, data + within, amount);
        }
        offset += amount; out += amount; length -= amount;
    }
    return 0;
}

static uint64_t get_size(yorb_ext2_t *fs, const uint8_t *ino) {
    uint64_t size = u32(ino + 4u);
    if ((u16(ino) & S_IFMT) == S_IFREG &&
        (fs->feature_ro_compat & EXT2_LARGE_FILE))
        size |= (uint64_t)u32(ino + 108u) << 32;
    return size;
}

static int find_in_dir(yorb_ext2_t *fs, const uint8_t *dir,
                       const char *name, size_t name_len, uint32_t *found,
                       uint8_t *scratch, uint8_t *data) {
    uint64_t size = get_size(fs, dir), off = 0;
    while (off < size) {
        uint32_t physical;
        size_t pos, limit = fs->block_size;
        int rc = map_block(fs, dir, off / fs->block_size, &physical, scratch);
        if (rc) return rc;
        if (!physical) return E_CORRUPT;
        rc = block_read(fs, physical, data);
        if (rc) return rc;
        if (size - off < limit) limit = (size_t)(size - off);
        for (pos = (size_t)(off % fs->block_size); pos + 8u <= limit;) {
            const uint8_t *ent = data + pos;
            uint32_t ino = u32(ent);
            uint16_t rec = u16(ent + 4u);
            uint16_t nlen = (fs->feature_incompat & EXT2_FILETYPE)
                ? ent[6] : u16(ent + 6u);
            if (rec < 8u || (rec & 3u) || rec > limit - pos ||
                nlen > rec - 8u) return E_CORRUPT;
            if (ino && nlen == name_len &&
                memcmp(ent + 8u, name, name_len) == 0) {
                *found = ino;
                return 0;
            }
            pos += rec;
        }
        off += limit - (size_t)(off % fs->block_size);
    }
    return E_NOT_FOUND;
}

static int resolve_path(yorb_ext2_t *fs, const char *path, uint8_t *result,
                        uint8_t *scratch, uint8_t *data) {
    uint8_t current[256], next[256];
    uint32_t ino = EXT2_ROOT_INO;
    const char *p = path;
    int rc;
    if (!path || !*path) return E_ARG;
    while (*p == '/') ++p;
    if (!*p) return inode_read(fs, ino, result, scratch);
    while (*p) {
        char component[256];
        size_t n = 0;
        uint8_t *dir = current;
        while (*p && *p != '/') {
            if (n == sizeof(component) - 1u) return E_UNSUPPORTED;
            component[n++] = *p++;
        }
        component[n] = 0;
        while (*p == '/') ++p;
        if (!n || (n == 1u && component[0] == '.') ||
            (n == 2u && component[0] == '.' && component[1] == '.')) {
            if (n == 1u) continue;
            /* Parent traversal is intentionally rejected for a bounded,
             * root-relative boot path resolver. */
            return E_UNSUPPORTED;
        }
        rc = inode_read(fs, ino, dir, scratch);
        if (rc) return rc;
        if ((u16(dir) & S_IFMT) != S_IFDIR) return E_NOT_FOUND;
        rc = find_in_dir(fs, dir, component, n, &ino, scratch, data);
        if (rc) return rc;
        if (!*p) return inode_read(fs, ino, result, scratch);
        rc = inode_read(fs, ino, next, scratch);
        if (rc) return rc;
        if ((u16(next) & S_IFMT) != S_IFDIR) return E_NOT_FOUND;
    }
    return inode_read(fs, ino, result, scratch);
}

int yorb_ext2_stat(yorb_ext2_t *fs, const char *path,
                   uint64_t *size_out, uint16_t *mode_out) {
    uint8_t ino[256], scratch[4096], data[4096];
    int rc;
    if (!fs || !fs->mounted || !path) return E_ARG;
    rc = resolve_path(fs, path, ino, scratch, data);
    if (rc) return rc;
    if (size_out) *size_out = get_size(fs, ino);
    if (mode_out) *mode_out = u16(ino);
    return 0;
}

int yorb_ext2_read_file(yorb_ext2_t *fs, const char *path,
                        void *destination, size_t capacity,
                        size_t *bytes_read_out) {
    uint8_t ino[256], scratch[4096], data[4096];
    uint64_t size;
    int rc;
    if (!fs || !fs->mounted || !path || (!destination && capacity))
        return E_ARG;
    rc = resolve_path(fs, path, ino, scratch, data);
    if (rc) return rc;
    if ((u16(ino) & S_IFMT) != S_IFREG) return E_NOT_FILE;
    size = get_size(fs, ino);
    if (size > capacity || size > (uint64_t)(size_t)-1) return E_SMALL;
    rc = inode_read_bytes(fs, ino, 0, (uint8_t *)destination,
                          (size_t)size, scratch, data);
    if (rc) return rc;
    if (bytes_read_out) *bytes_read_out = (size_t)size;
    return 0;
}

const char *yorb_ext2_error(int code) {
    switch (code) {
        case 0: return "success";
        case E_ARG: return "invalid argument";
        case E_IO: return "disk read failed";
        case E_MAGIC: return "not an ext2 filesystem";
        case E_UNSUPPORTED: return "unsupported ext2 feature or path";
        case E_CORRUPT: return "corrupt or out-of-range ext2 metadata";
        case E_NOT_FOUND: return "path not found";
        case E_NOT_FILE: return "path is not a regular file";
        case E_SMALL: return "destination buffer is too small";
        default: return "unknown ext2 error";
    }
}
