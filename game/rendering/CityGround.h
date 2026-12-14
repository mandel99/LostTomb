#pragma once
#include "rendering/CityRender.h"
#include "runtime/CitySound.h"

/* Native scan prefix70E440..70E490. Projection cells are a separate buffer. */
typedef struct CityGroundScan {
    uint32_t tileY[4], tileX[4]; /* multiples4,3,2,1 */
    uint32_t visibleRows, visibleColumns, reserved[3];
    uint32_t cameraRow, cameraColumn, row, column, gridOrigin;
    uint32_t tile, startY, startX;
} CityGroundScan;

typedef struct CityGroundOperations {
    void *userData;
    void (*drawImage)(void *,int32_t image,int32_t x,int32_t y); /*0053E590 */
    void (*drawTop)(void *,int32_t image,int32_t x,int32_t y); /*0053F250 */
    void (*drawDesirabilityOverlay)(void *,int32_t x,int32_t y,uint32_t mode); /*00433760 */
    void (*drawFertilityOverlay)(void *,int32_t x,int32_t y); /*00434E10 */
    void (*drawResourceOverlay)(void *,int32_t x,int32_t y,uint32_t a,uint32_t b); /*00434AA0 */
    void (*drawWaterOverlay)(void *,int32_t x,int32_t y); /*00431CE0 */
    void (*drawIrrigationOverlay)(void *,int32_t x,int32_t y); /*00432620 */
    void (*drawBuildingOverlay)(void *,int32_t building,int32_t x,int32_t y,uint32_t mode); /*00432D30 */
    void *imageUserData; /* NULL uses userData for the image callback. */
    void *topUserData; /* NULL uses userData for the top callback. */
} CityGroundOperations;

/* The projected cells of one row, and the way back to the row above. */
enum { CityCellsPerRow = 231, CityCellAboveLeft = CityCellsPerRow + 1 };

typedef struct CityGroundContext {
    CityGroundScan *scan; /* 0x0070E440 */
    const uint32_t *cells; /* 0x0070E494, 457*231 entries */
    const int16_t *buildingIds; /* 0x00B4E6FC */
    const int16_t *walkerIds; /* 0x00B350DC */
    uint32_t *images; /* 0x00B7482C */
    const uint32_t *terrain; /* 0x00AF598C */
    const uint8_t *footprints; /* 0x00B285CC */
    const uint8_t *propertyFlags; /* 0x00B67D1C */
    BuildingRecord *buildings; /* 0x007999D8 */
    const WalkerRecord *walkers; /* 0x00BCD5F8 */
    uint32_t *currentImage; /* 0x00D3B5C0 */
    uint32_t *ambientScores; /* 0x00F55B50, 12 entries */
    uint32_t *ambientTotal; /* 0x00F55B84 */
    uint16_t *tint; /* 0x0070E120 */
    const uint32_t *markedTile; /* 0x006059D0 */
    const uint32_t *advanceAnimation; /* 0x0070E3C4 */
    const uint32_t *debugInvalid; /* 0x00E38E54 */
    const uint32_t *overlay; /* 0x00E94E0C */
    uint32_t *markedX; /* 0x0070E3EC */
    uint32_t *markedY; /* 0x0070E3E8 */
    const uint8_t *alternateOverlay; /* 0x006DE515 */
    const uint32_t *waterImage; /* 0x00F56BD4 */
    const uint32_t *waterVariantA; /* 0x00F56D24 */
    const uint32_t *waterVariantB; /* 0x00F57224 */
    const uint32_t *clearedImage; /* 0x00F56BDC */
    const uint32_t *royalTombImage; /* 0x00F572EC */
    const int32_t *sweepCountdown; /* 0x0078D7B0 */
    const int32_t *sweepStart; /* 0x0078D7AC */
    const int32_t *buildingSoundIds; /* 0x0057C780 */
    const int32_t *soundSuppressed; /* 0x00EA5EA4, current player record */
    CitySoundViewRecord *soundViews; /* 0x00702900 */
    const CityGroundOperations *operations;
} CityGroundContext;

void CityDrawGround(CityGroundContext *c); /*00430EF0 */
void CityDrawOverlayGround(CityGroundContext *c); /*004316F0 */
void CityRenderBindGround(CityRenderOperations *operations,
    CityGroundContext *ground);
