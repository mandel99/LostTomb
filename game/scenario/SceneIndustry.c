#include "scenario/SceneIndustry.h"

_Static_assert(offsetof(BuildingTypeRecord, farmProgress) == 0x54 &&
    sizeof(BuildingTypeRecord) == 0x108, "native farm progress WORD");

/* Native00489840: FLD exact10.0;__ftol gives10;IMUL AX,WORD[+54];store AX.
 * Reuse SaveMethods C integer multiply, retaining exactly the low16 bits. */
void GameFileUpgradeFarmProgress(
    BuildingTypeRecord buildings[BuildingRecordCount])
{
    for (int32_t id = 1; id < BuildingRecordCount; ++id)
        if ((uint8_t)BuildingIsFarm(buildings, id) != 0)
            buildings[id].farmProgress = (int16_t)(uint16_t)
                ((int32_t)buildings[id].farmProgress * 10);
}

/* The natives 0x00487F80/0x00488030 return AL; their callers test AL. */
#define TYPE_IN_CASES(name, cases) \
uint8_t name(int32_t type) { switch (type) { cases return 1; default: return 0; } }
TYPE_IN_CASES(BuildingTypeIs00487f80Group,
    case 100: case 101: case 102: case 103: case 104: case 105: case 196: case 224:)

uint8_t BuildingIsFarm(
    const BuildingTypeRecord *buildings, int32_t buildingId)
{
    return BuildingTypeIs00487f80Group(
        buildings[buildingId].buildingType);
}
