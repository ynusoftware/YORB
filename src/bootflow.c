#include "yorb_bootflow.h"
#include <string.h>

int yorb_bootflow_select(const yorb_config_t *config, yorb_arch_t architecture,
                         const char *entry_name, yorb_entry_t *selected) {
    size_t i;
    int supports_arch = 0;
    if (!config || !selected ||
        (architecture != YORB_ARCH_X86 && architecture != YORB_ARCH_X86_64))
        return YORB_BOOTFLOW_ARGUMENT;
    for (i = 0; i < config->arch_count; ++i)
        if (config->arches[i] == architecture) { supports_arch = 1; break; }
    if (!supports_arch) return YORB_BOOTFLOW_NO_ENTRY;
    for (i = 0; i < config->entry_count; ++i) {
        const yorb_entry_t *candidate = &config->entries[i];
        if (entry_name && *entry_name && strcmp(candidate->name, entry_name))
            continue;
        if (!candidate->has_kernel || !candidate->kernel[0]) continue;
        *selected = *candidate;
        return 0;
    }
    return YORB_BOOTFLOW_NO_ENTRY;
}

int yorb_bootflow_load(yorb_ext2_t *filesystem,
                      char *config_buffer, size_t config_capacity,
                      void *kernel_buffer, size_t kernel_capacity,
                      const char *entry_name, yorb_arch_t architecture,
                      uint64_t physical_limit,
                      yorb_elf_write_memory_fn write_memory, void *context,
                      yorb_boot_selection_t *selection) {
    yorb_config_t config;
    yorb_entry_t entry;
    size_t config_size = 0, kernel_size = 0;
    yorb_elf_result_t elf;
    int rc;
    if (!filesystem || !filesystem->mounted || !config_buffer ||
        config_capacity < 2u || !kernel_buffer || !kernel_capacity ||
        !write_memory || !selection)
        return YORB_BOOTFLOW_ARGUMENT;

    rc = yorb_ext2_read_file(filesystem, "/yorb.cfg", config_buffer,
                             config_capacity - 1u, &config_size);
    if (rc != 0) return YORB_BOOTFLOW_CONFIG_IO;
    config_buffer[config_size] = '\0';
    rc = yorb_config_parse(config_buffer, &config);
    if (rc != 0) return YORB_BOOTFLOW_CONFIG_PARSE;
    rc = yorb_bootflow_select(&config, architecture, entry_name, &entry);
    if (rc != 0) return rc;

    /* Always use the exact path declared by the selected configuration entry. */
    rc = yorb_ext2_read_file(filesystem, entry.kernel, kernel_buffer,
                             kernel_capacity, &kernel_size);
    if (rc != 0) return YORB_BOOTFLOW_KERNEL_IO;
    rc = yorb_elf_load(kernel_buffer, kernel_size,
                       architecture == YORB_ARCH_X86_64
                           ? YORB_ELF_X86_64 : YORB_ELF_X86,
                       physical_limit, write_memory, context, &elf);
    if (rc != 0) return YORB_BOOTFLOW_ELF;
    memset(selection, 0, sizeof(*selection));
    selection->entry = entry;
    selection->architecture = architecture;
    selection->kernel_size = kernel_size;
    selection->elf = elf;
    return 0;
}

const char *yorb_bootflow_error(int code) {
    switch (code) {
        case 0: return "success";
        case YORB_BOOTFLOW_ARGUMENT: return "invalid boot-flow argument";
        case YORB_BOOTFLOW_CONFIG_IO: return "could not read /yorb.cfg";
        case YORB_BOOTFLOW_CONFIG_PARSE: return "yorb.cfg is invalid";
        case YORB_BOOTFLOW_NO_ENTRY: return "no matching boot entry for this architecture";
        case YORB_BOOTFLOW_KERNEL_IO: return "could not read the configured kernel path";
        case YORB_BOOTFLOW_ELF: return "configured kernel is not a loadable ELF for this architecture";
        default: return "unknown boot-flow error";
    }
}
