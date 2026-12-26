#include "yorb_config.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    static const char valid[] =
        "sys: x86_64, x86\n"
        "tmo: none\n"
        "\n"
        "entrypar: Yumnei {\n"
        "    boot your/kernel/directory/kernel.elf\n"
        "    bootargs --MBR --txt --NOVGA\n"
        "}\n";
    static const char invalid[] =
        "sys: arm64\n"
        "tmo: none\n"
        "entrypar: Broken {\n"
        " boot kernel.elf\n"
        "}\n";
    yorb_config_t cfg;

    assert(yorb_config_parse(valid, &cfg) == 0);
    assert(cfg.arch_count == 2);
    assert(cfg.arches[0] == YORB_ARCH_X86_64);
    assert(cfg.arches[1] == YORB_ARCH_X86);
    assert(cfg.timeout_is_none);
    assert(cfg.entry_count == 1);
    assert(cfg.entries[0].has_kernel);
    assert(cfg.entries[0].name[0] == 'Y');
    assert(cfg.entries[0].bootargs[0] == '-');

    assert(yorb_config_parse(invalid, &cfg) != 0);
    puts("YORB config parser tests passed.");
    return 0;
}
