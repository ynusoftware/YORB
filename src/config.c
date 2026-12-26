#include "yorb_config.h"

#include <ctype.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

enum {
    ERR_ARGUMENT = -1,
    ERR_SYNTAX = -2,
    ERR_LIMIT = -3,
    ERR_VALUE = -4,
    ERR_DUPLICATE = -5,
    ERR_INCOMPLETE = -6
};

static char *trim(char *s) {
    char *end;
    while (*s && isspace((unsigned char)*s)) ++s;
    end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1])) --end;
    *end = '\0';
    return s;
}

static int copy_value(char *dst, size_t cap, const char *src) {
    size_t n = strlen(src);
    if (n == 0 || n >= cap) return 0;
    memcpy(dst, src, n + 1);
    return 1;
}

static int parse_arches(char *value, yorb_config_t *cfg) {
    char *part = value;
    while (part) {
        char *comma = strchr(part, ',');
        char *name;
        size_t i;
        yorb_arch_t arch;
        if (comma) *comma = '\0';
        name = trim(part);
        if (strcmp(name, "x86_64") == 0) arch = YORB_ARCH_X86_64;
        else if (strcmp(name, "x86") == 0) arch = YORB_ARCH_X86;
        else return ERR_VALUE;
        for (i = 0; i < cfg->arch_count; ++i)
            if (cfg->arches[i] == arch) return ERR_DUPLICATE;
        if (cfg->arch_count == YORB_MAX_ARCHES) return ERR_LIMIT;
        cfg->arches[cfg->arch_count++] = arch;
        part = comma ? comma + 1 : NULL;
    }
    return cfg->arch_count ? 0 : ERR_VALUE;
}

static int parse_timeout(char *value, yorb_config_t *cfg) {
    char *end;
    unsigned long n;
    if (strcmp(value, "none") == 0) {
        cfg->timeout_is_none = 1;
        return 0;
    }
    if (!*value || *value == '-') return ERR_VALUE;
    n = strtoul(value, &end, 10);
    if (*end || n > UINT_MAX) return ERR_VALUE;
    cfg->timeout_seconds = (unsigned int)n;
    cfg->timeout_is_none = 0;
    return 0;
}

int yorb_config_parse(const char *source, yorb_config_t *out) {
    char line[512];
    size_t line_no = 0;
    const char *cursor;
    yorb_entry_t *entry = NULL;
    int saw_sys = 0, saw_tmo = 0;

    if (!source || !out) return ERR_ARGUMENT;
    memset(out, 0, sizeof(*out));

    cursor = source;
    while (*cursor) {
        size_t len = 0;
        char *text, *colon, *value;
        while (cursor[len] && cursor[len] != '\n') ++len;
        if (len >= sizeof(line)) return ERR_LIMIT;
        memcpy(line, cursor, len);
        line[len] = '\0';
        cursor += len;
        if (*cursor == '\n') ++cursor;
        ++line_no;

        text = trim(line);
        if (!*text || *text == '#') continue;

        if (entry) {
            if (strcmp(text, "}") == 0) {
                if (!entry->has_kernel) return ERR_INCOMPLETE;
                entry = NULL;
                continue;
            }
            if (strncmp(text, "boot ", 5) == 0) {
                if (entry->has_kernel || !copy_value(entry->kernel, sizeof(entry->kernel), trim(text + 5)))
                    return ERR_VALUE;
                entry->has_kernel = 1;
                continue;
            }
            if (strncmp(text, "bootargs ", 9) == 0) {
                if (entry->bootargs[0] || !copy_value(entry->bootargs, sizeof(entry->bootargs), trim(text + 9)))
                    return ERR_VALUE;
                continue;
            }
            return ERR_SYNTAX;
        }

        if (strncmp(text, "entrypar:", 9) == 0) {
            char *name = trim(text + 9);
            char *brace = strchr(name, '{');
            if (!brace || brace[1] != '\0') return ERR_SYNTAX;
            *brace = '\0';
            name = trim(name);
            if (!*name || strlen(name) >= YORB_NAME_MAX) return ERR_VALUE;
            if (out->entry_count == YORB_MAX_ENTRIES) return ERR_LIMIT;
            {
                size_t i;
                for (i = 0; i < out->entry_count; ++i)
                    if (strcmp(out->entries[i].name, name) == 0) return ERR_DUPLICATE;
            }
            entry = &out->entries[out->entry_count++];
            memset(entry, 0, sizeof(*entry));
            strcpy(entry->name, name);
            continue;
        }

        colon = strchr(text, ':');
        if (!colon) return ERR_SYNTAX;
        *colon = '\0';
        value = trim(colon + 1);
        text = trim(text);
        if (strcmp(text, "sys") == 0) {
            int rc;
            if (saw_sys) return ERR_DUPLICATE;
            saw_sys = 1;
            rc = parse_arches(value, out);
            if (rc) return rc;
        } else if (strcmp(text, "tmo") == 0) {
            int rc;
            if (saw_tmo) return ERR_DUPLICATE;
            saw_tmo = 1;
            rc = parse_timeout(value, out);
            if (rc) return rc;
        } else {
            return ERR_SYNTAX;
        }
    }

    if (entry) return ERR_INCOMPLETE;
    if (!saw_sys || !saw_tmo || out->entry_count == 0) return ERR_INCOMPLETE;
    return 0;
}

const char *yorb_config_error(int code) {
    switch (code) {
        case 0: return "success";
        case ERR_ARGUMENT: return "invalid parser argument";
        case ERR_SYNTAX: return "invalid configuration syntax";
        case ERR_LIMIT: return "configuration limit exceeded";
        case ERR_VALUE: return "invalid directive value";
        case ERR_DUPLICATE: return "duplicate directive or entry";
        case ERR_INCOMPLETE: return "missing required directive or entry field";
        default: return "unknown configuration error";
    }
}
