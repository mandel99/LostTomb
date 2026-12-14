#pragma once
#include "building/ConstructionCommit.h"
#include "map/ConstructionConnections.h"

typedef struct ConstructionPreviewCity {
    uint8_t native0000[0x4600];
    uint32_t native4600;
    uint8_t native4604[0x3d4];
} ConstructionPreviewCity;
_Static_assert(sizeof(ConstructionPreviewCity)==0x49d8 &&
    offsetof(ConstructionPreviewCity,native4600)==0x4600,
    "native preview city view");

typedef struct ConstructionPreviewContext {
    const ConstructionCommitContext *commit;
    const ConstructionConnectionContext *connection;
    const FerryRouteQueryContext *ferryRoute;
    const FerryLandingQueries *ferryLandings;
    const ConstructionPreviewCity *cities; /* Same 0x00EA1870 city bank. */
    uint8_t *ferryLinkAccepted; /* 0x00BCA315, same byte borrowed by commit. */
} ConstructionPreviewContext;

/* Whole0046FEF0, reusing the actual MenuDragPreviewParent C algorithm.
 * All nested contexts alias the same live scene. Native logical return is
 * void; C status only propagates a genuine checked child IDIV fault. */
PercentageScaleStatus ConstructionPreview(
    const ConstructionPreviewContext *,int32_t x1,int32_t y1,
    int32_t x2,int32_t y2,int32_t tool);
