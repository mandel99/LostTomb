#pragma once
#include "building/TypeQueries.h"
#include "runtime/TextLoading.h"
#include "runtime/StatusLogFormat.h"
typedef struct ResourceQuantityLive {
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    char *integerText; /* 0x00E34238, 256 bytes */
    char *selectedText; /* 0x00D3A4C0 */
    TextSelection *selection; /* 0x00E20764 */
} ResourceQuantityLive;
void UiResourceQuantityText(ResourceQuantityLive *,int32_t,int32_t,int32_t,int32_t *); /*004CA3D0*/
