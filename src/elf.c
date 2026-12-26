#include "yorb_elf.h"

#include <string.h>

enum { E_ARG=-1, E_FORMAT=-2, E_ARCH=-3, E_RANGE=-4,
       E_LAYOUT=-5, E_MEMORY=-6, E_ENTRY=-7, E_LIMIT=-8 };

#define ELF_MAX_PHDRS 128u
#define PT_LOAD 1u
#define PF_X 1u
#define ET_EXEC 2u
#define EM_386 3u
#define EM_X86_64 62u

typedef struct {
    uint64_t offset, vaddr, paddr, filesz, memsz, align, physical;
    uint32_t flags;
} load_segment_t;

static uint16_t rd16(const uint8_t *p) {
    return (uint16_t)p[0] | (uint16_t)((uint16_t)p[1] << 8);
}
static uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint64_t rd64(const uint8_t *p) {
    return (uint64_t)rd32(p) | ((uint64_t)rd32(p + 4) << 32);
}
static int range_ok(uint64_t total, uint64_t offset, uint64_t length) {
    return offset <= total && length <= total - offset;
}
static int power_of_two(uint64_t n) {
    return n && !(n & (n - 1u));
}

int yorb_elf_load(const void *image_ptr, size_t image_size,
                  yorb_elf_arch_t expected_arch, uint64_t physical_limit,
                  yorb_elf_write_memory_fn write_memory, void *context,
                  yorb_elf_result_t *result) {
    const uint8_t *image = (const uint8_t *)image_ptr;
    load_segment_t segments[ELF_MAX_PHDRS];
    uint64_t entry, phoff;
    uint16_t phentsize, phnum, machine;
    uint32_t i, count = 0;
    int is64;

    if (!image || !write_memory || !result ||
        (expected_arch != YORB_ELF_X86 && expected_arch != YORB_ELF_X86_64))
        return E_ARG;
    memset(result, 0, sizeof(*result));
    if (image_size < 16u || image[0] != 0x7Fu ||
        image[1] != 'E' || image[2] != 'L' || image[3] != 'F' ||
        image[5] != 1u || image[6] != 1u) return E_FORMAT;

    is64 = image[4] == 2u;
    if ((!is64 && image[4] != 1u) ||
        (is64 != (expected_arch == YORB_ELF_X86_64))) return E_ARCH;
    if (!range_ok(image_size, 0, is64 ? 64u : 52u)) return E_FORMAT;
    if (rd16(image + 16) != ET_EXEC || rd32(image + 20) != 1u) return E_FORMAT;
    machine = rd16(image + 18);
    if ((expected_arch == YORB_ELF_X86 && machine != EM_386) ||
        (expected_arch == YORB_ELF_X86_64 && machine != EM_X86_64))
        return E_ARCH;

    entry = is64 ? rd64(image + 24) : rd32(image + 24);
    phoff = is64 ? rd64(image + 32) : rd32(image + 28);
    phentsize = rd16(image + (is64 ? 54 : 42));
    phnum = rd16(image + (is64 ? 56 : 44));
    if (!phnum || phnum > ELF_MAX_PHDRS ||
        phentsize < (is64 ? 56u : 32u) ||
        !range_ok(image_size, phoff, (uint64_t)phentsize * phnum))
        return E_FORMAT;

    for (i = 0; i < phnum; ++i) {
        const uint8_t *ph = image + (size_t)phoff + (size_t)i * phentsize;
        load_segment_t seg;
        uint32_t type = rd32(ph);
        if (type != PT_LOAD) continue;
        memset(&seg, 0, sizeof(seg));
        if (is64) {
            seg.flags = rd32(ph + 4);
            seg.offset = rd64(ph + 8);
            seg.vaddr = rd64(ph + 16);
            seg.paddr = rd64(ph + 24);
            seg.filesz = rd64(ph + 32);
            seg.memsz = rd64(ph + 40);
            seg.align = rd64(ph + 48);
        } else {
            seg.offset = rd32(ph + 4);
            seg.vaddr = rd32(ph + 8);
            seg.paddr = rd32(ph + 12);
            seg.filesz = rd32(ph + 16);
            seg.memsz = rd32(ph + 20);
            seg.flags = rd32(ph + 24);
            seg.align = rd32(ph + 28);
        }
        if (seg.filesz > seg.memsz ||
            !range_ok(image_size, seg.offset, seg.filesz) ||
            seg.memsz > (uint64_t)(size_t)-1 ||
            seg.paddr > UINT64_MAX - seg.memsz ||
            seg.vaddr > UINT64_MAX - seg.memsz)
            return E_RANGE;
        if (seg.align > 1u &&
            (!power_of_two(seg.align) ||
             ((seg.vaddr - seg.offset) & (seg.align - 1u)) != 0u))
            return E_LAYOUT;
        seg.physical = seg.paddr ? seg.paddr : seg.vaddr;
        if (seg.physical > physical_limit ||
            seg.memsz > physical_limit - seg.physical)
            return E_RANGE;
        if (seg.memsz) {
            uint32_t j;
            for (j = 0; j < count; ++j) {
                uint64_t a0 = segments[j].physical;
                uint64_t a1 = a0 + segments[j].memsz;
                uint64_t b0 = seg.physical;
                uint64_t b1 = b0 + seg.memsz;
                if (a0 < b1 && b0 < a1) return E_LAYOUT;
            }
        }
        if (count == ELF_MAX_PHDRS) return E_LIMIT;
        segments[count++] = seg;
    }

    if (!count) return E_FORMAT;
    {
        int entry_ok = 0;
        for (i = 0; i < count; ++i) {
            uint64_t end = segments[i].vaddr + segments[i].memsz;
            if ((segments[i].flags & PF_X) && entry >= segments[i].vaddr &&
                entry < end) entry_ok = 1;
        }
        if (!entry_ok) return E_ENTRY;
    }

    for (i = 0; i < count; ++i) {
        static const uint8_t zeros[256] = {0};
        const load_segment_t *seg = &segments[i];
        uint64_t left;
        if (seg->filesz && write_memory(context, seg->physical,
                image + (size_t)seg->offset, (size_t)seg->filesz) != 0)
            return E_MEMORY;
        left = seg->memsz - seg->filesz;
        while (left) {
            size_t amount = left > sizeof(zeros) ? sizeof(zeros) : (size_t)left;
            if (write_memory(context, seg->physical + seg->filesz +
                             (seg->memsz - seg->filesz - left),
                             zeros, amount) != 0) return E_MEMORY;
            left -= amount;
        }
    }
    result->entry = entry;
    result->loaded_segments = count;
    return 0;
}

const char *yorb_elf_error(int code) {
    switch (code) {
        case 0: return "success";
        case E_ARG: return "invalid ELF loader argument";
        case E_FORMAT: return "invalid or unsupported ELF format";
        case E_ARCH: return "ELF architecture mismatch";
        case E_RANGE: return "ELF segment range is invalid";
        case E_LAYOUT: return "ELF segment layout is invalid";
        case E_MEMORY: return "physical memory write failed";
        case E_ENTRY: return "ELF entry is not inside an executable segment";
        case E_LIMIT: return "ELF program-header limit exceeded";
        default: return "unknown ELF loader error";
    }
}
