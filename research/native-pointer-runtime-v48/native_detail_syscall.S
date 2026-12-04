    .syntax unified
    .thumb
    .text
    .global a7_detail_gettid
    .hidden a7_detail_gettid
    .type a7_detail_gettid,%function
    .thumb_func
a7_detail_gettid:
    push {r7,lr}
    movs r7,#224
    svc #0
    pop {r7,pc}

    .global a7_raw_mprotect
    .hidden a7_raw_mprotect
    .type a7_raw_mprotect,%function
    .thumb_func
a7_raw_mprotect:
    push {r7,lr}
    movs r7,#125
    svc #0
    pop {r7,pc}

    .global a7_raw_cacheflush
    .hidden a7_raw_cacheflush
    .type a7_raw_cacheflush,%function
    .thumb_func
a7_raw_cacheflush:
    push {r7,lr}
    movw r7,#2
    movt r7,#15
    svc #0
    pop {r7,pc}

    .global a7_raw_open
    .hidden a7_raw_open
    .type a7_raw_open,%function
    .thumb_func
a7_raw_open:
    push {r7,lr}
    movs r2,#0
    movs r7,#5
    svc #0
    pop {r7,pc}

    .global a7_raw_read
    .hidden a7_raw_read
    .type a7_raw_read,%function
    .thumb_func
a7_raw_read:
    push {r7,lr}
    movs r7,#3
    svc #0
    pop {r7,pc}

    .global a7_raw_close
    .hidden a7_raw_close
    .type a7_raw_close,%function
    .thumb_func
a7_raw_close:
    push {r7,lr}
    movs r7,#6
    svc #0
    pop {r7,pc}

    .global a7_raw_stat64
    .hidden a7_raw_stat64
    .type a7_raw_stat64,%function
    .thumb_func
a7_raw_stat64:
    push {r7,lr}
    movs r7,#195
    svc #0
    pop {r7,pc}
