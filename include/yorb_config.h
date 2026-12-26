#ifndef YORB_CONFIG_H
#define YORB_CONFIG_H

#include <stddef.h>

#define YORB_MAX_ENTRIES 8
#define YORB_NAME_MAX 32
#define YORB_PATH_MAX 256
#define YORB_ARGS_MAX 256
#define YORB_MAX_ARCHES 4

typedef enum {
    YORB_ARCH_X86_64 = 1,
    YORB_ARCH_X86 = 2
} yorb_arch_t;

typedef struct {
    char name[YORB_NAME_MAX];
    char kernel[YORB_PATH_MAX];
    char bootargs[YORB_ARGS_MAX];
    int has_kernel;
} yorb_entry_t;

typedef struct {
    yorb_arch_t arches[YORB_MAX_ARCHES];
    size_t arch_count;
    int timeout_is_none;
    unsigned int timeout_seconds;
    yorb_entry_t entries[YORB_MAX_ENTRIES];
    size_t entry_count;
} yorb_config_t;

/* Returns 0 on success; otherwise returns a negative error code. */
int yorb_config_parse(const char *source, yorb_config_t *out);
const char *yorb_config_error(int code);

#endif
