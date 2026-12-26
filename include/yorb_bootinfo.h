#ifndef YORB_BOOTINFO_H
#define YORB_BOOTINFO_H

#include <stddef.h>
#include <stdint.h>

#define YORB_BOOTINFO_MAGIC UINT64_C(0x594F5242424F4F54)
#define YORB_BOOTINFO_VERSION 1u

#define YORB_BOOT_ARCH_X86 1u
#define YORB_BOOT_ARCH_X86_64 2u

#define YORB_BOOT_FLAG_MBR   0x00000001u
#define YORB_BOOT_FLAG_TEXT  0x00000002u
#define YORB_BOOT_FLAG_NOVGA 0x00000004u

#define YORB_MEMORY_USABLE       1u
#define YORB_MEMORY_RESERVED     2u
#define YORB_MEMORY_ACPI_RECLAIM 3u
#define YORB_MEMORY_ACPI_NVS     4u
#define YORB_MEMORY_BAD          5u

typedef struct {
    uint64_t base;
    uint64_t length;
    uint32_t type;
    uint32_t attributes;
} yorb_memory_map_entry_t;

/* Physical addresses are used instead of C pointers so the ABI is identical
 * for 32-bit and 64-bit kernels. All addresses refer to physical memory. */
typedef struct {
    uint64_t magic;
    uint32_t version;
    uint32_t size;
    uint32_t architecture;
    uint32_t flags;
    uint8_t boot_drive;
    uint8_t reserved0[7];
    uint64_t boot_partition_lba;
    uint64_t boot_partition_sectors;
    uint64_t kernel_entry;
    uint64_t command_line_phys;
    uint32_t command_line_length;
    uint32_t memory_map_entry_size;
    uint32_t memory_map_count;
    uint32_t reserved1;
    uint64_t memory_map_phys;
    char entry_name[32];
} yorb_boot_info_t;

#endif
