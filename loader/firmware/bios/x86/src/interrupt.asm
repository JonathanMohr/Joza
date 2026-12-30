[bits 32]
[cpu 386]

section .realmode progbits alloc exec write

; 
; typedef struct
; {
;     uint32_t eax;
;     uint32_t ebx;
;     uint32_t ecx;
;     uint32_t edx;
;     uint32_t ebp;
;     uint32_t esi;
;     uint32_t edi;
; 
;     uint32_t eflags;
; 
;     uint16_t ds;
;     uint16_t es;
;     uint16_t fs;
;     uint16_t gs;
; } __attribute__((packed)) Registers;
; 
; void BIOS_Interrupt(uint8_t number, Registers* registers);
; 
global BIOS_Interrupt
BIOS_Interrupt:
    push ebp
    mov ebp, esp

    push ebx
    push esi
    push edi
    pushfd
    push ebp

    cli

    mov ebx, [ebp + 8]

    mov esi, [ebp + 12]
    mov edi, registers
    mov ecx, 10
    rep movsd

    mov [saved_esp], esp
    mov esp, bios_stack_top

    sidt [saved_idt_descriptor]

    jmp word 18h:.protected_mode16

.protected_mode16:
    [bits 16]
    mov ax, 0x20
    mov ds, ax
    mov ss, ax

    lidt [bios_idt_descriptor]

    ; disable protected mode
    mov eax, cr0
    and al, ~1
    mov cr0, eax

    jmp word 00h:.real_mode

.real_mode:
    xor ax, ax
    mov ds, ax
    mov ss, ax


    mov byte [.interrupt + 1], bl


    mov edi, registers

    mov eax, [edi + 28]
    and eax, 0x00003CD5
    pushfd
    and dword [esp], 0xFFFFC32A
    or [esp], eax
    popfd

    mov eax, [edi]
    mov ebx, [edi + 4]
    mov ecx, [edi + 8]
    mov edx, [edi + 12]
    mov ebp, [edi + 16]
    mov esi, [edi + 20]

    mov es, [edi + 34]
    mov fs, [edi + 36]
    mov gs, [edi + 38]
    mov ds, [edi + 32]

    mov edi, [ss:edi + 24]

    sti
.interrupt:
    int 80h
    cli

    mov [ss:registers + 32], ds
    mov [ss:registers + 24], edi
    mov [ss:registers + 20], esi

    mov edi, registers

    mov esi, 0
    mov ds, esi

    mov [edi + 38], gs
    mov [edi + 36], fs
    mov [edi + 34], es

    mov es, esi
    mov fs, esi
    mov gs, esi

    mov [edi + 16], ebp
    mov [edi + 12], edx
    mov [edi + 8], ecx
    mov [edi + 4], ebx
    mov [edi], eax

    pushfd
    pop dword [edi + 28]

    mov eax, cr0
    or al, 1
    mov cr0, eax

    jmp dword 08h:.protected_mode32

.protected_mode32:
    [bits 32]

    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    lidt [saved_idt_descriptor]

    mov esp, [saved_esp]

    pop ebp

    cld
    mov esi, registers
    mov edi, [ebp + 12]
    mov ecx, 10
    rep movsd

    popfd
    pop edi
    pop esi
    pop ebx

    pop ebp
    ret

registers times 40 db 0

saved_esp dd 0

bios_idt_descriptor:
    dw 0x3FF
    dd 0

saved_idt_descriptor:
    dw 0
    dd 0


section .realmode.buffer alloc write align=4096


;
; extern uint8_t real_mode_buffer_big[4096];
;
global real_mode_buffer_big
real_mode_buffer_big:
    times 4096 db 0

;
; extern uint8_t real_mode_buffer[1024];
;
global real_mode_buffer
real_mode_buffer:
    times 1024 db 0


section .realmode.stack alloc write align=16

bios_stack_bottom:
    times 16384 db 0
bios_stack_top:
