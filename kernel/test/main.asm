[bits 32]
[cpu 386]

section .text

global entry
entry:
    ; TODO

.halt:
    hlt
    jmp .halt
