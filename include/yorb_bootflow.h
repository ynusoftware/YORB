#ifndef YORB_BOOTFLOW_H
#define YORB_BOOTFLOW_H
#include "yorb_config.h"
#include "yorb_elf.h"
#include "yorb_ext2.h"
#include <stddef.h>
#include <stdint.h>
typedef struct {
    yorb_entry_t entry;
    yorb_arch_t architecture;
    size_t kernel_size;
    yorb_elf_result_t elf;
} yorb_boot_selection_t;
int yorb_bootflow_select(const yorb_config_t *config, yorb_arch_t architecture,
                         const char *entry_name, yorb_entry_t *selected);
int yorb_bootflow_load(yorb_ext2_t *filesystem,
                      char *config_buffer, size_t config_capacity,
                      void *kernel_buffer, size_t kernel_capacity,
                      const char *entry_name, yorb_arch_t architecture,
                      uint64_t physical_limit,
                      yorb_elf_write_memory_fn write_memory, void *context,
                      yorb_boot_selection_t *selection);
const char *yorb_bootflow_error(int code);
enum {
    YORB_BOOTFLOW_ARGUMENT = -100,
    YORB_BOOTFLOW_CONFIG_IO = -101,
    YORB_BOOTFLOW_CONFIG_PARSE = -102,
    YORB_BOOTFLOW_NO_ENTRY = -103,
    YORB_BOOTFLOW_KERNEL_IO = -104,
    YORB_BOOTFLOW_ELF = -105
};
#endif
