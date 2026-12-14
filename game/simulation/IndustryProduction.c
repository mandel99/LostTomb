#include "simulation/IndustryProduction.h"

/* Complete C translation of Pharaoh.exe 0x00455BF0. */
int32_t IndustryHasProducedResource(
    const BuildingTypeRecord *buildings, int32_t buildingId)
{
    const BuildingTypeRecord *building = &buildings[buildingId];
    int32_t requiredProgress = IndustryProgressPerInput;
    if (building->subtype != IndustryInputNone)
        requiredProgress += IndustryProgressPerInput;
    return building->farmProgress >= requiredProgress;
}

/* Complete C translation of Pharaoh.exe 0x00455C30. The first input stock is
 * the WORD +0x3C; the second input is the stock +0xCC of resource +0xCE. */
void IndustryStartNewProduction(
    BuildingTypeRecord *buildings, int32_t buildingId)
{
    BuildingTypeRecord *building = &buildings[buildingId];
    building->farmProgress = 0;
    if (building->subtype != IndustryInputNone &&
        building->loadsStoredRender != 0) {
        building->loadsStoredRender = (int16_t)(building->loadsStoredRender -
            IndustryInputLoad);
    }
    if (building->secondaryResourceModel != IndustryInputNone &&
        building->secondaryInputStock != 0) {
        int32_t load = building->buildingType == IndustryTypeBrickworks ?
            IndustryStrawLoad : IndustryInputLoad;
        building->secondaryInputStock =
            (int16_t)(building->secondaryInputStock - load);
    }
}

/* Complete C translation of Pharaoh.exe 0x0047C260. */
void NativeCropsAdvance(BuildingTypeRecord *buildings,
    int32_t buildingId, int32_t *imageGrid, int32_t cropImageBase)
{
    BuildingTypeRecord *building = &buildings[buildingId];
    building->farmProgress = (int16_t)((uint16_t)building->farmProgress + 1u);
    if (building->farmProgress >= 5) building->farmProgress = 0;
    imageGrid[building->gridOffset] = cropImageBase + building->farmProgress;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00488630. */
void IndustryUpdateMonthSchedule(uint8_t schedule[10],
    const int32_t months[10][4], uint32_t currentMonth,
    uint32_t alternateMode)
{
    int32_t previous;
    uint32_t row = 0;
    if (alternateMode != 0) return;
    previous = (int32_t)(currentMonth - 1u) % 11;
    while (row < 10u) {
        uint32_t column = 0;
        while (column < 4u) {
            const int32_t month = months[row][column];
            if (month == previous && schedule[row] != 0) {
                schedule[row] = 0;
                row = 0;
            } else {
                if (month == -1) break;
                if (month == (int32_t)currentMonth) {
                    schedule[row] = 1;
                    break;
                }
            }
            ++column;
        }
        ++row;
    }
}
