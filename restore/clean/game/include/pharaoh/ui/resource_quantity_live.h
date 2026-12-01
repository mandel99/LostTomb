#ifndef PHARAOH_RESOURCE_QUANTITY_LIVE_H
#define PHARAOH_RESOURCE_QUANTITY_LIVE_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/runtime/status_log_format.h"
typedef struct PharaohResourceQuantityLive {
    const PharaohBuildingTypeRecord *buildings; /* 007999D8 */
    char *integer_text; /* 00E34238, 256 bytes */
    char *selected_text; /* 00D3A4C0 */
    PharaohTextSelection *selection;
} PharaohResourceQuantityLive;
void pharaoh_ui_resource_quantity_text(PharaohResourceQuantityLive *,int32_t,int32_t,int32_t,int32_t *); /*004CA3D0*/
#endif
