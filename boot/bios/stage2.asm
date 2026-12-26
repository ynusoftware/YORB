BITS 16
ORG 0x8000

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti

    mov si, banner
.print:
    lodsb
    test al, al
    jz .ready
    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    jmp .print

.ready:
    mov si, waiting_message
.wait:
    lodsb
    test al, al
    jz .halt
    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    jmp .wait
.halt:
    cli
    hlt
    jmp .halt

banner: db 13, 10, "YORB BIOS second stage", 13, 10, 0
waiting_message: db "MBR handoff successful. ext2 loader is next.", 13, 10, 0

; The MBR currently reads exactly 32 sectors (16 KiB).
times 16384-($-$$) db 0
