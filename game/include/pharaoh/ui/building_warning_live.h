#ifndef PHARAOH_BUILDING_WARNING_LIVE_H
#define PHARAOH_BUILDING_WARNING_LIVE_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/runtime/text_loading.h"
typedef struct PharaohBuildingWarningContext {
    const PharaohBuildingTypeRecord *buildings;
    PharaohTextSelection *text;
    char *message; /* 00D3A4C0; caller guarantees original buffer capacity */
} PharaohBuildingWarningContext;
uint32_t pharaoh_building_warning_live(const PharaohBuildingWarningContext *,int32_t); /* 004CA770; full EAX */
#endif
