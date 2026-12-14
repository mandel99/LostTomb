#pragma once
#include "building/ConstructionUndo.h"
#include "map/ConstructionRoutes.h"

typedef struct ConstructionInputContext {
    const uint32_t *anchorTile;
    const int32_t *anchorX,*anchorY,*mapOrigin;
    const uint8_t *inputLocked,*bytesAb623c;
    int32_t *startY,*endY,*startX,*endX; /*0x006059D4/D8/DC/E0*/
    uint8_t *byte605798,*currentWindow,*redraw; /*0x00605798/E38DDA/E38DCA*/
    uint32_t *firstTile,*initialCellByte,*dragStarted; /*0x006059D0/BC96CC/6059E4*/
    int32_t *tool,*ferryState; /*0x006059E8/BCA310*/
    const int32_t *ferryFirstBuilding; /*0x00BC9800*/
    BuildingTypeRecord *buildings;
    const ConstructionUndoContext *undo;
    const ConstructionRouteContext *routes;
} ConstructionInputContext;

/* Complete00405C20/00405BA0, reusing real undo/routes/ferry C. Every shared
   pointer aliases its actual native owner; no default routing/cancel action. */
void ConstructionBegin(const ConstructionInputContext *);
uint32_t ConstructionCancelLive(const ConstructionInputContext *);
