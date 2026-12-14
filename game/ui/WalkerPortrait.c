#include "ui/WalkerPortrait.h"
#include "walker/WalkerTypeIds.h"
#include "building/TypeQueries.h"
#include "walker/RecordQueries.h"

#include <stddef.h>

_Static_assert(sizeof(ClimatePreyRecord) == 0x30,
    "native climate prey record layout");

static int32_t PriestPortrait(const BuildingTypeRecord *buildings,
    int32_t buildingId, int32_t fallbackType,
    const WalkerPortraitImages *images)
{
    switch (BuildingGroupIndex(buildings, buildingId)) {
    case 1: return images->bigPeople3 + 3;
    case 2: return images->bigPeople3 + 2;
    case 3: return images->bigPeople3 + 4;
    case 4: return images->bigPeople3 + 1;
    default: return images->bigPeople + fallbackType;
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004FA8C0. */
int32_t BuildingInfoWalkerBigImage(
    const WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings,
    const ClimatePreyRecord climatePrey[3],
    const WalkerPortraitImages *images,
    const uint32_t *scenarioClimate, int32_t walkerId)
{
    const WalkerQueryRecord *const walker = &walkers[walkerId];
    const int32_t type = walker->type;

    switch (type) {
    case TombRobber: return images->bigPeople4 + 3;
    case Priest:
        return PriestPortrait(buildings, walker->buildingId, type, images);
    case Librarian: return images->bigPeople + 0x1d;
    case Hunter:
        switch (climatePrey[(uint8_t)*scenarioClimate].walkerType) {
        case 0x44: return images->bigPeople3;
        case 0x45: return images->bigPeople2;
        case 0x46: return images->bigPeople + type;
        default: return images->bigPeople;
        }
    case FestivalPriest: {
        const int32_t fallbackType = walker->countingAction00b;
        if (fallbackType != Priest)
            return images->bigPeople + fallbackType;
        return PriestPortrait(
            buildings, walker->buildingId, fallbackType, images);
    }
    case Asp: return images->bigPeople4 + 4;
    case Lion: return images->bigPeople4 + 5;
    case Scorpion: return images->bigPeople4 + 2;
    case Zookeeper: return images->bigPeople4;
    case Frog: return images->bigPeople4 + 6;
    case Locust: return images->bigPeople4 + 7;
    case TombArtisan: return images->bigPeople4 + 1;
    case Mummy: return images->bigPeople4 + 8;
    default: return images->bigPeople + type;
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004FBF00. */
void BuildingInfoDrawResourceIcon(
    int32_t resourceIndex, int32_t x, int32_t y,
    int32_t resourceSpriteBase, int32_t *textWidth,
    BuildingInfoDrawSprite drawSprite, void *userData)
{
    const int32_t savedTextWidth = *textWidth;
    drawSprite(userData, resourceSpriteBase + resourceIndex, x, y);
    *textWidth = savedTextWidth;
}

static int32_t CarriedGoodResource(int32_t inventorySlot)
{
    switch (inventorySlot) {
    case 0: return 1;
    case 1: return 2;
    case 2: return 3;
    case 3: return 4;
    case 4: return 5;
    case 5: return 6;
    case 6: return 7;
    case 7: return 8;
    case 8: return 15;
    case 9: return 13;
    case 10: return 17;
    case 11: return 19;
    default: return -1;
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004FBF30. */
void BuildingInfoDrawCarriedGoods(
    const WalkerQueryRecord *walkers, int32_t walkerId,
    int32_t x, int32_t y, int32_t resourceSpriteBase,
    int32_t *textWidth, BuildingInfoDrawSprite drawSprite,
    void *userData)
{
    const int32_t savedTextWidth = *textWidth;
    const WalkerQueryRecord *const walker = &walkers[walkerId];

    for (int32_t index = 0; index < 4; ++index) {
        const int32_t inventorySlot = walker->carriedGoods[index];
        if (inventorySlot != -1) {
            *textWidth = savedTextWidth;
            drawSprite(userData,
                resourceSpriteBase + CarriedGoodResource(inventorySlot),
                x, y);
            x += 0x20;
        }
    }
    *textWidth = savedTextWidth;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004FC040. */
void BuildingInfoDrawWalkerGoods(
    const WalkerQueryRecord *walkers, int32_t walkerId,
    int32_t x, int32_t y, int32_t resourceSpriteBase,
    int32_t *textWidth, BuildingInfoDrawSprite drawSprite,
    void *userData)
{
    const int32_t savedTextWidth = *textWidth;
    const WalkerQueryRecord *const walker = &walkers[walkerId];

    for (int32_t index = 0; index < 4; ++index) {
        const int32_t inventorySlot = walker->carriedGoods[index];
        if (inventorySlot != -1 && walker->buyerAmounts[index] > 0) {
            *textWidth = savedTextWidth;
            drawSprite(userData,
                resourceSpriteBase + CarriedGoodResource(inventorySlot),
                x, y);
            x += 0x20;
        }
    }
    *textWidth = savedTextWidth;
}
