[bits 16]
[cpu 8086]

section .entry align=1
    global entry

temp_boot_drive equ 0x0500
temp_sector_size equ 0x0502
temp_sector_count equ 0x0504
temp_lba equ 0x0508

off_bytes equ 0x0510
bytes_left equ 0x0518
dest_addr equ 0x051C
bounce_seg equ 0x0520
img_sector equ 0x0524

drive_parameters_buffer equ 0x0580


target_boot_drive equ 0x7C00 ; initial_stack_start - 2
target_sector_size equ 0x7C02 ; start + 2


; TODO: int 13h, ah=48h, al=01h

entry:
    cli

    mov sp, 0x7800
    xor ax, ax

    jmp short start

section .el_torito_data align=1

boot_info_table_primary_volume_descriptor_lba   dd 0
boot_info_table_boot_file_lba                   dd 0
boot_info_table_boot_file_length_bytes          dd 0
boot_info_table_boot_file_csum                  dd 0
boot_info_table_reserved:                       times 40 db 0

section .text align=1

start:
    mov ss, ax
    mov ds, ax
    mov es, ax

    mov [temp_boot_drive], dx

    mov si, 0x7C00
    mov di, entry
    mov cx, 2048
    cld
    rep movsb

    jmp 0x0000:relocated

relocated:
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
    db "i386+ required", 0

.is_i386:
    [cpu 386]
    int 12h
    push ax

    xor ax, ax
    mov ds, ax
    mov es, ax

    mov dl, [temp_boot_drive]

    ; check lba
    mov ah, 41h
    mov bx, 0x55AA
    push ds
    push dx
    int 13h
    pop dx
    pop ds
    jc short .legacy
    cmp bx, 0xAA55
    jne short .legacy
    shr cl, 1
    jnc short .legacy

.use_lba:
    mov si, drive_parameters_buffer
    mov word [si], 0x1A
    mov ah, 48h
    ; dl is still set
    push ds
    push si
    int 13h
    pop si
    pop ds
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
    push ds
    push dx
    int 13h
    pop dx
    pop ds

    jc short .disk_error_alias

    mov bx, 512

    cmp ah, 3
    jae .store

    mov ah, 08h
    xor di, di
    mov es, di
    push ds
    int 13h
    pop ds
    jc short .disk_error_alias

    mov ax, es
    or ax, di
    jz short .disk_error_alias

    mov cl, [es:di + 3]
    mov bx, 128
    shl bx, cl

.store:
    xchg ax, bx
    mov [temp_sector_size], ax
    test al, 0x0F
    jnz short .disk_error_alias
    shr ax, 4
    jz short .disk_error_alias
    xchg ax, bp

    ; Calculate sector count
    mov eax, [boot_info_table_boot_file_length_bytes]
    xor edx, edx
    movzx ebx, word [temp_sector_size]
    div ebx

    test edx, edx
    jz .sector_count_calculated
    inc eax

.sector_count_calculated:
    mov dword [temp_sector_count], eax

    ; TODO: Boot Info Table LBA is not guaranteed to be in the physical sector size

    ; Reading partition to 0x7800 (new stuff at 0x8000)
    pop cx
    shl cx, 6
    sub cx, bp

    mov eax, [boot_info_table_boot_file_lba]
    mov [temp_lba], eax
    mov dword [temp_lba + 4], 0

    mov ax, 0x0780
    xor di, di
    mov si, temp_lba

.load:
    mov es, ax
    call read_sector

    add dword [si], 1
    adc dword [si + 4], 0

    dec dword [temp_sector_count]
    jnz short .next

    mov ax, [temp_boot_drive]
    mov [target_boot_drive], ax

    mov ax, [temp_sector_size]
    mov [target_sector_size], ax

    mov ax, 0x00FF
    push 0x8000
    ret

.next:
    add ax, bp
    cmp ax, cx
    jbe short .load

layout_error:
    call print_error
    db "Layout Error"

too_big_error:
    call print_error
    db "Stage 2 too big: Not enough memory", 0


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
    mov dl, [temp_boot_drive]
read_dispatch:
    jmp short read_chs

read_lba:
    push cs
    push byte 0x10

    mov ah, 42h
    jmp short read_int13_retry

lba_too_high_error:
    call print_error
    db "CHS error: LBA too high", 0

read_chs:
    xor di, di
    mov es, di
    mov ah, 08h
    push ds
    int 13h
    pop ds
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
    cmp ax, 1023
    ja short lba_too_high_error

    mov dh, dl
    xchg al, ah
    ror al, 2
    inc si
    or ax, si
    xchg ax, cx
    mov dl, [temp_boot_drive]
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
    push ds
    push es
    int 13h
    pop es
    pop ds
    popa
    jnc short read_ok

    pusha
    push ds
    push es
    xor ah, ah
    int 13h
    pop es
    pop ds
    popa
    dec di
    jnz short .again
    ; jmp short disk_error

disk_error:
    call print_error
    db "Disk error", 0

read_ok:
    popa
    popa
    pop ds
    ret


[cpu 8086]

press_enter_to_restart_msg db 0x0D, 0x0A, "Press any key to reboot...", 0
print_error:
    pop si
    call print_raw
    mov si, press_enter_to_restart_msg
    call print_raw

    xor ah, ah
    int 16h

    mov al, 0xFE
    out 0x64, al
    jmp 0xFFFF:0x0000


print_char:
    int 10h
print_raw:
    cld
    xor ax, ax
    mov ds, ax
    mov ah, 0eh
    mov bx, 0x07
    lodsb
    test al, al
    jnz short print_char
    ret
