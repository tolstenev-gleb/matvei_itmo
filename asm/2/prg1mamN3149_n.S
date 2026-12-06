; NASM x86-64, System V ABI. TYPE_SIZE is supplied by the Makefile.
%ifndef TYPE_SIZE
%define TYPE_SIZE 2
%endif
%define TYPE_BITS (TYPE_SIZE * 8)

global main
extern printf
extern fprintf
extern stderr
extern strtoull
extern srand
extern rand
extern time
extern __errno_location

section .rodata
fmt_bit:       db "%d", 0
fmt_space:     db " ", 0
fmt_newline:   db 10, 0
fmt_error:     db "Ошибка: '%s' не является числом.", 10, 0
fmt_usage:     db "Usage: %s [число]", 10, 0

section .text

; Print all bits, most significant byte first and most significant bit first.
; Input: rdi = value
print_bits:
    push rbp
    mov rbp, rsp
    push rbx
    push r12
    push r13
    push r14                  ; four pushes keep rsp 16-byte aligned
    mov rbx, rdi
    mov r12d, TYPE_SIZE - 1
.byte_loop:
    mov ecx, r12d
    shl ecx, 3
    mov rax, rbx
    shr rax, cl
    and eax, 255
    mov r13d, eax
    mov r14d, 7
.bit_loop:
    mov eax, r13d
    mov ecx, r14d
    shr eax, cl
    and eax, 1
    mov esi, eax
    lea rdi, [rel fmt_bit]
    xor eax, eax
    call printf
    dec r14d
    jns .bit_loop
    test r12d, r12d
    jz .last_byte
    lea rdi, [rel fmt_space]
    xor eax, eax
    call printf
.last_byte:
    dec r12d
    jns .byte_loop
    lea rdi, [rel fmt_newline]
    xor eax, eax
    call printf
    pop r14
    pop r13
    pop r12
    pop rbx
    pop rbp
    ret

; Input: rdi = value; output: rax = transformed value.
; Exchange symmetric bytes found at opposite ends, preserving the other bytes.
transform_number:
    push rbp
    mov rbp, rsp
    sub rsp, 64
    mov [rbp-8], rdi           ; source value
    mov [rbp-16], rdi          ; result
    mov dword [rbp-24], 0      ; left byte index
    mov dword [rbp-28], TYPE_SIZE - 1 ; right byte index
.outer:
    mov eax, [rbp-24]
    cmp eax, [rbp-28]
    jge .done
.find_left:
    mov eax, [rbp-24]
    cmp eax, [rbp-28]
    jge .find_right
    mov ecx, eax
    shl ecx, 3
    mov rax, [rbp-8]
    shr rax, cl
    and eax, 255
    mov edx, eax
    and edx, 1
    shr eax, 7
    and eax, 1
    cmp eax, edx
    jne .left_next
    mov eax, [rbp-24]
    mov ecx, eax
    shl ecx, 3
    mov rax, [rbp-8]
    shr rax, cl
    and eax, 255
    mov edx, eax
    shr edx, 1
    and edx, 1
    shr eax, 6
    and eax, 1
    cmp eax, edx
    je .find_right
.left_next:
    inc dword [rbp-24]
    jmp .find_left
.find_right:
    mov eax, [rbp-24]
    cmp eax, [rbp-28]
    jge .outer
    mov eax, [rbp-28]
    mov ecx, eax
    shl ecx, 3
    mov rax, [rbp-8]
    shr rax, cl
    and eax, 255
    mov edx, eax
    and edx, 1
    shr eax, 7
    and eax, 1
    cmp eax, edx
    jne .right_next
    mov eax, [rbp-28]
    mov ecx, eax
    shl ecx, 3
    mov rax, [rbp-8]
    shr rax, cl
    and eax, 255
    mov edx, eax
    shr edx, 1
    and edx, 1
    shr eax, 6
    and eax, 1
    cmp eax, edx
    je .swap
.right_next:
    dec dword [rbp-28]
    jmp .find_right
.swap:
    mov eax, [rbp-24]
    mov ecx, eax
    shl ecx, 3
    mov rax, [rbp-8]
    shr rax, cl
    and eax, 255
    mov [rbp-32], eax          ; left byte
    mov eax, [rbp-28]
    mov ecx, eax
    shl ecx, 3
    mov rax, [rbp-8]
    shr rax, cl
    and eax, 255
    mov [rbp-36], eax          ; right byte
    mov eax, 255
    movzx rax, eax
    mov ecx, [rbp-24]
    shl ecx, 3
    shl rax, cl
    not rax
    and [rbp-16], rax
    mov eax, [rbp-36]
    movzx rax, eax
    mov ecx, [rbp-24]
    shl ecx, 3
    shl rax, cl
    or [rbp-16], rax
    mov eax, 255
    movzx rax, eax
    mov ecx, [rbp-28]
    shl ecx, 3
    shl rax, cl
    not rax
    and [rbp-16], rax
    mov eax, [rbp-32]
    movzx rax, eax
    mov ecx, [rbp-28]
    shl ecx, 3
    shl rax, cl
    or [rbp-16], rax
    inc dword [rbp-24]
    dec dword [rbp-28]
    jmp .outer
.done:
    mov rax, [rbp-16]
    leave
    ret

main:
    push rbp
    mov rbp, rsp
    sub rsp, 48
    mov [rbp-40], rsi          ; argv
    cmp edi, 1
    je .random
    cmp edi, 2
    jne .usage
    mov rax, [rsi+8]           ; input string
    mov [rbp-48], rax
    call __errno_location
    mov dword [rax], 0
    mov rdi, [rbp-48]
    lea rsi, [rbp-24]          ; end pointer
    mov edx, 10
    call strtoull
    mov [rbp-32], rax          ; parsed number
    call __errno_location
    cmp dword [rax], 0
    jne .bad_number
    mov rdx, [rbp-24]
    cmp rdx, [rbp-48]
    je .bad_number
    cmp byte [rdx], 0
    jne .bad_number
%if TYPE_BITS < 64
    mov rdx, [rbp-32]
    shr rdx, TYPE_BITS
    test rdx, rdx
    jnz .bad_number
%endif
    mov rax, [rbp-32]
    jmp .print
.random:
    xor edi, edi
    call time
    mov edi, eax
    call srand
    call rand
%if TYPE_BITS < 64
    and eax, (1 << TYPE_BITS) - 1
%endif
.print:
    mov [rbp-8], rax
    mov rdi, rax
    call print_bits
    mov rdi, [rbp-8]
    call transform_number
    mov rdi, rax
    call print_bits
    xor eax, eax
    leave
    ret
.bad_number:
    mov rdi, [rel stderr]
    mov rsi, fmt_error
    mov rdx, [rbp-48]
    xor eax, eax
    call fprintf
    mov eax, 1
    leave
    ret
.usage:
    mov rdi, [rel stderr]
    mov rsi, fmt_usage
    mov rdx, [rbp-40]
    mov rdx, [rdx]
    xor eax, eax
    call fprintf
    mov eax, 1
    leave
    ret

