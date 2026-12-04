/* Shared verbatim with the integration fixtures. A popup claim owns the
 * contact and clears earlier controller gestures before returning. */
static int component_detail_pointer(uint32_t phase,int32_t x,int32_t y) {
#if defined(FNQ_MY_MENU_NATIVE)
    if (mymenu_pointer(phase,x,y)) return 1;
#endif
    if (caution_pointer(phase,x,y)) return 1;
    if (phase==1 && native_tid()==detail_owner()) {
        date_reset();
        scale_reset();
        iso_limit_reset();
        wb_reset();
        style_reset();
    }
    if (popup_pointer(phase,x,y)) {
        scale_reset();
        date_reset();
        iso_limit_reset();
        wb_reset();
        style_reset();
        return 1;
    }
    if (iso_limit_pointer(phase,x,y)) return 1;
    if (wb_pointer(phase,x,y)) return 1;
    if (style_pointer(phase,x,y)) return 1;
    if (date_pointer(phase,x,y)) return 1;
    if (!popup_seen && scale_pointer(phase,x,y)) return 1;
    return !popup_seen && detail_handle(phase,x,y);
}
