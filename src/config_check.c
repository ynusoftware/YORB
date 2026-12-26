#include "yorb_config.h"

#include <stdio.h>
#include <stdlib.h>

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    long size;
    char *data;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0 || (size = ftell(f)) < 0 ||
        fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return NULL;
    }
    data = (char *)malloc((size_t)size + 1);
    if (!data) {
        fclose(f);
        return NULL;
    }
    if (fread(data, 1, (size_t)size, f) != (size_t)size) {
        free(data);
        fclose(f);
        return NULL;
    }
    data[size] = '\0';
    fclose(f);
    return data;
}

int main(int argc, char **argv) {
    char *source;
    yorb_config_t cfg;
    size_t i;
    int rc;

    if (argc != 2) {
        fprintf(stderr, "usage: %s <yorb.cfg>\n", argv[0]);
        return 2;
    }
    source = read_file(argv[1]);
    if (!source) {
        perror(argv[1]);
        return 2;
    }
    rc = yorb_config_parse(source, &cfg);
    free(source);
    if (rc) {
        fprintf(stderr, "YORB: %s (%d)\n", yorb_config_error(rc), rc);
        return 1;
    }

    printf("YORB configuration: valid\nArchitectures:");
    for (i = 0; i < cfg.arch_count; ++i)
        printf(" %s", cfg.arches[i] == YORB_ARCH_X86_64 ? "x86_64" : "x86");
    if (cfg.timeout_is_none) printf("\nTimeout: none\n");
    else printf("\nTimeout: %u seconds\n", cfg.timeout_seconds);
    for (i = 0; i < cfg.entry_count; ++i) {
        printf("Entry: %s\n  Kernel: %s\n  Arguments: %s\n",
               cfg.entries[i].name, cfg.entries[i].kernel,
               cfg.entries[i].bootargs[0] ? cfg.entries[i].bootargs : "(none)");
    }
    return 0;
}
