BITS 16
ORG 0x8000

%define MBR_PARTITION_TABLE 0x7DBE
%define SUPERBLOCK_BUFFER  0x0600
%define E820_BUFFER         0x5000
%define E820_MAX            32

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
    call collect_e820
    jc e820_error
    mov si, e820_message
    call puts
    mov ax, [e820_count]
    call print_hex16
    ; Switch to a flat 32-bit protected-mode runtime.
    cli
    lgdt [gdt_descriptor]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp dword 0x08:protected_mode_entry

halt_forever:
    cli
    hlt
    jmp halt_forever

edd_error:
    mov si, edd_message
    call puts
    jmp halt_forever

no_ext2:
    mov si, no_ext2_message
    call puts
    jmp halt_forever

e820_error:
    mov si, e820_error_message
    call puts
    jmp halt_forever

; Collect up to 32 BIOS E820 records at physical 0x5000.
; Each record is the standard 24-byte ACPI 3.x format.
; Returns CF clear on success, CF set if firmware provides no usable map.
collect_e820:
    pushad
    push es
    xor ax, ax
    mov es, ax
    mov di, E820_BUFFER
    xor ebx, ebx
    mov word [e820_count], 0
.next:
    cmp word [e820_count], E820_MAX
    jae .done
    mov dword [es:di + 20], 1
    mov eax, 0xE820
    mov edx, 0x534D4150
    mov ecx, 24
    int 0x15
    jc .failed
    cmp eax, 0x534D4150
    jne .failed
    cmp ecx, 20
    jb .failed
    ; Ignore zero-length records.
    mov eax, [es:di + 8]
    or eax, [es:di + 12]
    jz .continue
    add di, 24
    inc word [e820_count]
.continue:
    test ebx, ebx
    jnz .next
.done:
    cmp word [e820_count], 0
    je .failed
    pop es
    popad
    clc
    ret
.failed:
    pop es
    popad
    stc
    ret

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

; Input: EAX = 32-bit LBA, ES:BX = 512-byte destination.
; Output: CF clear on success, set on BIOS error.
yorb_bios_read_sector:
    push eax
    push bx
    push cx
    push dx
    push si
    push di
    push ds
    push es
    mov [dap_lba], eax
    mov dword [dap_lba + 4], 0
    mov [dap_offset], bx
    mov [dap_segment], es
    mov word [dap_count], 1
    mov si, disk_packet
    mov dl, [boot_drive]
    mov ah, 0x42
    int 0x13
    pushf
    pop word [bios_flags]
    pop es
    pop ds
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop eax
    test word [bios_flags], 1
    jnz .failed
    clc
    ret
.failed:
    stc
    ret

puts:
    lodsb
    test al, al
    jz .done
    out 0xE9, al
    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    jmp puts
.done:
    ret

print_hex16:
    push ax
    push bx
    push cx
    mov bx, ax
    mov cx, 4
.hex16:
    rol bx, 4
    mov al, bl
    and al, 0x0F
    cmp al, 9
    jbe .digit16
    add al, 7
.digit16:
    add al, '0'
    out 0xE9, al
    mov ah, 0x0E
    mov bh, 0
    mov bl, 7
    int 0x10
    loop .hex16
    pop cx
    pop bx
    pop ax
    ret

print_hex32:
    push eax
    push ebx
    push cx
    push dx
    mov cx, 8
    mov ebx, eax
.hex:
    rol ebx, 4
    mov al, bl
    and al, 0x0F
    cmp al, 9
    jbe .digit
    add al, 7
.digit:
    add al, '0'
    out 0xE9, al
    push bx
    mov ah, 0x0E
    mov bh, 0
    mov bl, 7
    int 0x10
    pop bx
    loop .hex
    pop dx
    pop cx
    pop ebx
    pop eax
    ret


; Flat 32-bit protected-mode GDT.
align 8
gdt_start:
    dq 0
    ; 4 GiB code segment, selector 0x08.
    dw 0xFFFF, 0x0000
    db 0x00, 0x9A, 0xCF, 0x00
    ; 4 GiB data segment, selector 0x10.
    dw 0xFFFF, 0x0000
    db 0x00, 0x92, 0xCF, 0x00
gdt_end:
gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

BITS 32
protected_mode_entry:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x7C00
    cld
    mov esi, pm_message
    call pm_puts

    ; Re-read the ext2 superblock using primary-master ATA PIO.
    mov eax, [partition_lba]
    add eax, 2
    jc ata_error
    mov edi, SUPERBLOCK_BUFFER
    call ata_pio_read_sector
    jc ata_error
    cmp word [SUPERBLOCK_BUFFER + 56], 0xEF53
    jne ata_magic_error
    mov esi, ata_ok_message
    call pm_puts
.pm_halt:
    cli
    hlt
    jmp .pm_halt

ata_error:
    mov esi, ata_error_message
    call pm_puts
    jmp .pm_halt
ata_magic_error:
    mov esi, ata_magic_message
    call pm_puts
    jmp .pm_halt

pm_puts:
    lodsb
    test al, al
    jz .done
    mov dx, 0x00E9
    out dx, al
    jmp pm_puts
.done:
    ret

; Primary-channel, master-device ATA PIO LBA28, one 512-byte sector.
; EAX = LBA, EDI = physical destination. CF indicates failure.
ata_pio_read_sector:
    pushad
    cmp eax, 0x0FFFFFFF
    ja .fail
    mov ebp, eax
    mov dx, 0x01F6
    mov eax, ebp
    shr eax, 24
    and al, 0x0F
    or al, 0xE0
    out dx, al
    mov ecx, 4
.delay:
    in al, dx
    loop .delay

    mov ecx, 0x00100000
.wait_ready:
    mov dx, 0x01F7
    in al, dx
    cmp al, 0xFF
    je .fail
    test al, 0x80
    jz .ready
    loop .wait_ready
    jmp .fail
.ready:
    test al, 0x21
    jnz .fail
    mov dx, 0x01F2
    mov al, 1
    out dx, al
    mov dx, 0x01F3
    mov eax, ebp
    out dx, al
    mov dx, 0x01F4
    mov eax, ebp
    shr eax, 8
    out dx, al
    mov dx, 0x01F5
    mov eax, ebp
    shr eax, 16
    out dx, al
    mov dx, 0x01F7
    mov al, 0x20
    out dx, al

    mov ecx, 0x00100000
.wait_drq:
    in al, dx
    cmp al, 0xFF
    je .fail
    test al, 0x01
    jnz .fail
    test al, 0x80
    jnz .busy
    test al, 0x08
    jnz .read
.busy:
    loop .wait_drq
    jmp .fail
.read:
    mov dx, 0x01F0
    mov ecx, 256
    rep insw
    popad
    clc
    ret
.fail:
    popad
    stc
    ret

BITS 16
boot_drive: db 0
e820_count: dw 0
partition_lba: dd 0
bios_flags: dw 0

align 4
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
e820_message: db 13, 10, "YORB: E820 entries collected: 0x", 0
e820_error_message: db "YORB: BIOS E820 memory map unavailable", 13, 10, 0

BITS 32
pm_message: db 13, 10, "YORB: protected mode entered", 13, 10, 0
ata_ok_message: db "YORB: ATA PIO sector read verified (ext2 superblock)", 13, 10, 0
ata_error_message: db "YORB: ATA PIO read failed", 13, 10, 0
ata_magic_message: db "YORB: ATA PIO read returned invalid ext2 magic", 13, 10, 0

BITS 16

times 16384-($-$$) db 0
