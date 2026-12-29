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

    mov ah, 41h
    mov bx, 0x55AA
    mov dl, [ss:0x7C00]
    int 13h

    cli
    cld

    mov ax, 0
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    jc .no_extensions

    cmp bx, 0xAA55
    jne .no_extensions

    and cx, 7
    mov [boot_drive_flags], cl

    jmp .after_check

.no_extensions:
    mov byte [boot_drive_flags], 0

.after_check:
    mov ah, [0x7C00]
    mov [boot_drive], ah

    mov ax, [0x7C02]
    mov [boot_drive_sector_size], ax

    push dword .pmode
    jmp enter_protected

.pmode:
    [bits 32]

    call main

    ; TODO: Error
.halt:
    hlt
    jmp .halt


section .realmode progbits alloc exec nowrite

[bits 16]

KbdControllerDataPort               equ 0x60
KbdControllerCommandPort            equ 0x64
KbdControllerDisableKeyboard        equ 0xAD
KbdControllerEnableKeyboard         equ 0xAE
KbdControllerReadCtrlOutputPort     equ 0xD0
KbdControllerWriteCtrlOutputPort    equ 0xD1

A20WaitInput:
    in al, KbdControllerCommandPort
    test al, 2
    jnz A20WaitInput
    ret

A20WaitOutput:
    in al, KbdControllerCommandPort
    test al, 1
    jz A20WaitOutput
    ret

enter_protected:
    ; disable keyboard
    call A20WaitInput
    mov al, KbdControllerDisableKeyboard
    out KbdControllerCommandPort, al

    ; read control output
    call A20WaitInput
    mov al, KbdControllerReadCtrlOutputPort
    out KbdControllerCommandPort, al

    call A20WaitOutput
    in al, KbdControllerDataPort
    push eax

    ; write control output port
    call A20WaitInput
    mov al, KbdControllerWriteCtrlOutputPort
    out KbdControllerCommandPort, al
    
    call A20WaitInput
    pop eax
    or al, 2
    out KbdControllerDataPort, al

    ; enable keyboard
    call A20WaitInput
    mov al, KbdControllerEnableKeyboard
    out KbdControllerCommandPort, al

    call A20WaitInput
    
    ; load GDT
    lgdt [gdt_descriptor]

    ; set protection enable flag in CR0
    mov eax, cr0
    or al, 1
    mov cr0, eax

    ; far jump into protected mode
    jmp dword 0x08:.pmode

.pmode:
    [bits 32]

    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax

    ret

[bits 16]

gdt_buffer:
    ; NULL descriptor
    dq 0

    ; 32-bit code segment
    dw 0xFFFF       ; limit (bits 0-15)
    dw 0x0000       ; base (bits 0-15)
    db 0x00         ; base (bits 16-23)
    db 0b10011010   ; access (present, ring 0, code segment, executable, direction 0, readable)
    db 0b11001111   ; granularity (4k pages, 32-bit protected mode) + limit (bits 16-19)
    db 0x00         ; base (bits 24-31)

    ; 32-bit data segment
    dw 0xFFFF       ; limit (bits 0-15)
    dw 0x0000       ; base (bits 0-15)
    db 0x00         ; base (bits 16-23)
    db 0b10010010   ; access (present, ring 0, data segment, executable, direction 0, writeable)
    db 0b11001111   ; granularity (4k pages, 32-bit protected mode) + limit (bits 16-19)
    db 0x00         ; base (bits 24-31)

    ; 16-bit code segment
    dw 0xFFFF       ; limit (bits 0-15)
    dw 0x0000       ; base (bits 0-15)
    db 0x00         ; base (bits 16-23)
    db 0b10011010   ; access (present, ring 0, code segment, executable, direction 0, readable)
    db 0b00001111   ; granularity (1b pages, 16-bit protected mode) + limit (bits 16-19)
    db 0x00         ; base (bits 24-31)

    ; 16-bit data segment
    dw 0xFFFF       ; limit (bits 0-15)
    dw 0x0000       ; base (bits 0-15)
    db 0x00         ; base (bits 16-23)
    db 0b10010010   ; access (present, ring 0, data segment, executable, direction 0, writeable)
    db 0b00001111   ; granularity (1b pages, 16-bit protected mode) + limit (bits 16-19)
    db 0x00         ; base (bits 24-31)

gdt_descriptor:
    dw gdt_descriptor - gdt_buffer - 1  ; limit = size of GDT
    dd gdt_buffer                       ; address of GDT


global boot_drive
global boot_drive_flags
global boot_drive_sector_size

boot_drive db 0
boot_drive_flags db 0
boot_drive_sector_size dw 0
