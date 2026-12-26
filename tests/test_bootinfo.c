#include "yorb_bootinfo.h"

#include <assert.h>
#include <stddef.h>
#include <stdio.h>

int main(void) {
    assert(offsetof(yorb_boot_info_t, magic)==0);
    assert(offsetof(yorb_boot_info_t, architecture)==16);
    assert(offsetof(yorb_boot_info_t, boot_drive)==24);
    assert(offsetof(yorb_boot_info_t, boot_partition_lba)==32);
    assert(offsetof(yorb_boot_info_t, kernel_entry)==48);
    assert(offsetof(yorb_boot_info_t, command_line_phys)==56);
    assert(offsetof(yorb_boot_info_t, memory_map_phys)==80);
    assert(offsetof(yorb_boot_info_t, entry_name)==88);
    assert(sizeof(yorb_boot_info_t)==120);
    assert(sizeof(yorb_memory_map_entry_t)==24);
    puts("boot information ABI layout tests passed");
    return 0;
}
