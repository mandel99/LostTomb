#include "ui/SelectionButtonActions.h"
#include "building/TypeQueries.h"
#include "commerce/StorageQueries.h"
#include "scenario/PlayerRecord.h"

enum {
    StorageRecordSize = sizeof(BuildingStorageRecord),
    PlayerRecordSize = sizeof(ScenarioPlayerRuntime)
};

/* The selected building's storage id, read before the parameter test. */
static uint32_t SelectedStorageId(const SelectionButtonState *state)
{
    return state->buildingStorageIds[
        state->selectedBuilding * BuildingRecordSize];
}

static void MarkOffsets(const SelectionButtonBorrowedState *state,
    uint32_t count)
{
    uint32_t index;
    for (index = 0; index < count; ++index)
        state->resourceStates[state->offsets[index]] = 1;
}

void SelectionToggleBorrowed(const SelectionButtonBorrowedState *state)
{
    const uint32_t previous = *state->toggle;
    *state->toggle = previous != 1u ? 1u : 0u;
    *state->redrawRequested = 1;
}

void SelectionEnableModeBorrowed(const SelectionButtonBorrowedState *state)
{
    *state->selectionMode = 1;
    *state->redrawRequested = 1;
}

void SelectionMarkPrimaryBorrowed(const SelectionButtonBorrowedState *state)
{
    const int32_t count = *state->primaryCount;
    if (count > 0)MarkOffsets(state,(uint32_t)count);
    *state->redrawRequested = 1;
}

void SelectionApplyBorrowed(const SelectionButtonBorrowedState *state)
{
    const uint32_t parameter = *state->buttonParameter;
    if (parameter == 1u) {
        *state->playerSelectedBuilding = *state->selectedBuilding;
    } else if (parameter == 2u) {
        const int32_t count = *state->secondaryCount;
        if(count > 0)MarkOffsets(state,(uint32_t)count);
    }
    *state->redrawRequested = 1;
}

void SelectionToggle(SelectionButtonState *state)
{
    SelectionButtonBorrowedState borrowed={0};
    borrowed.toggle=&state->toggle;borrowed.redrawRequested=&state->redrawRequested;
    SelectionToggleBorrowed(&borrowed);
}

void SelectionEnableMode(SelectionButtonState *state)
{
    SelectionButtonBorrowedState borrowed={0};
    borrowed.selectionMode=&state->selectionMode;borrowed.redrawRequested=&state->redrawRequested;
    SelectionEnableModeBorrowed(&borrowed);
}

void SelectionMarkPrimary(SelectionButtonState *state)
{
    const uint32_t owner=SelectedStorageId(state);
    SelectionButtonBorrowedState borrowed={0};
    borrowed.primaryCount=&state->primaryCount;borrowed.offsets=state->offsets;
    if(state->primaryCount>0)borrowed.resourceStates=state->storageRecords+owner*StorageRecordSize;
    borrowed.redrawRequested=&state->redrawRequested;
    SelectionMarkPrimaryBorrowed(&borrowed);
}

void SelectionApply(SelectionButtonState *state)
{
    const uint32_t owner=SelectedStorageId(state);
    SelectionButtonBorrowedState borrowed={0};
    borrowed.selectedBuilding=&state->selectedBuilding;
    borrowed.buttonParameter=&state->buttonParameter;
    borrowed.secondaryCount=&state->secondaryCount;borrowed.offsets=state->offsets;
    if(state->buttonParameter==1u)
        borrowed.playerSelectedBuilding=(uint32_t *)((uint8_t *)
            state->playerSelectedBuilding+
            state->currentPlayer*PlayerRecordSize);
    else if(state->buttonParameter==2u&&state->secondaryCount>0)
        borrowed.resourceStates=state->storageRecords+owner*StorageRecordSize;
    borrowed.redrawRequested=&state->redrawRequested;
    SelectionApplyBorrowed(&borrowed);
}
