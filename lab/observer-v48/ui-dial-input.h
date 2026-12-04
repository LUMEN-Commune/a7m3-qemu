#ifndef A7M3_PC_DIAL_INPUT_H
#define A7M3_PC_DIAL_INPUT_H

/* Stock 4.04 copies 24 bytes of _InfraInputEvent at libObj:0x113c3a.
 * Its signed dial callback reads the count, speed and additional parameter
 * at +8, +12 and +16 and posts through InputService::pushFilterEvent. */
typedef struct {
    uint32_t base, reserved;
    int32_t count, speed;
    uint32_t parameter, tail;
} pc_dial_event;
_Static_assert(sizeof(pc_dial_event) == 24, "4.04 InfraInputEvent size");

static void pc_send_dial(enum ui_command_kind kind)
{
    int second = kind == UI_COMMAND_DIAL2_PLUS || kind == UI_COMMAND_DIAL2_MINUS;
    int step = (kind == UI_COMMAND_DIAL1_PLUS || kind == UI_COMMAND_DIAL2_PLUS) ? 1 : -1;
    uint32_t base = second ? UINT32_C(0x15070040) : UINT32_C(0x15070030);
    void (*callback)(int, pc_dial_event *) = dlsym(RTLD_NEXT, "_ZN12InputService26callback_dial_signed_speedEiP16_InfraInputEvent");
    void *(*acquire)(void) = dlsym(RTLD_NEXT, "_ZN10InfraInput11GetInstanceEv");
    void (*release)(void) = dlsym(RTLD_NEXT, "_ZN10InfraInput15ReleaseInstanceEv");
    int (*inhibited)(void *, int) = dlsym(RTLD_NEXT, "_ZN10InfraInput9GetKeyInhEi");
    void **service = dlsym(RTLD_NEXT, "_ZN12InputService13m_pMyInstanceE");
    if (!callback || !acquire || !release || !inhibited || !service || !*service) {
        record("input.dial.unavailable",base);
        return;
    }
    void *infra = acquire();
    if (!infra) { record("input.dial.unavailable",base); return; }
    /* Both original input registration layouts provide these physical aliases. */
    int blocked = inhibited(infra, second ? 0x10000015 : 0x10000014) ||
                  inhibited(infra, second ? 0x10000017 : 0x10000016);
    release();
    if (blocked) { record("input.dial.inhibited",base); return; }
    pc_dial_event event = {base, 0, step, step, 0, 0};
    callback(0, &event);
    record("input.dial.submitted",base + (step > 0 ? 10u : 11u));
}

#endif
