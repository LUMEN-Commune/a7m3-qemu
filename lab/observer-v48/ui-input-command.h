#ifndef A7M3_UI_INPUT_COMMAND_H
#define A7M3_UI_INPUT_COMMAND_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum ui_command_kind {
    UI_COMMAND_INVALID = 0,
    UI_COMMAND_MENU = 1,
    UI_COMMAND_BACK = 2,
    UI_COMMAND_SNAPSHOT = 3,
    UI_COMMAND_ENTER = 4,
    UI_COMMAND_DISP = 5,
    UI_COMMAND_TAP = 6,
    UI_COMMAND_DRAG = 7,
    UI_COMMAND_STATUS = 8,
    UI_COMMAND_NAV7 = 9, UI_COMMAND_NAV8 = 10,
    UI_COMMAND_NAV9 = 11, UI_COMMAND_NAVA = 12,
    UI_COMMAND_POINTER_ON = 13, UI_COMMAND_POINTER_OFF = 14,
    UI_COMMAND_FN = 15,
    UI_COMMAND_DIAL1_PLUS, UI_COMMAND_DIAL1_MINUS,
    UI_COMMAND_DIAL2_PLUS, UI_COMMAND_DIAL2_MINUS,
    UI_COMMAND_MODE, UI_COMMAND_MODE_STATUS,
    UI_COMMAND_WHEEL_PLUS, UI_COMMAND_WHEEL_MINUS,
    UI_COMMAND_WHEEL2_PLUS, UI_COMMAND_WHEEL2_MINUS,
    UI_COMMAND_NATIVE_INSTALL, UI_COMMAND_NATIVE_STATUS, UI_COMMAND_NATIVE_TRACE, UI_COMMAND_NATIVE_WARM
};

typedef struct ui_input_command {
    enum ui_command_kind kind;
    uint16_t x1;
    uint16_t y1;
    uint16_t x2;
    uint16_t y2;
    uint16_t mode;
} ui_input_command;

/* The native framebuffer and UI coordinate space are exactly 640 by 480. */
#define UI_COMMAND_MAX_X UINT16_C(639)
#define UI_COMMAND_MAX_Y UINT16_C(479)
#define UI_COMMAND_MAX_LENGTH 31u

static int ui_command_literal(const char *command, size_t length,
                              const char *literal, size_t literal_length)
{
    return length == literal_length &&
           memcmp(command, literal, literal_length) == 0;
}

static int ui_command_uint(const char *command, size_t length, size_t *offset,
                           uint16_t maximum, uint16_t *value)
{
    uint32_t parsed = 0;
    size_t cursor = *offset;
    size_t digits = 0;

    if (cursor >= length || command[cursor] < '0' || command[cursor] > '9')
        return 0;
    while (cursor < length && command[cursor] >= '0' && command[cursor] <= '9') {
        parsed = parsed * UINT32_C(10) + (uint32_t)(command[cursor] - '0');
        if (parsed > maximum) return 0;
        ++cursor;
        ++digits;
    }
    if (digits == 0) return 0;
    *offset = cursor;
    *value = (uint16_t)parsed;
    return 1;
}

static int ui_command_space(const char *command, size_t length, size_t *offset)
{
    if (*offset >= length || command[*offset] != ' ') return 0;
    ++*offset;
    return 1;
}

/*
 * Parse one UART line without its trailing LF.  The grammar is deliberately
 * narrow: ASCII decimal coordinates, one literal space between fields, no
 * signs, tabs, CR, leading/trailing whitespace, suffixes, or truncation.
 */
static int ui_command_parse(const char *command, size_t length,
                            ui_input_command *out)
{
    ui_input_command parsed;
    size_t offset;

    if (command == NULL || out == NULL || length == 0 ||
        length > UI_COMMAND_MAX_LENGTH)
        return 0;
    memset(&parsed, 0, sizeof parsed);

    if (ui_command_literal(command, length, "menu", 4))
        parsed.kind = UI_COMMAND_MENU;
    else if (ui_command_literal(command, length, "back", 4))
        parsed.kind = UI_COMMAND_BACK;
    else if (ui_command_literal(command, length, "snapshot", 8))
        parsed.kind = UI_COMMAND_SNAPSHOT;
    else if (ui_command_literal(command, length, "enter", 5))
        parsed.kind = UI_COMMAND_ENTER;
    else if (ui_command_literal(command, length, "disp", 4))
        parsed.kind = UI_COMMAND_DISP;
    else if (ui_command_literal(command, length, "nav7", 4)) parsed.kind = UI_COMMAND_NAV7;
    else if (ui_command_literal(command, length, "nav8", 4)) parsed.kind = UI_COMMAND_NAV8;
    else if (ui_command_literal(command, length, "nav9", 4)) parsed.kind = UI_COMMAND_NAV9;
    else if (ui_command_literal(command, length, "nava", 4)) parsed.kind = UI_COMMAND_NAVA;
    else if (ui_command_literal(command, length, "dial1+", 6)) parsed.kind = UI_COMMAND_DIAL1_PLUS;
    else if (ui_command_literal(command, length, "dial1-", 6)) parsed.kind = UI_COMMAND_DIAL1_MINUS;
    else if (ui_command_literal(command, length, "dial2+", 6)) parsed.kind = UI_COMMAND_DIAL2_PLUS;
    else if (ui_command_literal(command, length, "dial2-", 6)) parsed.kind = UI_COMMAND_DIAL2_MINUS;
    else if (ui_command_literal(command, length, "wheel+", 6)) parsed.kind = UI_COMMAND_WHEEL_PLUS;
    else if (ui_command_literal(command, length, "wheel-", 6)) parsed.kind = UI_COMMAND_WHEEL_MINUS;
    else if (ui_command_literal(command, length, "wheel2+", 7)) parsed.kind = UI_COMMAND_WHEEL2_PLUS;
    else if (ui_command_literal(command, length, "wheel2-", 7)) parsed.kind = UI_COMMAND_WHEEL2_MINUS;
    else if (length > 5 && memcmp(command, "mode-", 5) == 0) {
        const char *name = command + 5;
        size_t n = length - 5;
        parsed.kind = UI_COMMAND_MODE;
        if (ui_command_literal(name,n,"auto",4)) parsed.mode = 1;
        else if (ui_command_literal(name,n,"p",1)) parsed.mode = 3;
        else if (ui_command_literal(name,n,"s",1)) parsed.mode = 4;
        else if (ui_command_literal(name,n,"a",1)) parsed.mode = 5;
        else if (ui_command_literal(name,n,"m",1)) parsed.mode = 6;
        else if (ui_command_literal(name,n,"movie",5)) parsed.mode = 10;
        else if (ui_command_literal(name,n,"scn",3)) parsed.mode = 11;
        else if (ui_command_literal(name,n,"status",6)) parsed.kind = UI_COMMAND_MODE_STATUS;
        else return 0;
    }
    else if (ui_command_literal(command, length, "pointer-on", 10)) parsed.kind = UI_COMMAND_POINTER_ON;
    else if (ui_command_literal(command, length, "pointer-off", 11)) parsed.kind = UI_COMMAND_POINTER_OFF;
    else if (ui_command_literal(command, length, "fn", 2)) parsed.kind = UI_COMMAND_FN;
    else if (ui_command_literal(command, length, "native-install", 14))
        parsed.kind = UI_COMMAND_NATIVE_INSTALL;
    else if (ui_command_literal(command, length, "native-warm", 11))
        parsed.kind = UI_COMMAND_NATIVE_WARM;
    else if (ui_command_literal(command, length, "native-trace", 12))
        parsed.kind = UI_COMMAND_NATIVE_TRACE;
    else if (ui_command_literal(command, length, "native-status", 13))
        parsed.kind = UI_COMMAND_NATIVE_STATUS;
    else if (ui_command_literal(command, length, "status", 6))
        parsed.kind = UI_COMMAND_STATUS;
    else if (length > 4 && memcmp(command, "tap ", 4) == 0) {
        parsed.kind = UI_COMMAND_TAP;
        offset = 4;
        if (!ui_command_uint(command, length, &offset, UI_COMMAND_MAX_X,
                             &parsed.x1) ||
            !ui_command_space(command, length, &offset) ||
            !ui_command_uint(command, length, &offset, UI_COMMAND_MAX_Y,
                             &parsed.y1) || offset != length)
            return 0;
    } else if (length > 5 && memcmp(command, "drag ", 5) == 0) {
        parsed.kind = UI_COMMAND_DRAG;
        offset = 5;
        if (!ui_command_uint(command, length, &offset, UI_COMMAND_MAX_X,
                             &parsed.x1) ||
            !ui_command_space(command, length, &offset) ||
            !ui_command_uint(command, length, &offset, UI_COMMAND_MAX_Y,
                             &parsed.y1) ||
            !ui_command_space(command, length, &offset) ||
            !ui_command_uint(command, length, &offset, UI_COMMAND_MAX_X,
                             &parsed.x2) ||
            !ui_command_space(command, length, &offset) ||
            !ui_command_uint(command, length, &offset, UI_COMMAND_MAX_Y,
                             &parsed.y2) || offset != length)
            return 0;
    } else {
        return 0;
    }
    *out = parsed;
    return 1;
}

/* Preserve the original helper for existing callers and tests. */
static inline int ui_command_action(const char *command, size_t length)
{
    ui_input_command parsed;
    return ui_command_parse(command, length, &parsed) ? (int)parsed.kind : 0;
}

#endif
