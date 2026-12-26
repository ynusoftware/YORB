BITS 16
ORG 0x7C00

%define STAGE2_SEGMENT 0x0000
%define STAGE2_OFFSET  0x8000
%define STAGE2_SECTORS 32

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti
    mov [boot_drive], dl

    ; Require BIOS Enhanced Disk Drive (INT 13h extensions).
    mov ah, 0x41
    mov bx, 0x55AA
    mov dl, [boot_drive]
    int 0x13
    jc disk_error
    cmp bx, 0xAA55
    jne disk_error
    test cx, 1
    jz disk_error

    ; Load the fixed-size second stage from LBAs 1..32.
    mov si, disk_address_packet
    mov dl, [boot_drive]
    mov ah, 0x42
    int 0x13
    jc disk_error

    mov dl, [boot_drive]
    jmp STAGE2_SEGMENT:STAGE2_OFFSET

disk_error:
    mov si, error_message
.print:
    lodsb
    test al, al
    jz .halt
    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    jmp .print
.halt:
    cli
    hlt
    jmp .halt

boot_drive: db 0

disk_address_packet:
    db 0x10, 0
    dw STAGE2_SECTORS
    dw STAGE2_OFFSET
    dw STAGE2_SEGMENT
    dq 1

error_message: db "YORB: BIOS disk read failed", 0

times 446-($-$$) db 0
times 64 db 0
dw 0xAA55
