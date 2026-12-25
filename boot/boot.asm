[BITS 32]

section .multiboot
align 4
    dd 0x1BADB002              ; Multiboot magic
    dd 0x00000003              ; Flags: align modules on page boundary + provide memory info
    dd -(0x1BADB002 + 0x00000003)

section .bss
align 16
stack_bottom:
    resb 16384                 ; 16 KiB kernel stack
stack_top:

section .text
global _start
extern kernel_main

_start:
    cli
    mov esp, stack_top
    call kernel_main

.hang:
    cli
    hlt
    jmp .hang