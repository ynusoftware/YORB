#include "yorb_bootflow.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    const char config_text[] =
        "sys: x86_64, x86\n"
        "tmo: none\n"
        "\n"
        "entrypar: Yumnei {\n"
        "    boot /boot/yn-kernel-x64.elf\n"
        "    bootargs --MBR --txt --NOVGA\n"
        "}\n"
        "entrypar: Recovery {\n"
        "    boot /recovery/recovery-image.elf\n"
        "}\n";
    yorb_config_t config;
    yorb_entry_t selected;
    assert(yorb_config_parse(config_text, &config) == 0);
    assert(yorb_bootflow_select(&config, YORB_ARCH_X86_64, "Yumnei", &selected) == 0);
    assert(strcmp(selected.kernel, "/boot/yn-kernel-x64.elf") == 0);
    assert(strcmp(selected.bootargs, "--MBR --txt --NOVGA") == 0);
    assert(yorb_bootflow_select(&config, YORB_ARCH_X86, "Recovery", &selected) == 0);
    assert(strcmp(selected.kernel, "/recovery/recovery-image.elf") == 0);
    assert(yorb_bootflow_select(&config, YORB_ARCH_X86_64, "Missing", &selected) == YORB_BOOTFLOW_NO_ENTRY);
    assert(yorb_bootflow_select(&config, (yorb_arch_t)99, NULL, &selected) == YORB_BOOTFLOW_ARGUMENT);
    puts("configuration-driven boot entry selection tests passed");
    return 0;
}
