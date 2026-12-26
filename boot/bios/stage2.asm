BITS 16
ORG 0x8000

%define MBR_PARTITION_TABLE 0x7DBE
%define SUPERBLOCK_BUFFER  0x0600

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti
    mov [boot_drive], dl

    mov si, banner
    call puts

    ; Confirm EDD support before attempting any partition reads.
    mov ah, 0x41
    mov bx, 0x55AA
    mov dl, [boot_drive]
    int 0x13
    jc edd_error
    cmp bx, 0xAA55
    jne edd_error
    test cx, 1
    jz edd_error

    call find_ext2_partition
    jc no_ext2

    mov si, found_message
    call puts
    mov eax, [partition_lba]
    call print_hex32
    mov si, next_message
    call puts
.halt:
    cli
    hlt
    jmp .halt

edd_error:
    mov si, edd_message
    call puts
    jmp .halt

no_ext2:
    mov si, no_ext2_message
    call puts
    jmp .halt

; Scan all four primary MBR entries. A partition is accepted only when
; its ext2 superblock magic is present at partition_start + sector 2.
find_ext2_partition:
    mov di, MBR_PARTITION_TABLE
    mov cx, 4
.scan:
    cmp byte [di + 4], 0
    je .next
    mov eax, [di + 8]
    test eax, eax
    jz .next
    mov [partition_lba], eax
    add eax, 2
    jc .next
    mov bx, SUPERBLOCK_BUFFER
    xor ax, ax
    mov es, ax
    mov eax, [partition_lba]
    add eax, 2
    call yorb_bios_read_sector
    jc .next
    cmp word [SUPERBLOCK_BUFFER + 56], 0xEF53
    je .found
.next:
    add di, 16
    loop .scan
    stc
    ret
.found:
    clc
    ret

; BIOS EDD single-sector read.
; Input: EAX = 32-bit LBA, ES:BX = destination.
; Output: CF clear on success, set on failure.
yorb_bios_read_sector:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    mov [dap_lba], eax
    mov dword [dap_lba + 4], 0
    mov [dap_offset], bx
    mov [dap_segment], es
    mov word [dap_count], 1
    mov si, disk_packet
    mov dl, [boot_drive]
    mov ah, 0x42
    int 0x13
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

puts:
    lodsb
    test al, al
    jz .done
    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    jmp puts
.done:
    ret

; Print EAX as eight hexadecimal digits.
print_hex32:
    push ax
    push bx
    push cx
    push dx
    mov cx, 8
    mov bx, eax
.hex:
    rol ebx, 4
    mov al, bl
    and al, 0x0F
    cmp al, 9
    jbe .digit
    add al, 7
.digit:
    add al, '0'
    mov ah, 0x0E
    mov bh, 0
    mov bl, 7
    int 0x10
    loop .hex
    pop dx
    pop cx
    pop bx
    pop ax
    ret

boot_drive: db 0
partition_lba: dd 0

disk_packet:
    db 0x10, 0
dap_count: dw 1
dap_offset: dw SUPERBLOCK_BUFFER
dap_segment: dw 0
dap_lba: dq 0

banner: db 13, 10, "YORB BIOS second stage", 13, 10, 0
edd_message: db "YORB: BIOS EDD reads unavailable", 13, 10, 0
no_ext2_message: db "YORB: no primary ext2 partition found", 13, 10, 0
found_message: db "YORB: ext2 partition found at LBA 0x", 0
next_message: db 13, 10, "Next: load yorb.cfg and ELF kernel.", 13, 10, 0

times 16384-($-$$) db 0
