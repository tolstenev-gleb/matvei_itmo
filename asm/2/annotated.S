



; Задача: получить uint16_t (или TYPE_SIZE байтов при другой сборке), вывести все биты,
; затем развернуть порядок только тех байтов, у которых b0=b7 и b1=b6, и вывести результат.
%ifndef TYPE_SIZE ; проверяет, задан ли размер типа при вызове NASM.
%define TYPE_SIZE 2 ; задаёт размер типа по умолчанию: два байта, то есть uint16_t.
%endif ; закрывает условную директиву препроцессора NASM.
%define TYPE_BITS (TYPE_SIZE * 8) ; вычисляет разрядность типа из числа байтов.

global main
extern printf
extern fprintf
extern stderr
extern sscanf
extern __errno_location
extern srand
extern rand
extern time

; Форматы C-функций. printf получает формат в rdi, а выводимое число — в esi.
section .rodata
fmt_bit:       db "%d", 0
fmt_space:     db " ", 0
fmt_newline:   db 10, 0
fmt_error:     db "Ошибка: '%s' не является числом.", 10, 0
fmt_usage:     db "Usage: %s [число]", 10, 0
fmt_scan:      db "%llu", 0

section .text



print_bits:
    push rbp
    mov rbp, rsp
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi                 ; сохраняем исходное число: printf меняет caller-saved регистры.
    mov r12d, TYPE_SIZE - 1      ; начинаем с последнего (старшего) байта: индексы 0..TYPE_SIZE-1.
.byte_loop:
    mov ecx, r12d                ; номер байта превращаем в число битовых позиций для сдвига.
    shl ecx, 3                   ; индекс * 8: байт i начинается с бита 8*i.
    mov rax, rbx
    shr rax, cl
    and eax, 255                 ; оставляем только выбранные 8 бит.
    mov r13d, eax                ; сохраняем байт, пока печатаются его отдельные биты.
    mov r14d, 7                  ; сначала выводим старший бит байта, затем спускаемся к биту 0.
.bit_loop:
    mov eax, r13d
    mov ecx, r14d
    shr eax, cl
    and eax, 1                   ; после сдвига оставляем один бит — 0 или 1 для printf.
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



transform_number:
    push rbp
    mov rbp, rsp
    sub rsp, 64
    mov [rbp-8], rdi              ; сохраняем вход: алгоритм многократно извлекает из него байты.
    mov [rbp-16], rdi             ; копия для результата: несопоставленные байты уже на своих местах.
    mov dword [rbp-24], 0         ; левый байт — индекс 0 (младший байт числа).
    mov dword [rbp-28], TYPE_SIZE - 1 ; правый байт — последний индекс (для uint16_t это 1).
.outer: ; если индексы встретились/пересеклись, все пары уже обработаны.
    mov eax, [rbp-24]
    cmp eax, [rbp-28]
    jge .done
.find_left: ; ищем слева ближайший байт, удовлетворяющий обеим проверкам симметричности.
    mov eax, [rbp-24]
    cmp eax, [rbp-28]
    jge .find_right
    mov ecx, eax                 ; индекс найденного кандидата задаёт величину сдвига.
    shl ecx, 3                   ; переводим индекс байта в индекс его младшего бита: 8*i.
    mov rax, [rbp-8]             ; берём исходное число, а не уже частично переставленный результат.
    shr rax, cl                  ; сдвигаем байт i в младшие 8 бит числа.
    and eax, 255                 ; выделяем сам байт, отбросив остальные.
    mov edx, eax                 ; сохраняем байт, чтобы извлечь из него оба сравниваемых бита.
    and edx, 1                   ; edx = b0.
    shr eax, 7                   ; переносим исходный b7 на позицию 0.
    and eax, 1                   ; eax = b7.
    cmp eax, edx
    jne .left_next
    mov eax, [rbp-24]            ; повторно читаем левый индекс для второй проверки пары битов.
    mov ecx, eax
    shl ecx, 3
    mov rax, [rbp-8]             ; повторно извлекаем тот же байт из исходного числа.
    shr rax, cl
    and eax, 255
    mov edx, eax                 ; копия байта для извлечения b1.
    shr edx, 1                   ; b1 перемещается в младший разряд.
    and edx, 1                   ; edx = b1.
    shr eax, 6                   ; b6 перемещается в младший разряд.
    and eax, 1                   ; eax = b6.
    cmp eax, edx
    je .find_right
.left_next:
    inc dword [rbp-24]
    jmp .find_left
.find_right: ; аналогично ищем справа ближайший подходящий байт.
    mov eax, [rbp-24]
    cmp eax, [rbp-28]
    jge .outer
    mov eax, [rbp-28]            ; правый кандидат: начинаем с самого старшего байта.
    mov ecx, eax
    shl ecx, 3
    mov rax, [rbp-8]             ; симметричность всегда проверяем по исходному значению.
    shr rax, cl
    and eax, 255
    mov edx, eax                 ; извлекаем и сравниваем b0 с b7.
    and edx, 1
    shr eax, 7
    and eax, 1
    cmp eax, edx
    jne .right_next
    mov eax, [rbp-28]            ; кандидат прошёл b0=b7; теперь проверяем b1=b6.
    mov ecx, eax
    shl ecx, 3
    mov rax, [rbp-8]             ; снова получаем исходный байт, чтобы проверить вторую пару.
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
.swap: ; сохраняем оба байта, очищаем их позиции в result и записываем наоборот.
    mov eax, [rbp-24]
    mov ecx, eax
    shl ecx, 3
    mov rax, [rbp-8]
    shr rax, cl
    and eax, 255
    mov [rbp-32], eax             ; временно держим левый байт, чтобы не потерять его при обмене.
    mov eax, [rbp-28]
    mov ecx, eax
    shl ecx, 3
    mov rax, [rbp-8]
    shr rax, cl
    and eax, 255
    mov [rbp-36], eax             ; сохраняем правый байт; теперь можно перезаписать обе позиции.
    mov eax, 255
    movzx rax, eax
    mov ecx, [rbp-24]
    shl ecx, 3
    shl rax, cl
    not rax                       ; единицы везде, нули в позиции байта: маска очистки.
    and [rbp-16], rax             ; очищаем старое содержимое целевой позиции байта.
    mov eax, [rbp-36]
    movzx rax, eax
    mov ecx, [rbp-24]
    shl ecx, 3
    shl rax, cl
    or [rbp-16], rax              ; вставляем сохранённый байт в освобождённую позицию.
    mov eax, 255
    movzx rax, eax
    mov ecx, [rbp-28]
    shl ecx, 3
    shl rax, cl
    not rax                       ; единицы везде, нули в позиции байта: маска очистки.
    and [rbp-16], rax             ; очищаем старое содержимое целевой позиции байта.
    mov eax, [rbp-32]
    movzx rax, eax
    mov ecx, [rbp-28]
    shl ecx, 3
    shl rax, cl
    or [rbp-16], rax              ; вставляем сохранённый байт в освобождённую позицию.
    inc dword [rbp-24]
    dec dword [rbp-28]
    jmp .outer
.done:
    mov rax, [rbp-16]
    leave
    ret

; main получает argc в edi и argv в rsi по System V ABI.
; Кадр main: [rbp-8] выбранное число, [rbp-32] временный результат sscanf,
; [rbp-40] исходный argv (8 байт), [rbp-48] указатель на argv[1] (8 байт).
; sub rsp,48 резервирует локальные слоты; смещения кратны 8, поэтому [rbp-40] —
; 40 байт ниже rbp, а не «40 байт данных»: это номер/смещение слота в кадре.
main:
    push rbp
    mov rbp, rsp
    sub rsp, 48                  ; резервируем локальные переменные кадра main.
    mov [rbp-40], rsi             ; rsi=argv, массив указателей аргументов; сохраняем для .usage,
                                  ; потому что последующие вызовы функций вправе изменить rsi.
    cmp edi, 1                    ; argc=1 означает: пользователь число не передал, генерируем его.
    je .random
    cmp edi, 2                    ; argc=2 означает ровно один пользовательский аргумент.
    jne .usage
    mov rax, [rsi+8]              ; argv[1]: указатель на строку числа (argv[0] — имя программы).
    mov [rbp-48], rax             ; сохраняем указатель на текст аргумента для sscanf и сообщения об ошибке.
    call __errno_location
    mov dword [rax], 0
    mov rdi, [rbp-48]
    lea rsi, [rel fmt_scan]
    lea rdx, [rbp-32]             ; адрес 8-байтового локального слота, куда sscanf запишет число.
    xor eax, eax
    call sscanf                   ; преобразуем десятичную строку в unsigned long long.
    cmp eax, 1
    jne .bad_number
    call __errno_location
    cmp dword [rax], 34
    je .bad_number
%if TYPE_BITS < 64 ; включает код ограничения диапазона только для типов меньше 64 бит.
    mov rdx, [rbp-32]
    shr rdx, TYPE_BITS            ; проверяем, что выше допустимых TYPE_BITS нет установленных битов.
    test rdx, rdx
    jnz .bad_number
%endif ; закрывает условную директиву препроцессора NASM.
    mov rax, [rbp-32]
    jmp .print
.random:
    xor edi, edi
    call time
    mov edi, eax
    call srand
    call rand
%if TYPE_BITS < 64 ; включает код ограничения диапазона только для типов меньше 64 бит.
    and eax, (1 << TYPE_BITS) - 1 ; оставляем TYPE_BITS младших бит результата rand().
%endif ; закрывает условную директиву препроцессора NASM.
.print:
    mov [rbp-8], rax              ; сохраняем выбранное исходное число между вызовами print/transform.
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

