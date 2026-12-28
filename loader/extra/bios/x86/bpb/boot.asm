[bits 16]
[cpu 8086]

section .entry align=1
    global start

drive_parameters_buffer equ 0x0580

initial_stack_start equ 0x7C02 ; start + 2

boot_drive equ 0x7C00 ; initial_stack_start - 2

sector_size equ 0x7C02 ; start + 2

start:
    jmp short after
    nop

section .bpb align=1

BPB:
    .oem_name           db "JOZA    "
    .bytes_per_sector   dw 0
    .sectors_per_clust  db 0
    .reserved_sectors   dw 0
    .num_fats           db 0
    .root_entries       dw 0
    .total_sectors16    dw 0
    .media_descriptor   db 0
    .sectors_per_fat16  dw 0
    .sectors_per_track  dw 0
    .num_heads          dw 0
    .hidden_sectors     dd 0
    .total_sectors32    dd 0

    .sectors_per_fat32  dd 0
    .ext_flags          dw 0
    .fs_version         dw 0
    .root_cluster       dd 0
    .fsinfo_sector      dw 0
    .backup_boot_sector dw 0
    .reserved           times 12 db 0

    .drive_number       db 0
    .reserved1          db 0
    .boot_signature     db 0
    .volume_id          dd 0
    .volume_label       db "NO NAME    "
    .fs_type            db "        "

section .text align=1

after:
    cli
    jmp 0x0000:.after

.after:
    xor ax, ax
    mov ss, ax
    mov sp, initial_stack_start

    push dx

    mov es, ax
    mov ds, ax

    sti

    pushf
    mov bh, 0x70
    push bx
    popf
    pushf
    pop bx
    popf
    cmp bh, 0x70
    je short .is_i386

    call print_error
    db "No 38", '6' | 0x80

.is_i386:
    [cpu 386]
    push dx
    int 0x12
    pop dx
    push ax

    ; check lba
    mov ah, 0x41
    mov bx, 0x55AA
    push dx
    int 0x13
    pop dx
    jc short .legacy
    cmp bx, 0xAA55
    jne short .legacy
    shr cl, 1
    jnc short .legacy

.use_lba:
    mov si, drive_parameters_buffer
    mov word [si], 0x1A
    mov ah, 0x48
    ; dl is still set
    push si
    int 0x13
    pop si
    jc short .disk_error_alias
    cmp word [si], 0x1A
    jb short .disk_error_alias

    mov byte [read_dispatch + 1], 0

    mov bx, [si + 0x18]

    jmp short .store

.disk_error_alias:
    jmp near disk_error

.legacy:
    mov ah, 15h
    ; dl is still set
    push dx
    int 13h
    pop dx

    jc short .disk_error_alias

    mov bx, 512

    cmp ah, 3
    jae short .store

    mov ah, 08h
    xor di, di
    mov es, di
    int 13h
    jc short .disk_error_alias

    mov ax, es
    or ax, di
    jz short .disk_error_alias

    mov cl, [es:di + 3]
    mov bx, 128
    shl bx, cl

.store:
    xchg ax, bx
    mov [sector_size], ax
    test al, 0x0F
    jnz short .disk_error_alias
    shr ax, 4
    jz short .disk_error_alias
    xchg ax, bp

    ; Reading partition to 0x7E00 (new stuff at 0x8000)
    pop cx
    shl cx, 6
    sub cx, bp

    mov ax, 0x07E0
    xor di, di
    mov si, start_lba

    cmp dword [si + 12], 0 ; using that sector_count is at 0x7DF6 and start_lba at 0x7DEE
    jne short too_big_error

.load:
    mov es, ax
    call read_sector

    add dword [si], 1
    adc dword [si + 4], 0

    dec dword [si + 8] ; using that sector_count is at 0x7DF6 and start_lba at 0x7DEE
    jnz short .next

    xor ax, ax
    push 0x8000
    ret

.next:
    add ax, bp
    cmp ax, cx
    jbe short .load

too_big_error:
    call print_error
    db "OO", 'M' | 0x80


;
; ds needs to be 0x0000
; si - Points to 64-bit LBA
; es:di - Address to read into
; does not destroy cs, ds, ss, es and the GPRs
;

%define RETRIES 5
read_sector:
    push ds
    pusha
    push dword [si + 4]
    push dword [si]
    push es
    push di
    mov dl, [boot_drive]
read_dispatch:
    jmp short read_chs

read_lba:
    push cs
    push byte 0x10

    mov ah, 0x42
    jmp short read_int13_retry

lba_too_high_error:
    call print_error
    db "CH", 'S' | 0x80

read_chs:
    xor di, di
    mov es, di
    mov ah, 0x08
    int 0x13
    pop bx
    pop es
    jc short disk_error

    pop si
    pop di
    pop ax
    pop bp
    or ax, bp
    jnz short lba_too_high_error

    and cx, 0x3F
    jz short disk_error
    mov al, dh
    inc ax
    cwd
    xchg ax, di
    div cx
    xchg ax, si
    div cx
    xchg dx, si
    cmp dx, di
    jae short lba_too_high_error
    div di

    mov dh, dl
    xchg al, ah
    test al, 0xFC
    jnz short lba_too_high_error
    ror al, 2
    inc si
    or ax, si
    xchg ax, cx
    mov dl, [boot_drive]
    mov ax, 0x0201
    pusha
    ; jmp short read_int13_retry

read_int13_retry:
    mov si, sp
    push ss
    pop ds
    mov di, RETRIES
.again:
    mov byte [si + 2], 1
    pusha
    int 0x13
    popa
    jnc short read_ok

    pusha
    xor ah, ah
    int 0x13
    popa
    dec di
    jnz short .again
    ; jmp short disk_error

disk_error:
    call print_error
    db "IO er", 'r' | 0x80

read_ok:
    popa
    popa
    pop ds
    ret


[cpu 8086]

press_enter_to_restart_msg db 0x0D, 0x0A, "Press any ke", 'y' | 0x80
print_error:
    pop si
    call print_raw
    mov si, press_enter_to_restart_msg
    call print_raw

    xor ah, ah
    int 16h

    ; TODO: mov al, 0xFE
    ; TODO: out 0x64, al
    jmp 0xFFFF:0x0000


print_char:
    int 10h
print_raw:
    cld
    mov ah, 0eh
    mov bx, 0x07
    lodsb
    test al, al
    jns short print_char
    and al, 0x7F
    int 10h
    ret

section .start_lba

start_lba dq 0

section .sector_count

sector_count dq 0
