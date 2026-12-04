    .syntax unified
    .thumb
    .text

    /* Preserve every AAPCS argument register and LR, then tail-branch to the
     * exact old or new target. r12 is caller-scratch. There is no C callback
     * frame between the selected target and its original caller. */
    .macro ROUTE index
    .global a7_slot_\index
    .hidden a7_slot_\index
    .type a7_slot_\index,%function
    .thumb_func
a7_slot_\index:
    push.w {r0-r4,lr}
    movs r0,#\index
    bl a7_route_select_v7
    mov r12,r0
    pop.w {r0-r4,lr}
    bx r12
    .size a7_slot_\index,.-a7_slot_\index
    .endm

    ROUTE 0
    ROUTE 1
    ROUTE 2
    ROUTE 3
    ROUTE 4
    ROUTE 5
    ROUTE 6
    ROUTE 7
    ROUTE 8
    ROUTE 9
    ROUTE 10
    ROUTE 11
    ROUTE 12
    ROUTE 13
    ROUTE 14
    ROUTE 15
    ROUTE 16
