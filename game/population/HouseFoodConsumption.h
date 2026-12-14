#pragma once

#include <stdint.h>
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"

typedef struct HouseFoodOperations {
    void *userData;
    void (*rebuildFood)(void *, uint32_t player);              /* 0x0045D630 */
    int32_t (*consumptionRate)(void *, uint32_t player);       /* 0x004C5340 */
} HouseFoodOperations;

typedef struct HouseFoodContext {
    BuildingRecord *buildings;                  /* 0x007999D8, stride 0x108 */
    const int32_t *highestBuilding;     /* 0x0078D790 */
    CityRecord *players;                    /* 0x00EA1870 */
    const uint32_t *currentPlayer;      /* 0x00EAAC28 */
    const uint8_t *houseFoodTypes;     /* 0x0070CDF4, DWORD per house model, stride 0x58 */
    const uint32_t *editorActive;       /* 0x00784BBC */
    const int32_t *foodCount;           /* 0x00F53DD8 */
    const int32_t *foodResources;       /* 0x00F53DDC */
} HouseFoodContext;

/* Complete typed C translation of Pharaoh.exe 0x0045E420: houses eat their
   population's share (consumption rate percent, split over the model's food
   types) from each available food in the granary food list; the eaten food
   type count goes to BYTE +0x7F and the city maximum to +0x2974. The total
   becomes +0x45DC and +0x45E4 rolls into +0x45E0. In the editor houses are
   simply fed. */
void HouseFoodConsumption(const HouseFoodContext *c,
    const HouseFoodOperations *o);
