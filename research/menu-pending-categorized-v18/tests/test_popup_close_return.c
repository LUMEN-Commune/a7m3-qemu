#define POPUP_ADAPTER_HOST_TEST 1
#include "../popup/popup_adapter.c"

#include <assert.h>
#include <stdio.h>

static int stage, close_result, normalized, view_family, popup_open;
static int stock_mouse_calls, popup_claim_calls, header_claim_calls;
static int popup_claim_result, header_claim_result;
void a7m3_menu_mode_cancel_return(void) {}
void popup_adapter_host_stock_on_mouse(void *receiver, const void *event) {
    assert(receiver == (void *)1 && event == (void *)2);
    ++stock_mouse_calls;
}
int popup_adapter_host_stock_open(void *popup, void *info, void *node) {
    (void)popup; (void)info; (void)node;
    return 1;
}
int popup_adapter_host_stock_close(void *popup) {
    assert(popup == (void *)1 && stage == 1 && view_family == 2 && popup_open);
    stage = 2;
    if (close_result == 1) popup_open = 0;
    return close_result;
}
int a7m3_menu_receiver_popup_claim(void *receiver, const void *event,
                                   uint32_t kind) {
    assert(receiver == (void *)1 && event == (void *)2);
    assert(kind == A7M3_POPUP_RECEIVER_LABEL || kind == A7M3_POPUP_RECEIVER_ICON);
    ++popup_claim_calls;
    return popup_claim_result;
}
int a7m3_menu_receiver_header_icon_claim(void *receiver, const void *event) {
    assert(receiver == (void *)1 && event == (void *)2);
    ++header_claim_calls;
    return header_claim_result;
}
void a7m3_menu_receiver_popup_opened(void *popup, void *node) {
    (void)popup; (void)node;
}
void a7m3_menu_receiver_popup_closing(void *popup) {
    assert(popup == (void *)1 && stage == 0);
    stage = 1;
}
int a7m3_menu_mode_after_popup_close(void *popup) {
    assert(popup == (void *)1 && stage == 2 && view_family == 2 && !popup_open);
    ++normalized;
    stage = 3;
    return 1;
}
int main(void) {
    close_result = 1; view_family = 2; popup_open = 1;
    assert(a7m3_popup_v8_close_wrapper((void *)1) == 1);
    assert(stage == 3 && normalized == 1 && view_family == 2 && !popup_open);
    view_family = 1; /* enclosing stock Back handler finishes the transition */
    stage = normalized = 0;
    close_result = 0; view_family = 2; popup_open = 1;
    assert(a7m3_popup_v8_close_wrapper((void *)1) == 0);
    assert(stage == 2 && normalized == 0 && popup_open);
    a7m3_popup_v8_icon_event((void *)1, (void *)2);
    assert(stock_mouse_calls == 1 && popup_claim_calls == 1 && header_claim_calls == 1);
    a7m3_popup_v8_label_event((void *)1, (void *)2);
    assert(stock_mouse_calls == 2 && popup_claim_calls == 2 && header_claim_calls == 1);
    popup_claim_result = 1;
    a7m3_popup_v8_icon_event((void *)1, (void *)2);
    assert(stock_mouse_calls == 2 && popup_claim_calls == 3 && header_claim_calls == 1);
    popup_claim_result = 0;
    header_claim_result = 1;
    a7m3_popup_v8_icon_event((void *)1, (void *)2);
    assert(stock_mouse_calls == 2 && popup_claim_calls == 4 && header_claim_calls == 2);
    puts("PASS stock close ordering, exact once foreign fallback and no repeat for claimed contacts");
    return 0;
}
