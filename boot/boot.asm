; OpenSydney 32-bit multiboot bootstrap -> 64-bit long mode kernel.
;
; QEMU's `-kernel` loader only accepts ELF32 multiboot images, so this file stays
; 32-bit. It embeds the flattened 64-bit kernel (build/kernel64.bin), copies it
; to 0x00200000, sets up identity-mapped 2 MiB pages for the first 1 GiB, enables
; PAE + long mode, and far-jumps into the 64-bit entry point.

[BITS 32]

MB_MAGIC    equ 0x1BADB002
MB_FLAGS    equ 0x00000003
MB_CHECKSUM equ -(MB_MAGIC + MB_FLAGS)

KERNEL64_LOAD_ADDR equ 0x00200000

section .multiboot
align 4
    dd MB_MAGIC
    dd MB_FLAGS
    dd MB_CHECKSUM

section .bss
align 4096
boot_pml4: resb 4096
boot_pdpt: resb 4096
boot_pd:   resb 4096

section .rodata
align 16
kernel64_start:
    incbin "build/kernel64.bin"
kernel64_end:

no_long_mode_msg: db "OpenSydney requires a 64-bit (x86_64) CPU.", 0

align 8
gdt64:
    dq 0
gdt64_code equ $ - gdt64
    dq 0x00AF9A000000FFFF           ; 64-bit code: P, DPL0, S, exec/read, L=1, G=1
gdt64_data equ $ - gdt64
    dq 0x00CF92000000FFFF           ; data: P, DPL0, S, read/write, G=1
gdt64_end:
; Loaded while still in 32-bit mode, so a 6-byte GDTR operand is sufficient.
gdt64_ptr:
    dw gdt64_end - gdt64 - 1
    dd gdt64

section .text
global _start

_start:
    cli

    ; Verify the CPU supports long mode (CPUID extended leaf 0x80000001 EDX bit 29).
    mov eax, 0x80000000
    cpuid
    cmp eax, 0x80000001
    jb .no_long_mode

    mov eax, 0x80000001
    cpuid
    test edx, 1 << 29
    jz .no_long_mode

    ; Copy the embedded 64-bit kernel to its linked virtual/physical address.
    cld
    mov esi, kernel64_start
    mov edi, KERNEL64_LOAD_ADDR
    mov ecx, kernel64_end - kernel64_start
    rep movsb

    ; Clear the three page tables.
    mov edi, boot_pml4
    xor eax, eax
    mov ecx, (4096 * 3) / 4
    rep stosd

    ; PML4[0] -> PDPT
    mov eax, boot_pdpt
    or eax, 0x03
    mov dword [boot_pml4], eax
    mov dword [boot_pml4 + 4], 0

    ; PDPT[0] -> PD
    mov eax, boot_pd
    or eax, 0x03
    mov dword [boot_pdpt], eax
    mov dword [boot_pdpt + 4], 0

    ; PD[0..511] -> 2 MiB identity pages covering the first 1 GiB.
    mov ecx, 0
    mov edi, boot_pd
.fill_pd:
    mov eax, ecx
    shl eax, 21
    or eax, 0x83                    ; present | read/write | 2 MiB page
    mov dword [edi], eax
    mov dword [edi + 4], 0
    add edi, 8
    inc ecx
    cmp ecx, 512
    jb .fill_pd

    ; CR0: clear EM, set MP (required before using SSE/x87 state cleanly).
    mov eax, cr0
    and eax, 0xFFFFFFFB
    or eax, 0x02
    mov cr0, eax

    ; CR4: PAE + OSFXSR + OSXMMEXCPT.
    mov eax, cr4
    or eax, (1 << 5) | (1 << 9) | (1 << 10)
    mov cr4, eax

    ; CR3 = PML4 base.
    mov eax, boot_pml4
    mov cr3, eax

    ; EFER.LME = 1.
    mov ecx, 0xC0000080
    rdmsr
    or eax, 1 << 8
    wrmsr

    ; Enable paging: CPU enters IA-32e compatibility mode.
    mov eax, cr0
    or eax, 1 << 31
    mov cr0, eax

    ; Load the 64-bit GDT and far-jump into the 64-bit kernel entry point.
    lgdt [gdt64_ptr]
    jmp dword 0x08:KERNEL64_LOAD_ADDR

.hang:
    cli
    hlt
    jmp .hang

.no_long_mode:
    mov esi, no_long_mode_msg
    mov edi, 0xB8000
    mov ah, 0x0F
.print:
    lodsb
    test al, al
    jz .hang
    mov [edi], ax
    add edi, 2
    jmp .print
