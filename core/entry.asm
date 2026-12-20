[BITS 32]
[EXTERN kernel_main]

global _start
_start:
    mov byte [0xB8000], 'E'
    mov byte [0xB8001], 0x0A

    call kernel_main
.hang:
    hlt
    jmp .hang