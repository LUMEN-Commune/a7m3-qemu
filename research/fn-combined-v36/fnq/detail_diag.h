#ifndef DETAIL_DIAG_H
#define DETAIL_DIAG_H
#include <stdint.h>
/* phase, last stage, page, detail view, net raw row, logical, selected,
 * image, root count, target model value, current model value, current UI TID,
 * recorded UI TID, unexpected scene ID, move attempts, posted confirmations. */
static volatile uint32_t detail_diag[16];
#define DTRACE(n) (detail_diag[1]=(uint32_t)(n))
#endif
