#pragma once

#include <stdint.h>

#include "building/TypeQueries.h"

int32_t CityHealthFindPlagueHouse(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t highestId);
void CityHealthChange(int32_t *health, int32_t amount);

typedef struct DiseaseUpdateContext {
    BuildingTypeRecord *buildings;                    /* 0x007999D8 */
    const int16_t *buildingGrid;                            /* 0x00B4E6FC */
    const int32_t *highestBuildingId;                      /* 0x0078D790 */
    const int32_t *mapWidth, *mapHeight, *mapOrigin;      /* 0x00BCA2D0/D4/D8 */
    const uint8_t *currentMonth;                            /* 0x0078D7C0 */
    int32_t *scanX, *scanY, *scanTile;                    /* 0x00D3B4E4/E0, 0x00BC9768 */
    int32_t *plagueHouse, *malariaHouse, *diseaseHouse;   /* 0x0070E12C/28/24 */
    int32_t *plaguePending, *malariaPending, *diseasePending; /* 0x0070E138/34/30 */
    int32_t *messagePopup;                                  /* 0x00E950DC */
    void (*infectHouse)(void *userData, int32_t buildingId);  /* 0x0042FB30 */
    const int32_t *cityHealth;          /* 0x00EA1888: health rating, player stride 0x49D8 */
    const uint32_t *currentPlayer;      /* 0x00EAAC28 */
    void (*publishMessage)(void *userData, int32_t messageId,
        int32_t buildingType, int32_t gridOffset, int32_t zeroA, int32_t zeroB); /* 0x004E0CF0 */
    void *userData;
} DiseaseUpdateContext;

void CityHealthPlagueSpread(DiseaseUpdateContext *context,
    int32_t x, int32_t y);
void HouseSpreadMalaria(DiseaseUpdateContext *context,
    int32_t buildingId);
void CityHealthSpreadPlague(DiseaseUpdateContext *context,
    int32_t buildingId);
void CityHealthDecreasePlagueDistance(DiseaseUpdateContext *context);
void CityHealthPostDiseaseMessages(DiseaseUpdateContext *context);
