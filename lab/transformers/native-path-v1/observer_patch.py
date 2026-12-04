"""Exact source edits for the PC-only native pointer path."""

from pathlib import Path


def change(text, before, after):
    if text.count(before) != 1:
        raise ValueError(f"Expected one source anchor: {before[:130]}")
    return text.replace(before, after, 1)


def remove_between(text, start, end):
    if text.count(start) != 1 or text.count(end) != 1:
        raise ValueError(f"Expected unique source anchors: {start!r}, {end!r}")
    a, b = text.index(start), text.index(end)
    if a >= b:
        raise ValueError("Source anchor order differs")
    return text[:a] + text[b:]


def patch_source(source):
    command = source / "ui-input-command.h"
    text = command.read_text(encoding="utf-8")
    text = change(text, "    UI_COMMAND_WHEEL2_PLUS, UI_COMMAND_WHEEL2_MINUS\n",
                  "    UI_COMMAND_WHEEL2_PLUS, UI_COMMAND_WHEEL2_MINUS,\n"
                  "    UI_COMMAND_NATIVE_INSTALL, UI_COMMAND_NATIVE_STATUS\n")
    text = change(text, '    else if (ui_command_literal(command, length, "status", 6))\n',
                  '    else if (ui_command_literal(command, length, "native-install", 14))\n'
                  '        parsed.kind = UI_COMMAND_NATIVE_INSTALL;\n'
                  '    else if (ui_command_literal(command, length, "native-status", 13))\n'
                  '        parsed.kind = UI_COMMAND_NATIVE_STATUS;\n'
                  '    else if (ui_command_literal(command, length, "status", 6))\n')
    command.write_text(text, encoding="utf-8", newline="\n")

    touch = source / "ui-touch-instrument.h"
    text = touch.read_text(encoding="utf-8")
    text = change(text, "                            command->kind != UI_COMMAND_POINTER_OFF))",
                  "                            command->kind != UI_COMMAND_POINTER_OFF &&\n"
                  "                            command->kind != UI_COMMAND_NATIVE_INSTALL &&\n"
                  "                            command->kind != UI_COMMAND_NATIVE_STATUS))")
    text = remove_between(text, "typedef int (*pc_menu_pointer_fn)", "/* Called only by observe_draw()")
    text = change(text, "        if (command.kind == UI_COMMAND_STATUS) {\n",
                  "        if (command.kind == UI_COMMAND_NATIVE_INSTALL) {\n"
                  "            pc_native_install();\n"
                  "            continue;\n"
                  "        }\n"
                  "        if (command.kind == UI_COMMAND_NATIVE_STATUS) {\n"
                  "            pc_native_status();\n"
                  "            continue;\n"
                  "        }\n"
                  "        if (command.kind == UI_COMMAND_STATUS) {\n")
    text = change(text, "int posted = pc_post_pointer_on_ui(&command);", "int posted = ui_touch_post(&command);")
    text = remove_between(text, "    /* Detail selection is published", "}\n\n#endif")
    touch.write_text(text, encoding="utf-8", newline="\n")

    observer = source / "ui-observe.c"
    text = observer.read_text(encoding="utf-8")
    text = change(text, '#include "ui-touch-instrument.h"',
                  '#include "pc-native-runtime.h"\n#include "ui-touch-instrument.h"')
    text = change(text, "            action==UI_COMMAND_DRAG) {",
                  "            action==UI_COMMAND_DRAG ||\n"
                  "            action==UI_COMMAND_NATIVE_INSTALL || action==UI_COMMAND_NATIVE_STATUS) {")
    text = remove_between(text, "            if ((action==UI_COMMAND_TAP || action==UI_COMMAND_DRAG)",
                          "            if (!ui_touch_enqueue(&parsed))")
    text = change(text, "static int install_rm_hook(uintptr_t base,",
                  "static void install_graphics_jump(unsigned char *address, uintptr_t replacement)\n"
                  "{\n"
                  "    void *page = (void *)((uintptr_t)address & ~(uintptr_t)4095);\n"
                  "    if (((uintptr_t)address & 4095) > 4096 - 8 ||\n"
                  "        mprotect(page, 4096, PROT_READ | PROT_WRITE | PROT_EXEC)) {\n"
                  '        record("graphics.mprotect.write.error", errno);\n'
                  "        _exit(71);\n"
                  "    }\n"
                  "    thumb_jump(address, replacement);\n"
                  "    __builtin___clear_cache((char *)address, (char *)address + 8);\n"
                  "    if (mprotect(page, 4096, PROT_READ | PROT_EXEC)) {\n"
                  '        record("graphics.mprotect.restore.error", errno);\n'
                  "        _exit(71);\n"
                  "    }\n"
                  "}\n"
                  "\nstatic int install_rm_hook(uintptr_t base,")
    text = change(text, """    unsigned char *code = mmap(NULL, 4096, PROT_READ|PROT_WRITE|PROT_EXEC, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
    if (code == MAP_FAILED) return -1;
    if (mprotect((void *)((uintptr_t)address & ~(uintptr_t)4095),4096,PROT_READ|PROT_WRITE|PROT_EXEC)) {
        munmap(code,4096); return -1;
    }
""", """    unsigned char *code = mmap(NULL, 4096, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
    if (code == MAP_FAILED) return -1;
""")
    text = change(text, """    *original = (entry_fn)((uintptr_t)code | 1);
    __builtin___clear_cache((char *)code,(char *)code + 24);
    thumb_jump(address,(uintptr_t)replacement);
    __builtin___clear_cache((char *)address,(char *)address + 8);
""", """    __builtin___clear_cache((char *)code,(char *)code + 24);
    if (mprotect(code, 4096, PROT_READ | PROT_EXEC)) {
        munmap(code, 4096);
        return -1;
    }
    *original = (entry_fn)((uintptr_t)code | 1);
    install_graphics_jump(address, (uintptr_t)replacement);
""")
    text = change(text, "    unsigned char *tramp=mmap(NULL,4096,PROT_READ|PROT_WRITE|PROT_EXEC,",
                  "    unsigned char *tramp=mmap(NULL,4096,PROT_READ|PROT_WRITE,")
    text = change(text, """        if (mprotect((void *)(address&~(uintptr_t)4095),4096,PROT_READ|PROT_WRITE|PROT_EXEC)) {
            record("mprotect.error",errno); munmap(tramp,4096); return;
        }
""", "")
    text = change(text, "    if (install_rm_hook(base,0x73a470,executor,observe_rm_execute,&original_rm_execute)) {",
                  "    __builtin___clear_cache((char *)tramp,(char *)tramp+sizeof hooks/sizeof hooks[0]*16);\n"
                  "    if (mprotect(tramp, 4096, PROT_READ | PROT_EXEC)) {\n"
                  '        record("graphics.mprotect.trampoline.error", errno);\n'
                  "        munmap(tramp,4096); return;\n"
                  "    }\n"
                  "    if (install_rm_hook(base,0x73a470,executor,observe_rm_execute,&original_rm_execute)) {")
    text = change(text, """    __builtin___clear_cache((char *)tramp,(char *)tramp+sizeof hooks/sizeof hooks[0]*16);
    for (unsigned i=0;i<sizeof hooks/sizeof hooks[0];++i) {
        unsigned char *address=(void *)(base+hooks[i].offset);
        thumb_jump(address,(uintptr_t)hooks[i].replacement);
        __builtin___clear_cache((char *)address,(char *)address+8);
    }
""", """    for (unsigned i=0;i<sizeof hooks/sizeof hooks[0];++i) {
        unsigned char *address=(void *)(base+hooks[i].offset);
        install_graphics_jump(address, (uintptr_t)hooks[i].replacement);
    }
    record("graphics.text.rx_restored", sizeof hooks/sizeof hooks[0]+1);
""")
    observer.write_text(text, encoding="utf-8", newline="\n")


def patch_viewer(text):
    text = change(text, "D=Path('/delivery/test-backend')", "D=Path(__file__).resolve().parent")
    text = change(text, "snapshot('viewer-initial',timeout=65)", "snapshot('viewer-initial',timeout=180)")
    return change(text, "menu|fn|enter|back|disp|snapshot|status|nav[789a]",
                  "menu|fn|enter|back|disp|snapshot|status|native-(?:install|status)|nav[789a]")
