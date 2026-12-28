[cpu 386]
[bits 16]

extern main

section .entry align=1
    global entry

entry:
    cli

    xor bx, bx
    mov ss, bx
    mov sp, 0x7C00

    sti

    ; TODO

    jmp $


boot_drive db 0
boot_drive_flags db 0
boot_drive_sector_size dw 0
