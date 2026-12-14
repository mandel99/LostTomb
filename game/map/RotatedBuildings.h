#pragma once

#include "map/WaterBuildingImages.h"
#include "map/VenueTiles.h"
#include "scenario/SavedGameInitialize.h"

typedef struct BuildingImageProperty {
    uint8_t native00[8];
    int32_t imageGroup;
    uint8_t native0c[8];
} BuildingImageProperty;

typedef struct BuildingImageBinding {
    void *userData;
    void (*draw)(void *userData,int32_t building);
} BuildingImageBinding;

enum RotatedMonument {
    /* Native kinds225/227/228/230 use receivers006FD5D8/006FD368/
     * 006DE548/006DE650 respectively; the shared4017A0 method alone does
     * not distinguish Caesareum from Abu Simbel. */
    RotatedLibrary, RotatedCaesareum,
    RotatedLighthouse, RotatedAbuSimbel,
    RotatedSmallTomb, RotatedMediumTomb,
    RotatedLargeTomb, RotatedGrandTomb,
    RotatedMonumentCount
};

typedef struct RotatedBuildingOperations {
    void *userData;
    BuildingImageBinding monument[RotatedMonumentCount];
    void (*gatehouse)(void *,int32_t building); /* 004BFB30 */
    void (*templeComplex)(void *,int32_t building,int32_t imageOffset); /* 004C0D50 */
    void (*sunTemple)(void *,int32_t building); /* 00541920 */
    void (*mausoleum)(void *,int32_t building); /* 004DFD90 */
    void (*bandstandAdjacent)(void *,int32_t building,int32_t x,int32_t y); /* 00440540 */
    void (*pyramid)(void *,int32_t building); /* 004EE4A0 */
    /* NULL retains the common userData for existing operation providers. */
    void *gatehouseUserData, *templeComplexUserData, *sunTempleUserData;
    void *mausoleumUserData;
    void *bandstandUserData, *pyramidUserData;
} RotatedBuildingOperations;

typedef struct RotatedBuildingContext {
    MapSurfaceContext *surface;
    BuildingFootprintMap *waterFootprint;
    WaterLiftImageState *waterLift;
    VenueTileContext *venue;
    const BuildingImageProperty *properties; /* 0x005D06DC */
    const int32_t *highestId;      /* 0x0078D790 */
    const int32_t *pyramidStyle,*pyramidPartCounts,*mastabaPartCounts;
    const RotatedBuildingOperations *operations;
} RotatedBuildingContext;

void PyramidsUpdateAllImages(RotatedBuildingContext *c); /* 004EE560 */
void MapRefreshRotatedBuildingImages(RotatedBuildingContext *c); /* 0046D840 */
void SavedGameBindRotatedBuildingsStep(
    SavedGameInitializeOperations *ops,RotatedBuildingContext *c);
