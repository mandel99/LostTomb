#pragma once

#include "ui/CityIngameDispatch.h"
#include "scenario/SceneRouting.h"

typedef struct EditorCityToolsContext {
    const ConstructionInputContext *construction;
    BuildMenuContext *menu;
    uint32_t *buttonParameter;
    uint32_t *previewMode;
    int32_t *editorCategory;
    const CityBuildPopupSize *popupSizes;
    int32_t *popupCount,*popupYOffset,*popupWidth;
    SceneRouting *routing;
} EditorCityToolsContext;

/* Whole Native409AC0/409CF0. Popup arms return before drag reset exactly as
 * in the executable; action13's later tool remap remains unreachable. */
void EditorCityToolSelect(const EditorCityToolsContext *);
void EditorCityPreviewSelect(const EditorCityToolsContext *);
