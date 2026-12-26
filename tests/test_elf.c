#include "yorb_elf.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint8_t memory[4096];

static void p16(uint8_t *p, uint16_t v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }
static void p32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8);
    p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
static void p64(uint8_t *p, uint64_t v) {
    p32(p,(uint32_t)v); p32(p+4,(uint32_t)(v>>32));
}
static int write_memory(void *ctx, uint64_t address, const void *data, size_t n) {
    (void)ctx;
    if (address > sizeof(memory) || n > sizeof(memory)-(size_t)address) return -1;
    memcpy(memory+(size_t)address,data,n);
    return 0;
}

static void make_elf64(uint8_t *elf, size_t *size) {
    memset(elf,0,256);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=2; elf[5]=1; elf[6]=1;
    p16(elf+16,2); p16(elf+18,62); p32(elf+20,1);
    p64(elf+24,0x100); p64(elf+32,64);
    p16(elf+52,64); p16(elf+54,56); p16(elf+56,1);
    p32(elf+64,1); p32(elf+68,5);
    p64(elf+72,120); p64(elf+80,0x100); p64(elf+88,0x100);
    p64(elf+96,4); p64(elf+104,16); p64(elf+112,1);
    memcpy(elf+120,"YORB",4);
    *size=124;
}

static void make_elf32(uint8_t *elf, size_t *size) {
    memset(elf,0,160);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    p16(elf+16,2); p16(elf+18,3); p32(elf+20,1);
    p32(elf+24,0x100); p32(elf+28,52);
    p16(elf+40,52); p16(elf+42,32); p16(elf+44,1);
    p32(elf+52,1); p32(elf+56,116); p32(elf+60,0x100);
    p32(elf+64,0x100); p32(elf+68,4); p32(elf+72,12);
    p32(elf+76,5); p32(elf+80,1);
    memcpy(elf+116,"YNU!",4);
    *size=120;
}

int main(void) {
    uint8_t elf[256];
    size_t size;
    yorb_elf_result_t result;

    memset(memory,0xCC,sizeof(memory));
    make_elf64(elf,&size);
    assert(yorb_elf_load(elf,size,YORB_ELF_X86_64,sizeof(memory),
                          write_memory,NULL,&result)==0);
    assert(result.entry==0x100 && result.loaded_segments==1);
    assert(memcmp(memory+0x100,"YORB",4)==0);
    assert(memory[0x104]==0 && memory[0x10F]==0);

    make_elf32(elf,&size);
    assert(yorb_elf_load(elf,size,YORB_ELF_X86,sizeof(memory),
                          write_memory,NULL,&result)==0);
    assert(result.entry==0x100 && result.loaded_segments==1);
    assert(memcmp(memory+0x100,"YNU!",4)==0);
    assert(memory[0x10B]==0);

    elf[0]=0;
    assert(yorb_elf_load(elf,size,YORB_ELF_X86,sizeof(memory),
                          write_memory,NULL,&result)!=0);
    make_elf64(elf,&size);
    assert(yorb_elf_load(elf,size,YORB_ELF_X86_64,0x108,
                          write_memory,NULL,&result)!=0);
    puts("ELF32/ELF64 validation and segment loading tests passed");
    return 0;
}
