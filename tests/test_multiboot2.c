#include "yorb_multiboot2.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static uint32_t r32(const uint8_t*p){return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t r64(const uint8_t*p){return r32(p)|((uint64_t)r32(p+4)<<32);}
int main(void){
 uint8_t b[256]; size_t n=0;
 const yorb_e820_entry_t m[]={{0,0x9fc00,1,0},{0x100000,0x7f00000,1,0},{0x9fc00,0x60400,2,0}};
 assert(yorb_multiboot2_build(b,sizeof b,m,3,"--MBR --txt",&n)==0);
 assert((n&7u)==0 && r32(b)==n && r32(b+4)==0);
 assert(r32(b+8)==1 && strcmp((char*)b+16,"--MBR --txt")==0);
 size_t mo=8u+((8u+strlen("--MBR --txt")+1u+7u)&~7u);
 assert(r32(b+mo)==6 && r32(b+mo+4)==88 && r32(b+mo+8)==24);
 assert(r64(b+mo+16+24)==0x100000 && r32(b+mo+16+16)==1);
 size_t eo=mo+((88u+7u)&~7u);
 assert(r32(b+eo)==0 && r32(b+eo+4)==8);
 assert(yorb_multiboot2_build(b,32,m,3,NULL,&n)!=0);
 puts("Multiboot2 information builder tests passed");
 return 0;
}
