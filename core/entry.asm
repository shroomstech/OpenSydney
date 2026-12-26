[BITS 64]

extern kernel_main
extern __bss_start
extern __bss_end

section .text.entry
global _start64

_start64:
    cli
    cld

    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; Zero the kernel BSS (it is not part of the flattened binary image).
    lea rdi, [rel __bss_start]
    lea rcx, [rel __bss_end]
    sub rcx, rdi
    xor eax, eax
    rep stosb

    lea rsp, [rel stack_top]
    xor rbp, rbp

    call kernel_main

.hang:
    cli
    hlt
    jmp .hang

section .bss
align 16
stack_bottom:
    resb 32768                      ; 32 KiB kernel stack
stack_top:
