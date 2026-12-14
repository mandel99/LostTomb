#pragma once
#include "core/RecordGeometry.h"
#include "runtime/CityView.h"
#include "rendering/ImageDraw.h"
#include "monuments/PyramidPreview.h"
#include "monuments/PyramidTileQuery.h"
#include "rendering/UpperSpriteDraw.h"
#include "scenario/PlayerRecord.h"

typedef struct PlacementPreviewLive {
    const CityViewState *view;
    const CityProjectionLookup *projection;
    const MapGridGeometry *geometry;
    ImageDrawContext *draw;
    const int32_t *orientation; /* 0x00BCA2E0 */
    const int32_t *tileHeight,*tileWidth; /* 0x0070E44C, 0x0070E45C */
    const int32_t *anchor,*origin,*anchorX,*anchorY; /* 0x00BCA300, 0x00BCA2D8, 0x00BCA304, 0x00BCA308 */
    const int32_t *mapX,*mapY; /* 0x00BCA2E8, 0x00BCA2EC */
    int32_t *scratchCell; /* 0x00BC9768 */
    const uint32_t *terrain; /* 0x00AF598C; adjacent native cells valid */
    const int32_t (*cellOffsets)[2]; /* 0x005CC8C0 */
    const int32_t (*pixelOffsets)[2]; /* 0x005CFCF0 */
    const int32_t *baseIndices,*specialIndices; /* 0x005E44D0, 0x00603258; preceding seven entries accessible */
    const int32_t *maskImage; /* 0x00F56BE4 */
    uint8_t (*accept)(void *object,uint32_t terrain,int32_t part); /* vtable+10; AL */
} PlacementPreviewLive;
void MonumentPreviewPartsLive(const PlacementPreviewLive *,void *object,
    const ProjectionRecord *parts,int32_t count); /* 004E5490 */
/* Base monument preview, vtable slot 3 of 0x0056F690 and 0x00570198: the
   single part stored at object+0x0C. */
void MonumentBasePreviewLive(const PlacementPreviewLive *,void *object); /* 004E5300 */
void MonumentPreviewSpecialPartsLive(const PlacementPreviewLive *,void *object,
    const int32_t *specialPart, const ProjectionRecord *parts,int32_t count); /* 00545FC0; specialPart aliases object+50 */

typedef struct PyramidPreviewPartLive { int32_t x,y,index,reserved; } PyramidPreviewPartLive;
_Static_assert(sizeof(PyramidPreviewPartLive)==16,"native preview part stride");
typedef struct PyramidDrawPreviewLiveState {
    const PlacementPreviewLive *placement;
    const PyramidPreviewContext *preview;
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *style,*tool; /* 0x005E4EF4, 0x005E6970 */
    const int32_t *doubleWidth,*doubleHeight; /* 0x0070E458, 0x0070E448 */
    const int32_t *sampleCount; /* 0x005CFCDC */
    const PyramidPreviewPartLive *parts,*mastabaParts; /* 0x005E6974, 0x005F1D74 */
    const int32_t *complexOffsets; /* 0x005F5D08 */
} PyramidDrawPreviewLiveState;
void PyramidDrawPreviewLive(const PyramidDrawPreviewLiveState *); /* 004EDBB0 */
typedef struct TempleUpgradePreviewLive {
    const PlacementPreviewLive *placement;
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int16_t *buildingIds,*walkerIds; /* 0x00B4E6FC, 0x00B350DC */
    const int32_t *imageIds; /* 0x00B7482C */
    const int32_t *baseImageA,*baseImageB,*upgradeImage; /* 0x00F56D8C, 0x00F56D84, 0x00F56DAC */
    const int32_t *sampleCount,*sampleOffsets; /* 0x005CFCE0, 0x005CFE10 */
    uint16_t *tint; /* 0x0070E120; aliases draw->tint */
    const UpperSpriteDrawContext *upper;
} TempleUpgradePreviewLive;
void TempleUpgradeDrawPreviewLive(const TempleUpgradePreviewLive *,int32_t tool); /* 004C2F50 */
