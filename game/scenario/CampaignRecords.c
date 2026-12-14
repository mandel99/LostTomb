#include "scenario/CampaignRecords.h"
#include "building/BuildingTypeIds.h"

#include <limits.h>
#include "building/BuildMenuIds.h"
#include "building/BuildingRecord.h"

typedef struct WinnerCandidate {
    int32_t value;
    uint32_t index;
    uint8_t tieBreaker;
} WinnerCandidate;

static void UpdateWinner(WinnerCandidate *winner, int32_t value,
    uint8_t tieBreaker, uint32_t index)
{
    if (value > winner->value ||
        (value == winner->value && tieBreaker > winner->tieBreaker)) {
        winner->value = value;
        winner->tieBreaker = tieBreaker;
        winner->index = index;
    }
}

void MissionRecordsStore(MissionRecordState *state,
    const MissionRecordOperations *operations)
{
    WinnerCandidate best[3] = {
        { -1, UINT32_MAX, 0 },
        { -1, UINT32_MAX, 0 },
        { -1, UINT32_MAX, 0 }
    };

    *state->storedPersonalSavings = state->currentPersonalSavings;
    for (int32_t index = 1; index < state->monumentCount; ++index) {
        const MissionMonumentRecord *const record =
            &state->monuments[index];
        if (record->active == 1 && record->eligible != 0) {
            const uint32_t slot = record->type == 12 ? 0u :
                record->type == 11 ? 1u : 2u;
            UpdateWinner(&best[slot], record->value,
                record->tieBreaker, (uint32_t)index);
        }
    }
    for (uint32_t slot = 0; slot < 3; ++slot) {
        MissionWinner *const output = &state->winners[slot];
        output->value = best[slot].value;
        output->tieBreaker = best[slot].tieBreaker;
        output->resultId = best[slot].index == UINT32_MAX ? UINT8_MAX :
            state->monuments[best[slot].index].resultId;
    }

    operations->selectText(operations->userData, 0x133,
        (int32_t)state->settings->missionId);
    const char *const text = *state->currentText;
    if (text[6] == '1') {
        for (int32_t index = 1; index < state->buildingCount; ++index) {
            const BuildingRecord *const building =
                &state->buildings[index];
            if (building->state != 1) continue;
            switch ((uint16_t)building->buildingType) {
            case Mausoleum:
                state->specialPositions->typeDeFirst =
                    (uint16_t)building->originY;
                state->specialPositions->typeDePacked =
                    (uint16_t)((uint16_t)building->originX |
                        (uint16_t)((uint32_t)(uint16_t)building->mausoleumOrientation << 13));
                break;
            case AlexandriaLibrary:
                state->specialPositions->typeE1X =
                    (uint16_t)(building->x - 4u);
                state->specialPositions->typeE1Y =
                    (uint16_t)(building->y + 2u);
                break;
            case Lighthouse: {
                const int32_t parent = index - building->subtype;
                state->specialPositions->typeE4X =
                    state->buildings[parent].x;
                state->specialPositions->typeE4Y =
                    state->buildings[parent].y;
                break;
            }
            case SmallRoyalTomb:
                state->specialPositions->typeE5X =
                    (uint16_t)(building->x - 5u);
                state->specialPositions->typeE5Y =
                    (uint16_t)(building->y + 6u);
                break;
            case MediumRoyalTomb:
                state->specialPositions->typeEaX =
                    (uint16_t)(building->x - 6u);
                state->specialPositions->typeEaY =
                    (uint16_t)(building->y + 8u);
                break;
            case LargeRoyalTomb:
                state->specialPositions->typeEbX =
                    (uint16_t)(building->x + 1u);
                state->specialPositions->typeEbY =
                    (uint16_t)(building->y + 17u);
                break;
            default:
                break;
            }
        }
    }
    (void)operations->saveProfile(state->campaign,
        operations->recordPath(operations->userData));
}

/* Create a monument at its recorded position and place it completed;
   returns the building id. */
static int32_t RecreateMonument(const MissionRecordApplyState *state,
    const MissionRecordApplyOperations *ops,
    int32_t type, int32_t x, int32_t y)
{
    const int32_t buildingId = ops->createBuilding(ops->cityUserData,
        *state->currentPlayer, type, x, y, 0, 0);
    ops->placeBuilding(ops->cityUserData, *state->currentPlayer, type,
        buildingId, x, y, 1, 1, 1);
    return buildingId;
}

void MissionRecordsApply(MissionRecordApplyState *state,
    const MissionRecordApplyOperations *operations)
{
    *state->started = *state->finished;
    operations->selectText(operations->userData, 0x133,
        state->settings->missionId);
    const char *const options = *state->currentText;
    state->settings->personalSavingsLastMission =
        options[0] == '1' ? state->started->savings : 0;
    state->started->savings = 0;

    /* Serialized coordinates keep raw WORD bits; native call arguments
       sign-extend those WORDs (the packed DE x coordinate is masked). */
    const MissionSpecialPositions *const positions =
        state->specialPositions;
    if (options[4] == 'A') {
        if ((int16_t)positions->typeDePacked != 0 &&
            positions->typeDeFirst != 0) {
            const int32_t buildingId = RecreateMonument(state, operations,
                Mausoleum,
                positions->typeDePacked & 0x1fff,
                (int16_t)positions->typeDeFirst);
            operations->completeMausoleum(operations->cityUserData, buildingId);
        }
        if (positions->typeE1X != 0 && positions->typeE1Y != 0 &&
            state->settings->missionId == 51) {
            const int32_t buildingId = RecreateMonument(state, operations,
                AlexandriaLibrary,
                (int16_t)positions->typeE1X, (int16_t)positions->typeE1Y);
            operations->completeLibrary(state->library, buildingId);
        }
        if (positions->typeE4X != 0 && positions->typeE4Y != 0 &&
            state->settings->missionId == 51) {
            const int32_t buildingId = RecreateMonument(state, operations,
                Lighthouse,
                (int16_t)positions->typeE4X, (int16_t)positions->typeE4Y);
            operations->completeLighthouse(state->lighthouse, buildingId);
        }
    } else if (options[4] == 'V') {
        if (positions->typeE5X != 0 && positions->typeE5Y != 0) {
            const int32_t buildingId = RecreateMonument(state, operations,
                SmallRoyalTomb,
                (int16_t)positions->typeE5X, (int16_t)positions->typeE5Y);
            operations->completeRoyalTomb(state->smallRoyalTomb,
                buildingId);
        }
        if (positions->typeEaX != 0 && positions->typeEaY != 0 &&
            state->settings->missionId >= 40) {
            const int32_t buildingId = RecreateMonument(state, operations,
                MediumRoyalTomb,
                (int16_t)positions->typeEaX, (int16_t)positions->typeEaY);
            operations->completeRoyalTomb(state->mediumRoyalTomb,
                buildingId);
        }
        if (positions->typeEbX != 0 && positions->typeEbY != 0 &&
            state->settings->missionId >= 41) {
            const int32_t buildingId = RecreateMonument(state, operations,
                LargeRoyalTomb,
                (int16_t)positions->typeEbX, (int16_t)positions->typeEbY);
            operations->completeRoyalTomb(state->largeRoyalTomb,
                buildingId);
        }
    }

    if (options[2] != '1') {
        for (int32_t kind = BuildingNone; kind < SubmenuRawMaterials; ++kind) {
            state->started->legions[kind].experience = -1;
            state->started->legions[kind].soldiers = 0;
            state->started->legions[kind].legionId = UINT8_MAX;
        }
        *state->tutorialLegionsMessagePosted = 1;
    } else {
        *state->tutorialLegionsMessagePosted = 0;
    }
    operations->finalizeRecords(operations->userData);
}
