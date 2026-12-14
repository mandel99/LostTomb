#include "walker/Create.h"
#include "walker/WalkerTypeIds.h"
#include "scenario/ScenarioNewGameSetup.h"

#include <stddef.h>
#include <string.h>
#include "walker/WalkerStateIds.h"
#include "walker/WalkerMotionIds.h"

_Static_assert(sizeof(WalkerQueryRecord) == 0x184 &&
    offsetof(WalkerQueryRecord, state) == 0x0e &&
    offsetof(WalkerQueryRecord, requestEventId) == 0x132,
    "native walker creation layout");

static int16_t WalkerCreateLowI16(int32_t value)
{
    const uint16_t bits = (uint16_t)(uint32_t)value;
    int16_t result;
    memcpy(&result, &bits, sizeof(result));
    return result;
}

int32_t WalkerCreate(WalkerCreateContext *context,
    uint8_t owner, int32_t type, int32_t x, int32_t y, int8_t direction)
{
    int32_t walkerId;

    for (walkerId = 1; walkerId < WalkerRecordCount;
         ++walkerId) {
        WalkerQueryRecord *const walker =
            &context->walkers[walkerId];
        uint32_t gridOffset;
        uint32_t sequence;
        uint32_t nextSequence;
        uint32_t randomDirection;
        int16_t coordinateX;
        int16_t coordinateY;
        uint16_t pixelX;
        uint16_t pixelY;

        if (walker->state != WalkerStateUnused || WalkerIdIsReserved(
                context->ferryQueues, context->groupChildren,
                walkerId) != 0) {
            continue;
        }

        memset(walker, 0, sizeof(*walker));
        walker->state = WalkerStateAlive;
        walker->owner = owner;
        walker->type = (uint8_t)type;
        walker->useCrossCountry = 0;
        walker->reserved00d = 1;
        walker->requestEventId = -1;

        sequence = (uint32_t)*context->createdSequence;
        {
            const uint16_t sequenceBits = (uint16_t)sequence;
            memcpy(&walker->createdSequence, &sequenceBits,
                sizeof(sequenceBits));
        }
        nextSequence = sequence + 1u;
        memcpy(context->createdSequence, &nextSequence,
            sizeof(nextSequence));
        walker->direction = (uint8_t)direction;

        coordinateX = WalkerCreateLowI16(x);
        coordinateY = WalkerCreateLowI16(y);
        walker->x = coordinateX;
        walker->y = coordinateY;
        walker->destinationX = coordinateX;
        walker->destinationY = coordinateY;
        walker->sourceX = coordinateX;
        walker->sourceY = coordinateY;
        walker->previousX = coordinateX;
        walker->previousY = coordinateY;

        gridOffset = (uint32_t)context->tileGridBaseOffset +
            (uint32_t)y * UINT32_C(0xe4) + (uint32_t)x;
        memcpy(&walker->gridOffset, &gridOffset, sizeof(gridOffset));

        pixelX = (uint16_t)((uint32_t)(int32_t)coordinateX * 15u);
        pixelY = (uint16_t)((uint32_t)(int32_t)coordinateY * 15u);
        walker->crossCountryX = (int16_t)pixelX;
        walker->crossCountryY = (int16_t)pixelY;
        walker->progressOnTile = 15;

        randomDirection = CrtRandomNext(context->random) & 3u;
        walker->reserved07c[0] = (uint8_t)randomDirection;
        walker->reserved07c[2] = (uint8_t)randomDirection;
        WalkerNameSet(context->walkers, context->formations,
            context->nameCounters, walkerId);
        WalkerAttachToTile(context->tileChain, walkerId);

        if (type == TradeCaravan || type == TradeShip) {
            TraderCreate(context->traderRecords,
                context->walkers, walkerId, context->nextTraderRecord);
        }
        if (*context->highestWalkerId < walkerId) {
            *context->highestWalkerId = walkerId;
        }
        return walkerId;
    }

    return 0;
}

void WalkerReservedInitialize(
    WalkerReservedInitContext *context)
{
    WalkerCreateContext *const create = context->walkerCreate;
    int32_t walkerId;
    uint32_t tag;

    WalkerInitScenario(create->walkers, create->highestWalkerId,
        context->clearedCounter);
    ScenarioInvasionAmountsClear(context->invasionReset);

    for (tag = 1; tag <= 3; ++tag) {
        walkerId = WalkerCreate(create, 1, MapFlag, -1, -1, WalkerDirectionTop);
        create->walkers[walkerId].countingAction00b = (uint8_t)tag;
    }

    (void)WalkerCreate(create, 1, MapFlag, -1, -1, WalkerDirectionTop);

    for (tag = 0x0c; tag <= 0x20; ++tag) {
        walkerId = WalkerCreate(create, 1, MapFlag, -1, -1, WalkerDirectionTop);
        create->walkers[walkerId].countingAction00b = (uint8_t)tag;
    }

    for (tag = 0x32; tag <= 0x41; ++tag) {
        walkerId = WalkerCreate(create, 1, MapFlag, -1, -1, WalkerDirectionTop);
        create->walkers[walkerId].countingAction00b = (uint8_t)tag;
    }
}
