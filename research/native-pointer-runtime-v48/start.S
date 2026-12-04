.syntax unified
.arm
.text
.global _start
.type _start, %function
_start:
    mov fp, #0
    mov lr, #0
    pop {r1}                    @ argc
    mov r2, sp                  @ argv
    push {r2}                   @ stack_end
    push {r0}                   @ rtld_fini supplied by ld.so
    ldr r3, =empty_init
    push {r3}                   @ fini
    ldr r0, =main
    bl __libc_start_main
    udf #0
.size _start, .-_start
.section .note.GNU-stack,"",%progbits
