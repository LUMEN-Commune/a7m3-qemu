#include <stdint.h>

extern void *widget_system(void)
    __asm__("_ZN2ux6wgtsys12WidgetSystem15sys_getInstanceEv");
extern void framebuffer_position(const void *,unsigned char,int16_t *,int16_t *)
    __asm__("_ZNK2ux6wgtsys12WidgetSystem24getMousePosInFramebufferEhRsS2_");

/* Called only by the current menu's UI-thread receiver. */
int menu_receiver_mouse_position(void *ui,uint32_t mouse,int32_t *x,int32_t *y) {
    int16_t sx=32767,sy=32767;
    void *system;
    (void)ui;
    if (mouse>=4 || x==0 || y==0) return 0;
    system=widget_system();
    if (!system) return 0;
    framebuffer_position(system,(unsigned char)mouse,&sx,&sy);
    *x=sx;*y=sy;
    return sx!=32767 || sy!=32767;
}
