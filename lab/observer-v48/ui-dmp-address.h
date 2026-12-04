/* DMP virtual-buffer validation, independent of the GPE physical-buffer ABI.
 * Runtime adapter must read genuine current-process pagemap entries. */
#ifndef UI_DMP_ADDRESS_H
#define UI_DMP_ADDRESS_H
#include <stddef.h>
#include <stdint.h>

struct ui_dmp_page_check {
    uint32_t virtual_address;
    size_t span, pages, seen;
    uint64_t first_pfn;
};
static int ui_dmp_page_begin(struct ui_dmp_page_check *c, uint32_t address, size_t span)
{
    if (!c || address < 4096 || !span || span > 64u*1024u*1024u ||
        (uint64_t)address + span > (UINT64_C(1)<<32)) return -5;
    c->virtual_address=address; c->span=span; c->seen=0; c->first_pfn=0;
    c->pages=((address & 4095u)+span+4095u)/4096u;
    return 0;
}
static int ui_dmp_page_add(struct ui_dmp_page_check *c, uint64_t entry)
{
    uint64_t pfn=entry & ((UINT64_C(1)<<55)-1);
    if (c->seen>=c->pages || !(entry & (UINT64_C(1)<<63)) ||
        (entry & (UINT64_C(1)<<62)) || pfn<0x20000u || pfn>=0x40000u) return -5;
    if (!c->seen) c->first_pfn=pfn;
    else if (pfn!=c->first_pfn+c->seen) return -5;
    ++c->seen;
    return 0;
}
static int ui_dmp_page_finish(const struct ui_dmp_page_check *c, uint32_t *physical)
{
    uint64_t first=c->first_pfn*4096u+(c->virtual_address&4095u);
    if (!physical || c->seen!=c->pages || first<0x20000000u ||
        first+c->span>0x40000000u) return -5;
    *physical=(uint32_t)first;
    return 0;
}
#endif
