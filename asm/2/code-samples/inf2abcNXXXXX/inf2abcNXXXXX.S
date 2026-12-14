            global main
            extern printf

            section .text
main:
            push    rbp
            mov     rbp, rsp
            sub     rsp, 0x10

            mov     rdi, msg
            xor     rax, rax            
            call    printf

            leave
            ret
            
            section .data
msg         db      `Hello!\n`, 0
