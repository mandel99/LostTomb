#pragma once

#include "walker/Sound.h"
#include "walker/TileChain.h"
#include "core/CrtRandom.h"
#include "building/TypeQueries.h"
#include "military/FormationCounts.h"
#include "military/LegionOrders.h"

/* Native EA5C88 + player*49D8. Unknown semantics retain address labels. */
typedef struct WalkerContactPlayerRecord {
    uint32_t walkerContactCounter;
    uint8_t reserved004[0x60-4];
    int16_t templeComplexEnabled;
    uint8_t reserved062[0x314-0x62];
    int32_t templeBuilding;
    uint8_t reserved318[0x49d8-0x318];
} WalkerContactPlayerRecord;

typedef struct WalkerContactContext {
    WalkerQueryRecord *walkers;                  /* 0x00BCD5F8, stride 0x184 */
    const WalkerTypeProperties *properties;      /* 0x007090CC, stride 0x38 */
    NativeLegionRecord *formations;              /* 0x00BCB9C8, stride 0x90 */
    const FormationCountContext *formationCounts;
    const BuildingTypeRecord *buildings;         /* 0x007999D8, stride 0x108 */
    WalkerContactPlayerRecord *players;          /* 0x00EA5C88, stride 0x49D8 */
    const volatile int32_t *currentPlayer;             /* 0x00EAAC28 */
    CrtRandom *random;                           /* 0x00604950 */
    const WalkerSoundContext *sound;
    const int16_t *gridHeads;                          /* 0x00B350DC */
    const int32_t *adjacentGridOffsets;               /* 0x005F80FC, eight DWORDs */
} WalkerContactContext;

void WalkerKindSound(const WalkerContactContext *context,int32_t walkerId);
void FormationContactLoss(const WalkerContactContext *context,int32_t formationId);
void WalkerContactDamage(const WalkerContactContext *context,int32_t walkerId,int32_t targetId);
void WalkerContactChain(const WalkerContactContext *context,int32_t walkerId,int32_t candidateId);
void WalkerScanNeighborContacts(const WalkerContactContext *context,int32_t walkerId);

typedef struct WalkerMotionContext {
    WalkerTileChainContext *tileChain;
    const uint32_t *terrain;                            /* 0x00AF598C */
    const uint8_t *bridgeSprites;                      /* 0x00ADC36C */
    const volatile int32_t *tileGridBaseOffset;      /* 0x00BCA2D8 */
    const WalkerContactContext *contact;
} WalkerMotionContext;

int32_t WalkerCrossCountryAdvance(const WalkerMotionContext *context,
    int32_t walkerId,int32_t steps);
void WalkerMoveToNextTile(const WalkerMotionContext *context,int32_t walkerId);
