#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "rendering/OverlayColumnDraw.h"
#include "building/BuildingRecord.h"

enum OverlayColumnStyle {
    OverlayColumnService = 0,
    OverlayColumnRisk = 1,
    OverlayColumnWater = 2
};

enum HouseEducation {
    HouseEducationNone = 0,
    HouseEducationSchoolOrLibrary = 1,
    HouseEducationSchoolAndLibrary = 2,
    HouseEducationHigher = 3
};

typedef struct TileOffset {
    int32_t x;
    int32_t y;
} TileOffset;

typedef struct OverlayBuilding {
    int32_t previousPartBuildingId;
    int32_t type;
    int32_t tileX;
    int32_t tileY;
    uint8_t houseSize;
    uint8_t templeOrientation;
    int16_t fireRisk;
    int16_t damageRisk;
    int32_t plagueRisk;
    int32_t malariaRisk;
    int32_t crimeRisk;
    int8_t entertainment;
    int8_t education;
    uint8_t jugglerAccess;
    uint8_t musicianAccess;
    uint8_t dancerAccess;
    uint8_t senetAccess;
    uint8_t zooAccess;
    uint8_t waterAccess;
    uint8_t schoolAccess;
    uint8_t libraryAccess;
    uint8_t dentistAccess;
    uint8_t physicianAccess;
    uint8_t apothecaryAccess;
    uint8_t mortuaryAccess;
    uint8_t courthouseAccess;
    int32_t housesCovered;
    uint8_t numGods;
    int32_t taxCoverage;
} OverlayBuilding;

/* The building columns of the overlay top pass 0x00439F10 over the native
   building records (0x007999D8, 0x108 bytes). Every column but fire and damage
   first stores the tile's image in 0x00D3B5C0. */
typedef struct OverlayColumnContext {
    const OverlayColumnDrawContext *column; /* 0x004361A0 */
    const BuildingRecord *buildings;            /* 0x007999D8 */
    const uint32_t *images;              /* 0x00B7482C */
    const uint8_t *edges;                /* 0x00B67D1C */
    const uint32_t *tile;                /* 0x0070E488 */
    int32_t *activeImage;               /* 0x00D3B5C0 */
    const int32_t *orientation;          /* 0x00BCA2E0 */
    const int32_t (*partOffsets)[2];    /* 0x005D1FF8 */
    const uint8_t *houseFoodTypes;     /* 0x0070CDF4 DWORD, stride 0x58 by house level */
    const int32_t *coinImageBase;      /* 0x00F56A34 */
    void *userData;
    uint8_t (*isFarm)(void *userData, int32_t building);              /* 0x00488030 AL */
    void (*tileToPixel)(void *userData, int32_t x, int32_t y,
        int32_t *pixelX, int32_t *pixelY);                             /* 0x004F0BA0 */
    uint32_t (*canProduce)(void *userData, int32_t resource);         /* 0x00443B90 */
    uint32_t (*canImportPotentially)(void *userData, int32_t resource); /* 0x004439C0 */
    int32_t (*houseTaxIncome)(void *userData, int32_t building);     /* 0x0046F1C0 */
    void (*statusTop)(void *userData, int32_t building, int32_t x, int32_t y);   /* 0x00435E70 */
    void (*houseStatus)(void *userData, int32_t building, int32_t x, int32_t y); /* 0x004360A0 */
} OverlayColumnContext;

typedef void (*OverlayColumnFunction)(const OverlayColumnContext *,
    int32_t building, int32_t x, int32_t y);
/* Complete C translations of Pharaoh.exe entries. */
void OverlayDrawFireColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435290 */
void OverlayDrawDamageColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x004353A0 */
void OverlayDrawMalariaColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x004354B0 */
void OverlayDrawDiseaseColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435510 */
void OverlayDrawCrimeColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435570 */
void OverlayDrawEntertainmentColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x004355D0 */
void OverlayDrawEducationColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435630 */
void OverlayDrawBoothColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x004356A0 */
void OverlayDrawBandstandColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435700 */
void OverlayDrawPavilionColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435760 */
void OverlayDrawSenetColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x004357C0 */
void OverlayDrawZooColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435820 */
void OverlayDrawBazaarAccessColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435880 */
void OverlayDrawWaterColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435A10 */
void OverlayDrawReligionColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435A70 */
void OverlayDrawSchoolColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435AC0 */
void OverlayDrawLibraryColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435B20 */
void OverlayDrawDentistColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435B80 */
void OverlayDrawPhysicianColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435BE0 */
void OverlayDrawApothecaryColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435C40 */
void OverlayDrawMortuaryColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435CA0 */
void OverlayDrawCourthouseColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435D00 */
void OverlayDrawTaxIncomeColumn(const OverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435D60 */
void OverlayDrawTaxCoins(const OverlayColumnContext *, int32_t value, int32_t x, int32_t y); /* 0x00435DE0 */
/* The column switch of 0x00439F10 (0x0043A64D): the overlay's column, if any. */
void OverlayDrawBuildingColumn(const OverlayColumnContext *, uint32_t overlay,
    int32_t building, int32_t x, int32_t y);
