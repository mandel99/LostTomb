#pragma once

#include <stdint.h>

typedef struct BuildingTypeRecord BuildingTypeRecord;
typedef struct WalkerQueryRecord WalkerQueryRecord;

typedef void (*BuildingInfoDrawSprite)(void *userData,
    int32_t imageId, int32_t x, int32_t y);

typedef struct WalkerPortraitImages {
    int32_t bigPeople;   /* 0x00F55C7C */
    int32_t bigPeople2; /* 0x00F55C84 */
    int32_t bigPeople3; /* 0x00F55C8C */
    int32_t bigPeople4; /* 0x00F571EC */
} WalkerPortraitImages;

typedef struct ClimatePreyRecord {
    int32_t walkerType;
    uint8_t reserved04[0x2c];
} ClimatePreyRecord;

int32_t BuildingInfoWalkerBigImage(
    const WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings,
    const ClimatePreyRecord climatePrey[3] /* 0x005E4C20 */,
    const WalkerPortraitImages *images,
    const uint32_t *scenarioClimate /* 0x00784CB0, low byte */,
    int32_t walkerId);

void BuildingInfoDrawResourceIcon(
    int32_t resourceIndex, int32_t x, int32_t y,
    int32_t resourceSpriteBase, int32_t *textWidth,
    BuildingInfoDrawSprite drawSprite, void *userData);

void BuildingInfoDrawCarriedGoods(
    const WalkerQueryRecord *walkers, int32_t walkerId,
    int32_t x, int32_t y, int32_t resourceSpriteBase,
    int32_t *textWidth, BuildingInfoDrawSprite drawSprite,
    void *userData);

void BuildingInfoDrawWalkerGoods(
    const WalkerQueryRecord *walkers, int32_t walkerId,
    int32_t x, int32_t y, int32_t resourceSpriteBase,
    int32_t *textWidth, BuildingInfoDrawSprite drawSprite,
    void *userData);
