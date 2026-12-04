#include "detail_hit.h"
#include <stddef.h>

extern void *stock_detail_manager __asm__("pViewManager");
extern void *view_widget(void *, uint32_t) __asm__("_ZN8ViewBase9getWidgetEj");
extern int wb_get_id(void *) __asm__("_ZN16CmnMenuTableUtil9getMenuIdEv");
extern int wb_count(void *,void *) __asm__("_ZN15CmnViewMenuData11getCountAllEPK21CmnViewMenuItemStruct");
extern int wb_subitem(void *,void *,int,void **) __asm__("_ZN15CmnViewMenuData10getSubItemEPK21CmnViewMenuItemStructiPPS0_");
extern int wb_id(void *,void *) __asm__("_ZN15CmnViewMenuData5getIdEPK21CmnViewMenuItemStruct");
extern int wb_gray(void *,void *) __asm__("_ZN15CmnViewMenuData13isItemGreyoutEPK21CmnViewMenuItemStruct");

static void *detail_field(void *p,size_t off) {
    return *(void *const *)((unsigned char *)p+off);
}

/* Match the complete visible scene observed in the PC runs, including its
 * root and shooting background. Extra dialogs or overlays fail closed. */
static void *detail_scan_view_with_menu(uint32_t *page,int vertical,void **enclosing_menu) {
    void *manager=stock_detail_manager,*found=NULL,*menu=NULL;
    if (enclosing_menu) *enclosing_menu=NULL;
    if (!manager) return NULL;
    uint32_t count=*(const uint32_t *)manager;
    unsigned char *slots=detail_field(manager,32);
    if (!slots || count>256) return NULL;
    uint32_t background=0;
    unsigned menu_depth=0;
    for (uint32_t i=0;i<count;++i) {
        void *v=detail_field(slots,16*i+4);
        if (!v) continue;
        uint32_t id=*(const uint32_t *)(slots+16*i+8);
        switch(id){
        case 0x97: background|=1; break;
        case 0x9a: background|=2; break;
        case 0x98: background|=4; break;
        case 0xbe: background|=8; break;
        case 0x11:
            if (found || menu_depth || !named(v,"12ViewBaseMenu")) return NULL;
            menu_depth=1; break;
        case 0xaf:
            if (found || menu_depth!=1 || !named(v,"15ViewSettingMenu")) return NULL;
            menu_depth=2; menu=v; break;
        default:
            if (menu_depth==1) return NULL;
            /* Focus Settings can be opened through Camera Settings 1, page 5. */
            if (!vertical && menu_depth==2 && (id!=0x4c || !named(v,"12ViewFocusSet"))) return NULL;
            if (vertical==1 && family_of(v)==BELT_UNKNOWN) {detail_diag[13]=id; return NULL;}
            if (found) return NULL;
            found=v; *page=id; break;
        }
    }
    if (background!=15) return NULL;
    if (enclosing_menu && found) *enclosing_menu=menu;
    return found;
}

static void *detail_scan_view(uint32_t *page,int vertical) {
    return detail_scan_view_with_menu(page,vertical,NULL);
}

static void *detail_active_view(uint32_t *page) { return detail_scan_view(page,1); }

typedef struct { void *model,*parent,*item; } detail_belt_item;

typedef int (*detail_model_query)(void *,void *);
typedef int (*detail_model_child)(void *,void *,int,void **);

static int detail_data_row(const detail_hit *hit,int navigation,detail_belt_item *row) {
    if (!hit->view || !hit->belt || family_of(hit->view)!=BELT_DATA) return 0;
    unsigned char *body=(unsigned char *)hit->belt+0x3f8;
    void *model=detail_field(body,0x1030),*parent=detail_field(body,0x1028),*item=NULL;
    if (!model || !parent || (navigation && !named(model,"15CmnViewMenuData"))) return 0;
    if (hit->page==0xd3) {
        void *util=detail_field(hit->view,0x1a4);
        if (!util || detail_field(util,0)!=model || model!=detail_field(hit->view,0x1a0)) return 0;
    }
    void *vtable=detail_field(model,0);
    if (!vtable) return 0;
    detail_model_query count=(detail_model_query)detail_field(vtable,0x20);
    detail_model_child child=(detail_model_child)detail_field(vtable,0x64);
    if (!count || !child || hit->logical<0 ||
        hit->logical>=count(model,parent)) return 0;
    if (!child(model,parent,hit->logical,&item) || !item) return 0;
    *row=(detail_belt_item){model,parent,item};
    return 1;
}

static int detail_wb_item(const detail_hit *hit,int selected,int *key,void **first) {
    detail_belt_item row;
    if (!detail_data_row(hit,0,&row)) return 0;
    void *model=row.model,*parent=row.parent,*item=row.item;
    void *vtable=detail_field(model,0);
    detail_model_query count=(detail_model_query)detail_field(vtable,0x20);
    detail_model_query cursor=(detail_model_query)detail_field(vtable,0x1c);
    detail_model_query has_children=(detail_model_query)detail_field(vtable,0x60);
    detail_model_child child=(detail_model_child)detail_field(vtable,0x64);
    if (!cursor || !has_children || wb_gray(model,item)) return 0;
    *first=item;
    if (selected && cursor(model,parent)!=hit->logical) { DTRACE(52); return 0; }
    /* getMenuId returns the selected child of a branch. Keep that leaf ID
     * separate from the belt's own first-level item, verified above. */
    if (has_children(model,item)) {
        void *leaf=NULL;
        int index=cursor(model,item);
        if (index<0 || index>=count(model,item) || !child(model,item,index,&leaf) ||
            !leaf || leaf==item || wb_gray(model,leaf)) return 0;
        item=leaf;
    }
    *key=wb_id(model,item);
    return *key>=0;
}
