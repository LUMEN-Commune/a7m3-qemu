/* Generated from the pinned 159 four-stock delta and isolated v8 unwind-enabled menu/Fn ELFs. */
#ifndef A7M3_RUNTIME_PLAN_V2_H
#define A7M3_RUNTIME_PLAN_V2_H
#include <stdint.h>
typedef struct { uint8_t module, old_kind, old_module, new_module;
    uint32_t rva, old_rva, old_addend, disk_word, new_rva;
    const char *new_symbol; } a7_rebind_slot;
static const a7_rebind_slot a7_rebind_slots[17] = {
  {0,2,0,0,0x121d638u,0x5fb659u,0x0u,0x0u,0x17305u,"a7m3_popup_v8_label_event"},
  {0,2,0,0,0x121e8b0u,0x5fb659u,0x0u,0x0u,0x1733du,"a7m3_popup_v8_icon_event"},
  {1,1,1,0,0x87b6f0u,0x213e59u,0x0u,0x213e59u,0x11c51u,"a7m3_menu_receiver_setting_entry"},
  {1,1,1,0,0x87b6f4u,0x20f7b9u,0x0u,0x20f7b9u,0x16f45u,"a7m3_menu_mode_setting_exit"},
  {1,2,0,1,0x8d5148u,0x5fb659u,0x0u,0x0u,0x1fd1u,"a7m3_fnq_fn_on_mouse"},
  {1,2,0,1,0x8d5320u,0x5fb659u,0x0u,0x0u,0x2189u,"a7m3_fnq_dialog_on_mouse"},
  {1,2,0,0,0x8d5500u,0x5fb659u,0x0u,0x0u,0x12ad9u,"a7m3_menu_receiver_list_header_event"},
  {1,2,0,1,0x8d6ed8u,0x5fb659u,0x0u,0x0u,0x2181u,"a7m3_fnq_quick_on_mouse"},
  {1,2,0,0,0x8dddd0u,0x5fb659u,0x0u,0x0u,0x120cdu,"a7m3_menu_receiver_container_event"},
  {1,3,1,0,0x8e4d88u,0x54fefdu,0x0u,0x157824u,0x17341u,"a7m3_popup_v8_open_wrapper"},
  {1,3,1,0,0x8e5548u,0x54eb65u,0x0u,0x157824u,0x17361u,"a7m3_popup_v8_close_wrapper"},
  {2,1,2,1,0x292280u,0x1974c5u,0x0u,0x1974c5u,0x39c1u,"a7m3_fnq_fn_entry"},
  {2,1,2,1,0x292284u,0x1974e9u,0x0u,0x1974e9u,0x3bb5u,"a7m3_fnq_fn_exit"},
  {2,1,2,1,0x2952b8u,0x1d0e75u,0x0u,0x1d0e75u,0x3c11u,"a7m3_fnq_quick_entry"},
  {2,1,2,1,0x2952bcu,0x1d0605u,0x0u,0x1d0605u,0x3c39u,"a7m3_fnq_quick_exit"},
  {3,1,3,1,0x83ab0u,0x43775u,0x0u,0x43775u,0x3c95u,"a7m3_fnq_dialog_entry"},
  {3,1,3,1,0x83ab4u,0x42afdu,0x0u,0x42afdu,0x3ca9u,"a7m3_fnq_dialog_exit"},
};
#endif
