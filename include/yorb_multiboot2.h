#ifndef YORB_MULTIBOOT2_H
#define YORB_MULTIBOOT2_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint64_t base;
    uint64_t length;
    uint32_t type;
    uint32_t reserved;
} yorb_e820_entry_t;
/* Build a Multiboot2 information block from BIOS E820 entries.
 * Returns 0 on success; output_size receives the exact byte count.
 * The caller must place the resulting block at an 8-byte-aligned address
 * below the kernel's identity-mapped physical limit. */
int yorb_multiboot2_build(void *buffer, size_t capacity,
                          const yorb_e820_entry_t *memory_map,
                          size_t memory_map_count,
                          const char *command_line,
                          size_t *output_size);
#endif
