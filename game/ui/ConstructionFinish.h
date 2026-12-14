#pragma once

#include "ui/ConstructionInput.h"
#include "building/ConstructionCommit.h"
#include "editor/TerrainRefresh.h"

typedef struct ConstructionFinishContext {
    const ConstructionInputContext *input;
    const ConstructionCommitContext *commit;
    EditorTerrainContext *editor;
    uint32_t *selectionTile;       /* 0x00BCA2C4; distinct from BCA300. */
    const uint32_t *fallbackTile;   /* 0x00BCA2E4. */
    const int32_t *orientation;      /* 0x00BCA2E0. */
} ConstructionFinishContext;

/* Complete00405E90. All borrowed contexts refer to the same live scene.
 * Native result is void; status only propagates a real child IDIV fault. */
PercentageScaleStatus ConstructionFinish(
    const ConstructionFinishContext *);
