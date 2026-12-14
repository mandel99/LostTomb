#pragma once
#include "building/TypeQueries.h"
#include "runtime/TextLoading.h"
typedef struct BuildingWarningContext {
    const BuildingTypeRecord *buildings;
    TextSelection *text; /* 0x00E20764 */
    char *message; /* 0x00D3A4C0; caller guarantees original buffer capacity */
} BuildingWarningContext;
uint32_t BuildingWarningLive(const BuildingWarningContext *,int32_t); /* 004CA770; full EAX */
