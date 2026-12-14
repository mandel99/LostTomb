#include "ui/TransportCursor.h"
#include "walker/WalkerRecord.h"

static uint32_t CurrentTileOffset(const TransportCursorGrid *grid)
{
    return grid->tileOrigin + grid->currentColumn +
        grid->currentRow * TransportCursorTileRowStride;
}

int32_t FormationLegionAtGridOffset(
    const TransportCursorGrid *grid, uint32_t tileOffset)
{
    int32_t walkerId = grid->firstWalkerIdByTile[tileOffset];

    while (walkerId != 0) {
        const WalkerRecord *const walker =
            &grid->walkersById[(uint32_t)walkerId];

        if (walker->type >=
                TransportCursorEligibleWalkerKindFirst &&
            walker->type <=
                TransportCursorEligibleWalkerKindLast) {
            return walker->formationIndex;
        }
        walkerId = walker->nextWalkerIdOnSameTile;
    }
    return 0;
}

static int32_t FighterKindQualifies(
    const WalkerRecord *walker)
{
    if (walker->type >= TransportCursorWalkerEnemyArcher &&
        walker->type <= TransportCursorWalkerKingdomSoldier) {
        return 1;
    }
    if (walker->type == TransportCursorWalkerNative &&
        walker->actionState == TransportCursorNativeFightAction) {
        return 1;
    }
    switch (walker->type) {
    case TransportCursorWalkerCrocodile:
    case TransportCursorWalkerHyena:
    case TransportCursorWalkerHippo:
    case TransportCursorWalkerEnemyTransportShip:
    case TransportCursorWalkerEnemyWarship:
    case TransportCursorWalkerBedouin:
    case TransportCursorWalkerEnemyEgyptianWarship:
    case TransportCursorWalkerEnemyEgyptianTransportShip:
    case TransportCursorWalkerAsp:
    case TransportCursorWalkerLion:
    case TransportCursorWalkerScorpion:
    case TransportCursorWalkerMummy:
        return 1;
    default:
        return 0;
    }
}

int32_t FighterAtGridOffset(
    const TransportCursorGrid *grid, uint32_t tileOffset)
{
    int32_t walkerId = grid->firstWalkerIdByTile[tileOffset];

    while (walkerId > 0) {
        const WalkerRecord *const walker =
            &grid->walkersById[(uint32_t)walkerId];
        if (walker->actionState !=
                TransportCursorWalkerCorpseAction &&
            FighterKindQualifies(walker)) {
            return walkerId;
        }
        walkerId = walker->nextWalkerIdOnSameTile;
    }
    return 0;
}

int32_t TransportCursorCanEmbark(
    const TransportCursorContext *context, int32_t walkerId)
{
    if (context->cursorEnabled == 0 ||
        context->grid->walkersById[(uint32_t)walkerId].hasLegionAboard != 0) {
        return 0;
    }

    return FormationLegionAtGridOffset(context->grid,
        CurrentTileOffset(context->grid)) != 0;
}

int32_t TransportCursorCanLand(
    const TransportCursorContext *context, int32_t walkerId)
{
    if (context->cursorEnabled == 0 ||
        context->grid->walkersById[(uint32_t)walkerId].hasLegionAboard == 0) {
        return 0;
    }

    const uint32_t tileFlags =
        context->grid->flagsByTile[CurrentTileOffset(context->grid)];
    return (tileFlags & TransportCursorTileFlagMask) ==
            TransportCursorTileFlagMask ? 0 : 1;
}
