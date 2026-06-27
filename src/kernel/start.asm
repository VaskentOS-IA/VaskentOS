; VaskentOS v2.2.0
[BITS 32]

MULTIBOOT_MAGIC    equ 0x1BADB002
MULTIBOOT_FLAGS    equ 0x00000007
MULTIBOOT_CHECKSUM equ -(MULTIBOOT_MAGIC + MULTIBOOT_FLAGS)

section .multiboot
align 4
    dd MULTIBOOT_MAGIC
    dd MULTIBOOT_FLAGS
    dd MULTIBOOT_CHECKSUM

    ; --- Campos de Multiboot (headers) ---
    dd 0
    dd 0
    dd 0
    dd 0
    dd 0

    ; --- Modo gráfico: 1366x768x32 ---
    dd 0                    ; mode_type (0 = linear graphics)
    dd 1366                 ; width
    dd 768                  ; height
    dd 32                   ; bits per pixel

section .text
global _start
extern kernel_main

_start:
    cli

    lgdt [gdt_descriptor]
    jmp 0x08:.reload_segments

.reload_segments:
    mov dx, 0x10
    mov ds, dx
    mov es, dx
    mov fs, dx
    mov gs, dx
    mov ss, dx

    mov esp, stack_top
    and esp, 0xFFFFFFF0

    push ebx
    push eax
    call kernel_main

.hang:
    cli
    hlt
    jmp .hang

section .rodata
align 8
gdt_start:
    dq 0x0000000000000000
    dq 0x00CF9A000000FFFF
    dq 0x00CF92000000FFFF
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

section .bss
align 16
stack_bottom:
    resb 16384
stack_top: