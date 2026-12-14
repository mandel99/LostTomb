#include "core/StaticObjects.h"

#include "military/LegionOrders.h"
#include "scenario/PlayerRecord.h"
#include "commerce/EmpireQueries.h"

#include <stddef.h>
#include <string.h>
#include "military/FormationIds.h"

#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(ScreenFade, width) == 0x08 &&
    offsetof(ScreenFade, pixelFormat) == 0x10 &&
    offsetof(ScreenFade, mode) == 0x14 &&
    offsetof(ScreenFade, jitter) == 0x18 &&
    offsetof(ScreenFade, frontSurface) == 0x1c &&
    offsetof(ScreenFade, backSurface) == 0x20 &&
    offsetof(ScreenFade, pixels) == 0x24,
    "native fade initialization offsets");
_Static_assert(offsetof(EmpireRoute, pathLength) == 0x134 &&
    offsetof(EmpireRoute, pathCapacity) == 0x138 &&
    offsetof(EmpireRoute, firstObject) == 0x13c &&
    offsetof(EmpireRoute, pointCount) == 0x141 &&
    offsetof(EmpireRoute, inUse) == 0x142,
    "native route constructor offsets");
#endif

void EmpireRouteConstruct(EmpireRoute *route)
{
    route->pathLength = 0;
    route->path = NULL;
    route->pointCount = 0;
    route->pathCapacity = 0;
    route->inUse = 0;
    route->step = 5;
    route->firstObject = -1;
    route->lastObject = -1;
    route->kind = EmpireRouteLand;
}

void ScreenFadeInitialize(ScreenFade *fade)
{
    fade->pixelFormat = ScreenFadeFormatUnsupported;
    fade->steps = 0;
    /* Native 00413E91/00413E96: the back, then the front surface. */
    fade->backSurface = NULL;
    fade->frontSurface = NULL;
    fade->pixels[1] = NULL;
    fade->pixels[0] = NULL;
}

/* Complete C translation of Pharaoh.exe 0x00401D30. The sole native caller
 * passes two arguments; the body is exactly RET 8 and has no side effects. */
void NativeNoop00401d30(void *unusedFirst, void *unusedSecond)
{
    (void)unusedFirst;
    (void)unusedSecond;
}

/* Complete C translation of Pharaoh.exe 0x0041DF60. */
void NativeStatePairReset0041df60(
    uint32_t *first, uint32_t *second)
{
    *first = 0;
    *second = 0;
}

/* Complete C translation of Pharaoh.exe 0x00433C80. */
uint32_t NativeReturnOne00433c80(void)
{
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x00452150. */
void NativeFlagReset00452150(uint32_t *flag)
{
    *flag = 0;
}

/* Complete C translation of Pharaoh.exe 0x00477F60. */
uint8_t NativeReturnZeroByte00477f60(void)
{
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x0047D350. */
uint32_t NativeReturnZero0047d350(void)
{
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00489500. */
void NativeNoop00489500(void)
{
}

/* Complete C translation of Pharaoh.exe 0x004E7E10. */
void NativeFlagZero004e7e10(uint32_t *flag)
{
    *flag = 0;
}

/* Complete C translation of Pharaoh.exe 0x004E7E20. */
void NativeFlagFromByte004e7e20(
    uint32_t *flag, uint8_t enabled)
{
    *flag = enabled != 0;
}

/* Complete C translation of Pharaoh.exe 0x00404330. */
void NativeFillOnes00404330(uint32_t values[1140])
{
    int32_t index;
    for (index = 0; index < 1140; ++index) values[index] = 1;
}

/* Complete C translations of Pharaoh.exe 0x004D3F40 and 0x004D1840. */
void NativeRecord90ClearByte004d3f40(
    NativeRecord90 records[49], int32_t byteOffset)
{
    int32_t index;
    for (index = 0; index < 49; ++index)
        records[index].bytes[byteOffset] = 0;
}

void NativeRecord90SetWordMinusOne004d1840(
    NativeRecord90 records[49], int32_t wordOffset)
{
    int32_t index;
    for (index = 0; index < 49; ++index)
        *(int16_t *)(records[index].bytes + wordOffset) = -1;
}

/* Complete C translation of Pharaoh.exe 0x004D1860. */
void NativeRecord30SetThreeWordsMinusOne004d1860(
    NativeRecord30 records[1000], int32_t wordOffset)
{
    int32_t index;
    for (index = 0; index < 1000; ++index) {
        int16_t *words = (int16_t *)(records[index].bytes + wordOffset);
        words[-1] = -1;
        words[0] = -1;
        words[1] = -1;
    }
}

/* Complete C translation of Pharaoh.exe 0x004D4080. */
void NativeBuildingFieldClear004d4080(
    uint8_t *records, int32_t count, int32_t stride, int32_t byteOffset)
{
    int32_t index;
    for (index = 0; index < count; ++index)
        records[index * stride + byteOffset] = 0;
}

/* Complete C translation of Pharaoh.exe 0x004D40A0. */
void NativeTwoWordsClear004d40a0(uint8_t *players)
{
    for (int32_t player = 0; player < 2; ++player) {
        ScenarioPlayerRuntime *const record =
            (ScenarioPlayerRuntime *)(void *)players + player;
        record->festivalSquareShows = 0;
        record->festivalSquareNoShows = 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004E1850. */
void NativePositiveCountersDecrement004e1850(
    int32_t counters[20])
{
    int32_t index;
    for (index = 0; index < 20; ++index)
        if (counters[index] > 0) --counters[index];
}

/* Complete C translation of Pharaoh.exe 0x0046A260. */
void NativeShipRecordsReset0046a260(
    ShipPlayerResetRecord records[10])
{
    int32_t index;
    for (index = 0; index < 10; ++index) {
        records[index].enabled = 0;
        records[index].value = 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004DE140. */
void NativePairsSetMinusOne004de140(int32_t pairs[4][2])
{
    int32_t index;
    for (index = 0; index < 4; ++index) {
        pairs[index][0] = -1;
        pairs[index][1] = -1;
    }
}

/* Complete C translation of Pharaoh.exe 0x00517A20. */
void NativeDwordsSetMinusOne00517a20(int32_t values[12996])
{
    int32_t index;
    for (index = 0; index < 12996; ++index) values[index] = -1;
}

/* Complete C translation of Pharaoh.exe 0x0053B670. */
void NativeAmbientScoresClear0053b670(
    uint32_t scores[12], uint32_t *active)
{
    int32_t index;
    for (index = 0; index < 12; ++index) scores[index] = 0;
    *active = 0;
}

/* Complete C translation of Pharaoh.exe 0x005013A0. */
uint32_t NativeTypeIsSupported005013a0(uint32_t type)
{
    switch (type) {
    case 1: case 2: case 3: case 4: case 5: case 6:
    case 7: case 8: case 13: case 15: case 17: case 19:
        return 1;
    default:
        return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004EA740. */
void NativeActiveCounterDecrement004ea740(
    int32_t active, int32_t *counter)
{
    if (active != 0) *counter = (int32_t)((uint32_t)*counter - UINT32_C(1));
}

/* Complete C translation of Pharaoh.exe 0x0041D6F0. */
void NativeServiceRecordsDecay0041d6f0(int32_t records[69][32])
{
    int32_t record, field;
    for (record = 0; record < 69; ++record) {
        for (field = 2; field <= 6; ++field) records[record][field] = 0;
        records[record][0] /= 2;
    }
}

/* Complete C translations of Pharaoh.exe 0x004B7590 and 0x004B78F0. */
int32_t NativeRecord90HasReady004b7590(
    const uint8_t *records, int32_t count)
{
    const NativeLegionRecord *legion = (const NativeLegionRecord *)(const void *)records;
    int32_t index;
    for (index = 0; index < count; ++index, ++legion)
        if (legion->state == FormationStateInUse && legion->kind != 0 && legion->recruitType > 0) return 1;
    return 0;
}

int32_t NativeRecord90ActiveCount004b78f0(
    const uint8_t *records, int32_t count)
{
    const NativeLegionRecord *legion = (const NativeLegionRecord *)(const void *)records;
    int32_t index, result = 0;
    for (index = 0; index < count; ++index, ++legion)
        if (legion->state == FormationStateInUse && legion->kind != 0) ++result;
    return result;
}

/* Complete C translation of Pharaoh.exe 0x004B78B0. */
int32_t NativeRecord90NthActive004b78b0(
    const uint8_t *records, int32_t count, int32_t ordinal)
{
    int32_t index, found = 1;
    for (index = 1; index < count; ++index) {
        const NativeLegionRecord *record =
            (const NativeLegionRecord *)(const void *)records + index;
        if (record->state == FormationStateInUse && record->kind != 0) {
            if (found == ordinal) return index;
            ++found;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x0040F250. */
void NativeTablesClear0040f250(
    uint32_t first[51], uint8_t second[51])
{
    int32_t index;
    for (index = 0; index < 51; ++index) first[index] = 0;
    for (index = 0; index < 51; ++index) second[index] = 0;
}

/* Complete C translation of Pharaoh.exe 0x004D1880: the save upgrade that
   moves the first seven granary food totals to their current place. */
void NativePlayerCopySevenDwords004d1880(
    ScenarioPlayerRuntime *players, int32_t count)
{
    int32_t player, index;
    for (player = 0; player < count; ++player) {
        ScenarioPlayerRuntime *p = &players[player];
        for (index = 0; index < 7; ++index)
            p->granaryFoodTotals[index] = p->legacyGranaryFoodTotals[index];
    }
}

/* Complete C translation of Pharaoh.exe 0x004D1A70: the save upgrade that
   widens the twenty WORD workshop entries and clears the twenty new ones. */
void NativePlayerExpandWordTables004d1a70(ScenarioPlayerRuntime *players)
{
    enum { LegacyWorkshopEntries = 20 };
    int32_t player, index;
    for (player = 0; player < 2; ++player) {
        ScenarioPlayerRuntime *p = &players[player];
        for (index = 0; index < LegacyWorkshopEntries; ++index) {
            p->workshopStock[index] = p->legacyWorkshopStock[index];
            p->workshopSpace[index] = p->legacyWorkshopSpace[index];
        }
        for (index = 0; index < LegacyWorkshopEntries; ++index) {
            p->workshopStock[LegacyWorkshopEntries + index] = 0;
            p->workshopSpace[LegacyWorkshopEntries + index] = 0;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004D4040: the save upgrade that
   forgets which foods and resources the current player has seen. */
void NativeCurrentPlayerBlockClear004d4040(ScenarioPlayerRuntime *player)
{
    memset(player->foodKnown, 0, sizeof player->foodKnown);
    memset(player->resourceKnown, 0, sizeof player->resourceKnown);
}

_Static_assert(offsetof(ScenarioPlayerRuntime, housesMissingMoreEntertainment) == 0x430c &&
    offsetof(ScenarioPlayerRuntime, housesMissingEntertainment) == 0x4388 &&
    offsetof(ScenarioPlayerRuntime, housesMissingMoreEducation) == 0x4310 &&
    offsetof(ScenarioPlayerRuntime, housesMissingEducation) == 0x4314 &&
    offsetof(ScenarioPlayerRuntime, housesMissingReligion) == 0x4350 &&
    offsetof(ScenarioPlayerRuntime, housesMissingThirdReligion) == 0x4358 &&
    offsetof(ScenarioPlayerRuntime, housesMissingDentist) == 0x4324 &&
    offsetof(ScenarioPlayerRuntime, housesMissingCourthouse) == 0x4328 &&
    offsetof(ScenarioPlayerRuntime, housesMissingHealth) == 0x433c &&
    offsetof(ScenarioPlayerRuntime, housesRequiringSchool) == 0x4318 &&
    offsetof(ScenarioPlayerRuntime, housesRequiringLibrary) == 0x431c &&
    offsetof(ScenarioPlayerRuntime, housesRequiringDentist) == 0x4344 &&
    offsetof(ScenarioPlayerRuntime, housesRequiringCourthouse) == 0x4348 &&
    offsetof(ScenarioPlayerRuntime, housesRequiringHealth) == 0x434c &&
    offsetof(ScenarioPlayerRuntime, housesRequiringReligion) == 0x435c &&
    offsetof(ScenarioPlayerRuntime, foodKnown) == 0x298c &&
    offsetof(ScenarioPlayerRuntime, resourceKnown) == 0x2995 &&
    offsetof(ScenarioPlayerRuntime, granaryFoodTotals) == 0x483c,
    "house demand counters keep the native offsets");

/* Complete C translation of Pharaoh.exe 0x00454D70, in the native store order. */
void CityHousesResetDemands(ScenarioPlayerRuntime *player)
{
    int32_t i;
    for (i = 0; i < 4; ++i) player->unusedDemandCounters[i][0] = 0;
    player->housesMissingWater = 0;
    player->housesMissingWell = 0;
    player->housesMissingMoreEntertainment = 0;
    player->housesMissingEntertainment = 0;
    player->housesMissingMoreEducation = 0;
    player->housesMissingEducation = 0;
    player->housesMissingReligion = 0;
    player->housesMissingSecondReligion = 0;
    player->housesMissingThirdReligion = 0;
    player->unusedHouseDemand = 0;
    player->housesMissingDentist = 0;
    player->housesMissingCourthouse = 0;
    player->housesMissingHealth = 0;
    player->housesMissingMoreHealth = 0;
    player->housesMissingFood = 0;
    player->housesRequiringSchool = 0;
    player->housesRequiringLibrary = 0;
    player->housesRequiringDentist = 0;
    player->housesRequiringCourthouse = 0;
    player->housesRequiringHealth = 0;
    player->housesRequiringReligion = 0;
    player->housesMissingAnyCourthouse = 0;
    player->housesRequiringMoreCourthouse = 0;
}

/* Complete C translation of Pharaoh.exe 0x00405170. */
int32_t SubmenuItemCount(const int32_t rows[][30], int32_t row)
{
    int32_t index;
    for (index = 0; index < 30; ++index)
        if (rows[row][index] < 1) return index;
    return 30;
}

/* Complete C translation of Pharaoh.exe 0x004F5020. */
int32_t NativeThreeNonzeroCount004f5020(
    const int32_t values[3])
{
    int32_t index, count = 0;
    for (index = 0; index < 3; ++index) if (values[index] != 0) ++count;
    return count;
}

/* Complete full-width translation of Pharaoh.exe 0x004C5190. */
uint32_t NativePlayerMilestoneCode004c5190(
    int16_t first, int16_t second, int16_t third)
{
    uint32_t result = first > 0;
    if (second > 0) result -= 2u;
    if (third > 0) result -= 1u;
    return result;
}

/* Complete C translation of Pharaoh.exe 0x004C5240. */
int32_t GodsRaAdjustValue(int32_t value,
    int16_t first, int16_t second, int16_t third)
{
    const uint32_t rawCode =
        NativePlayerMilestoneCode004c5190(first, second, third);
    const int32_t code = (int32_t)rawCode;
    if (value == 0) return 0;
    if (code == 1) {
        if (value == 25) return 40;
        if (value == 15) return 25;
        return value < 15 ? 15 : value;
    }
    if (code > 1) {
        if (value == 25 || value == 15) return 40;
        return value < 15 ? 25 : value;
    }
    if (rawCode == UINT32_MAX) {
        if (value == 40) return 25;
        if (value == 25) return 15;
        if (value == 15) return 0;
        return value;
    }
    if (code >= -1) return value;
    if (value == 40) return 15;
    if (value == 25 || value == 15) return 0;
    return value;
}

/* Complete C translation of Pharaoh.exe 0x004B32A0. */
void NativeLargeTablesClear004b32a0(
    uint32_t first[125000], uint32_t second[500])
{
    int32_t index;
    for (index = 0; index < 125000; ++index) first[index] = 0;
    for (index = 0; index < 500; ++index) second[index] = 0;
}

/* Complete C translation of Pharaoh.exe 0x0046A080. */
void NativeTenDwordsClear0046a080(uint32_t values[10])
{
    int32_t index;
    for (index = 0; index < 10; ++index) values[index] = 0;
}

/* Complete C translation of Pharaoh.exe 0x004851B0. */
int32_t NativeUndoContains004851b0(
    int32_t id, int32_t undoReady, int32_t mode,
    int32_t count, const int16_t values[525])
{
    int32_t index;
    if (id <= 0 || undoReady != 1 || mode != 1 || count <= 0) return 0;
    for (index = 0; index < 525; ++index)
        if (values[index] == id) return 1;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00407340. */
int32_t NativeEmpireFreeSlot00407340(uint8_t *records)
{
    int32_t index;
    for (index = 1; index <= 19; ++index, records += 0x144) {
        if (records[0] < 2) records[1] = 0;
        if (records[1] == 0) return index;
    }
    return -1;
}

/* Complete C translation of Pharaoh.exe 0x00442500. */
void NativeEmpireHitIndexUpdate00442500(
    const uint8_t *inUse, int32_t stride, int32_t *index)
{
    *index = 0;
    while (*index < 200 && inUse[*index * stride] >= 2) ++*index;
    if (*index > 199) *index = 199;
}

/* Complete C translation of Pharaoh.exe 0x004D5EF0. */
int32_t NativeMetricSelect004d5ef0(
    int32_t key, const int32_t values[6])
{
    switch (key) {
    case 1: return values[0]; case 2: return values[1];
    case 3: return values[2]; case 4: return values[3];
    case 7: return values[4]; case 10: return values[5];
    default: return 10;
    }
}

/* Complete C translation of Pharaoh.exe 0x004EA880. */
int32_t NativeScenarioState004ea880(
    uint8_t firstFlag, uint8_t secondFlag,
    int32_t housingGoalEnabled, int32_t housingGoalValue)
{
    if (firstFlag == 0) {
        if (secondFlag == 0) return 1;
        if (housingGoalEnabled != 0 && housingGoalValue > 0) return 3;
    }
    return secondFlag == 0 ? 1 : 2;
}
