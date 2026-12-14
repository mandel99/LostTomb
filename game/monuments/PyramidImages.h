#pragma once

#include "map/RotatedBuildings.h"
#include "monuments/Stages.h"

typedef struct PyramidImageShape { int32_t shape; uint32_t native04; }
    PyramidImageShape;
typedef struct PyramidWorkerOffset { uint16_t x; int32_t y; }
    PyramidWorkerOffset;
typedef struct PyramidWorkerPoint { uint16_t x, y; }
    PyramidWorkerPoint;
typedef struct PyramidImageData {
    PyramidImageShape regular[5][144], mastaba[3][36];
    uint8_t roofLayers[30];
    PyramidWorkerOffset worker[9][6];
    PyramidWorkerPoint workerStyle3[9][6], workerBase[9];
    uint32_t corners[4][4], quad[4];
} PyramidImageData;

typedef struct PyramidCoordinateTableStorage {
    MonumentCoordinateTables tables;
    int32_t styleOneHeights[30];
    int32_t regularOffsets[9*6*2];
    int32_t styleThreeOffsets[9*6*4];
    int32_t mainPartOffsets[9*2];
} PyramidCoordinateTableStorage;

extern const PyramidImageData pyramidImageInitialData;
extern const PyramidSpecialStageTable pyramidRegularSpecial[5];
extern const PyramidSpecialStageTable pyramidMastabaSpecial[3];
extern const int32_t pyramidComplexTempleOffsets[5];
void PyramidCoordinateTablesInit(
    PyramidCoordinateTableStorage *storage,
    const PyramidImageData *data);

typedef struct PyramidImageContext {
    MapSurfaceContext *surface;
    const PyramidImageData *data; /* initial data or live owned copy */
    const uint32_t *regularCounts; /* 0x0056F7D8 */
    const uint32_t *mastabaCounts; /* 0x0056F7EC */
} PyramidImageContext;

void PyramidUpdatePieceImage(PyramidImageContext *context,
    int32_t building,int32_t rotation,int32_t kind); /* 004EDF50 */
void PyramidUpdateFinishedPiece(PyramidImageContext *context,
    int32_t building,int32_t rotation,int32_t kind); /* 004F4160 */
void PyramidRefreshPartImages(PyramidImageContext *context,
    int32_t root); /* 004EE4A0 */
void RotatedBindPyramidImage(RotatedBuildingOperations *ops,
    PyramidImageContext *context);
