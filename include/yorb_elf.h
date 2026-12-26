#ifndef YORB_ELF_H
#define YORB_ELF_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    YORB_ELF_X86 = 1,
    YORB_ELF_X86_64 = 2
} yorb_elf_arch_t;

typedef int (*yorb_elf_write_memory_fn)(
    void *context, uint64_t physical_address, const void *data, size_t length);

typedef struct {
    uint64_t entry;
    uint32_t loaded_segments;
} yorb_elf_result_t;

/* Load little-endian ET_EXEC ELF32/i386 or ELF64/x86-64 PT_LOAD segments.
 * physical_limit is an exclusive upper bound for physical writes.
 * The callback must make the requested physical memory writable.
 * All headers and segment ranges are validated before the first write. */
int yorb_elf_load(const void *image, size_t image_size,
                  yorb_elf_arch_t expected_arch, uint64_t physical_limit,
                  yorb_elf_write_memory_fn write_memory, void *context,
                  yorb_elf_result_t *result);
const char *yorb_elf_error(int code);

#endif
