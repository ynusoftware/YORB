#include "yorb_ext2.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SECTORS 128u
static uint8_t disk[SECTORS * 512u];

static void p16(uint8_t *p, uint16_t v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }
static void p32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8);
    p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
static int mock_read(void *ctx, uint64_t lba, uint32_t count, void *out) {
    (void)ctx;
    if (lba > SECTORS || count > SECTORS-lba) return -1;
    memcpy(out, disk+(size_t)lba*512u, (size_t)count*512u);
    return 0;
}
static uint8_t *block(unsigned n) { return disk+(size_t)n*1024u; }

int main(void) {
    yorb_ext2_t fs;
    yorb_ext2_device_t dev={mock_read,NULL,0,SECTORS};
    uint8_t *sb=block(1), *gd=block(2), *itable=block(5);
    uint8_t *root, *file;
    uint8_t output[64]={0};
    size_t got=0;
    uint64_t size=0;
    uint16_t mode=0;
    const char expected[]="sys: x86_64\n";

    memset(disk,0,sizeof(disk));
    p32(sb+0,32); p32(sb+4,64); p32(sb+20,1);
    p32(sb+24,0); p32(sb+32,63); p32(sb+40,32);
    p16(sb+56,0xEF53); p32(sb+76,1); p32(sb+84,11); p16(sb+88,128);
    p32(gd+8,5); /* inode table starts at block 5 */

    root=itable+128; /* inode 2 */
    p16(root,0x41ED); p32(root+4,1024); p32(root+40,9);
    file=block(6)+256; /* inode 11 */
    p16(file,0x81A4); p32(file+4,(uint32_t)(sizeof(expected)-1));
    p32(file+40,10);

    /* Root directory: '.', '..', and 'yorb.cfg'. */
    p32(block(9)+0,2); p16(block(9)+4,12); block(9)[6]=1;
    block(9)[8]='.';
    p32(block(9)+12,2); p16(block(9)+16,12); block(9)[18]=2;
    block(9)[20]='.'; block(9)[21]='.';
    p32(block(9)+24,11); p16(block(9)+28,1000); block(9)[30]=8;
    memcpy(block(9)+32,"yorb.cfg",8);
    memcpy(block(10),expected,sizeof(expected)-1);

    assert(yorb_ext2_mount(&fs,&dev)==0);
    assert(fs.mounted && fs.block_size==1024 && fs.groups_count==1);
    assert(yorb_ext2_stat(&fs,"/yorb.cfg",&size,&mode)==0);
    assert(size==sizeof(expected)-1 && (mode&0xF000)==0x8000);
    assert(yorb_ext2_read_file(&fs,"/yorb.cfg",output,sizeof(output),&got)==0);
    assert(got==sizeof(expected)-1);
    assert(memcmp(output,expected,got)==0);
    assert(yorb_ext2_stat(&fs,"/missing",&size,&mode)==-6);

    p16(sb+56,0);
    assert(yorb_ext2_mount(&fs,&dev)==-3);
    puts("ext2 mount, path lookup, and file read tests passed");
    return 0;
}
