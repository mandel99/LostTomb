#include "commerce/ResourceIds.h"
#include "scenario/AllowedBuildings.h"
#include "editor/PermissionButtons.h"

#include <stddef.h>

_Static_assert(sizeof(EditorPermissionRecord) == 98,
    "native editor permission record stride");
_Static_assert(offsetof(EditorPermissionRecord, primary) == 0x1e,
    "native primary permission offset");
_Static_assert(offsetof(EditorPermissionRecord, secondary) == 0x34,
    "native secondary permission offset");
_Static_assert(offsetof(EditorPermissionRecord, permissionState) ==
    0x3e, "native permission state offset");

static const uint8_t restrictedPrimaryRemap[32] = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 1, 0, 1, 0,
    1, 0, 1, 0, 1, 0, 1, 0, 0, 0, 1, 1, 0, 0, 1, 0
};

static int32_t UnusedOrCurrent(const uint8_t *items, int32_t slots,
    int32_t slot, int32_t value)
{
    if (items[slot] == (uint8_t)value) return 1;
    for (int32_t i = 0; i < slots; ++i) {
        if (items[i] == (uint8_t)value) return 0;
    }
    return 1;
}

void EditorOpenRestrictedPrimaryPermission(
    EditorPermissionState *state,
    const EditorPermissionOperations *operations)
{
    EditorPermissionRecord *const record =
        &state->records[state->currentRecord];
    if (record->enabled == 0) return;
    const int32_t slot = state->buttonParameter;
    *state->selectedSlot = slot;
    record->selectionMarker = 10;
    *state->selectionMode = 0;
    state->selectItems[0] = 0;
    int32_t count = 1;
    for (uint32_t value = 0; value < 36; ++value) {
        const uint32_t remapIndex = value - 1u;
        if (remapIndex > 31u || restrictedPrimaryRemap[remapIndex] != 0)
            continue;
        if (UnusedOrCurrent(record->primary, 14, slot, (int32_t)value))
            state->selectItems[count++] = (int32_t)value;
    }
    operations->openList(operations->userData, 200, 150, count, 23,
        &record->primary[slot], PermissionCompletionNone,
        count / 2 + 1);
}

static void OpenPermission(EditorPermissionState *state,
    const EditorPermissionOperations *operations, int32_t secondary)
{
    EditorPermissionRecord *const record =
        &state->records[state->currentRecord];
    if (record->enabled == 0) return;
    const int32_t slot = state->buttonParameter;
    uint8_t *const items = secondary != 0 ? record->secondary :
        record->primary;
    const int32_t slots = secondary != 0 ? 8 : 14;
    *state->selectedSlot = slot;
    state->selectItems[0] = 0;
    int32_t count = 1;
    for (int32_t value = 1; value < 36; ++value) {
        if (value == 27) continue;
        if (UnusedOrCurrent(items, slots, slot, value))
            state->selectItems[count++] = value;
    }
    record->selectionMarker = 10;
    *state->selectionMode = 0;
    *state->previousChoice = items[slot];
    operations->openList(operations->userData, 200, 0, count, 23,
        &items[slot], secondary != 0 ?
            PermissionCompletionSecondary :
            PermissionCompletionPrimary, 18);
}

void EditorOpenPrimaryPermission(
    EditorPermissionState *state,
    const EditorPermissionOperations *operations)
{
    OpenPermission(state, operations, 0);
}

void EditorOpenSecondaryPermission(
    EditorPermissionState *state,
    const EditorPermissionOperations *operations)
{
    OpenPermission(state, operations, 1);
}

/* Complete C translation of Pharaoh.exe 0x00444A40; native record storage is
 * supplied through state instead of its absolute address. */
void EditorPermissionSet(EditorPermissionState *state,
    int32_t record, int32_t kind, int32_t value)
{
    EditorPermissionRecord *const item = &state->records[record];
    if (item->type != 1 || item->permissionStateEnabled == 0 || value < 0)
        return;
    item->permissionState[kind] = (uint8_t)value;
}

static int32_t FindAssignment(
    const EditorPermissionOperations *operations,
    int32_t secondary, int32_t record, int32_t kind)
{
    return secondary != 0 ?
        operations->findSecondaryAssignment(operations->userData,
            record, kind) :
        operations->findPrimaryAssignment(operations->userData,
            record, kind);
}

void EditorPermissionUpdate(EditorPermissionState *state,
    const EditorPermissionOperations *operations,
    int32_t secondary)
{
    /* Native 0x00408710 tests only the low byte of its flag. */
    secondary = (uint8_t)secondary;
    EditorPermissionRecord *const record =
        &state->records[state->currentRecord];
    const int32_t slot = *state->selectedSlot;
    const int32_t current = secondary != 0 ? record->secondary[slot] :
        record->primary[slot];
    uint32_t old = *state->previousChoice;
    if (old == 0) {
        if (operations->hasSpecialAssignment(operations->userData,
                state->currentRecord, current) != 0) return;
        if (FindAssignment(operations, secondary, state->currentRecord,
                current) != 0) return;
        EditorPermissionSet(state, state->currentRecord,
            current, 2);
        return;
    }
    if (current == (int32_t)old) return;
    if (FindAssignment(operations, secondary, state->currentRecord,
            (int32_t)old) == 0) {
        old = *state->previousChoice;
        EditorPermissionSet(state, state->currentRecord,
            (int32_t)old, 0);
    }
    if (operations->hasSpecialAssignment(operations->userData,
            state->currentRecord, current) != 0) return;
    if (FindAssignment(operations, secondary, state->currentRecord,
            current) == 0) {
        EditorPermissionSet(state, state->currentRecord,
            current, 2);
    }
}

void EditorPrimaryPermissionSelected(
    EditorPermissionState *state,
    const EditorPermissionOperations *operations)
{
    EditorPermissionUpdate(state, operations, 0);
}

void EditorSecondaryPermissionSelected(
    EditorPermissionState *state,
    const EditorPermissionOperations *operations)
{
    EditorPermissionUpdate(state, operations, 1);
}

static void RejectPermission(EditorPermissionState *state,
    const EditorPermissionOperations *operations,
    int32_t kind, int32_t message)
{
    state->allowedBuildings[kind] = 0;
    operations->showPopup(operations->userData, message);
    *state->redrawRequested = 1;
}

void EditorToggleBuildingPermission(
    EditorPermissionState *state,
    const EditorPermissionOperations *operations)
{
    const int32_t kind =
        state->buildingKindByButton[state->buttonParameter];
    if (kind == AllowedMortuary) {
        if ((uint8_t)operations->requirementAvailable(operations->userData, Linen) ==
            0) {
            RejectPermission(state, operations, AllowedMortuary, 48);
            return;
        }
    } else if (kind == AllowedSenetHouse) {
        if ((uint8_t)operations->requirementAvailable(operations->userData, Beer) ==
            0) {
            RejectPermission(state, operations, AllowedSenetHouse, 50);
            return;
        }
    } else if (kind == AllowedScribalSchool || kind == AllowedLibrary) {
        if ((uint8_t)operations->requirementAvailable(operations->userData, Papyrus) ==
            0) {
            RejectPermission(state, operations, kind, 52);
            return;
        }
    } else if (kind == AllowedWeaponsmith) {
        if ((uint8_t)operations->requirementAvailable(operations->userData, Copper) ==
            0) {
            RejectPermission(state, operations, AllowedWeaponsmith, 62);
            return;
        }
    } else if (kind == AllowedChariotMaker) {
        if ((uint8_t)operations->requirementAvailable(operations->userData, Wood) ==
            0) {
            RejectPermission(state, operations, AllowedChariotMaker, 66);
            return;
        }
    } else if (kind >= AllowedInfantryFort && kind <= AllowedMilitaryAcademy) {
        if (state->allowedBuildings[AllowedRecruiter] == 0) {
            RejectPermission(state, operations, kind, 70);
            return;
        }
        if (kind == AllowedInfantryFort && state->allowedBuildings[AllowedWeaponsmith] == 0 &&
            (uint8_t)operations->requirementAvailable(operations->userData, Weapons) ==
                0) {
            RejectPermission(state, operations, AllowedInfantryFort, 84);
            return;
        }
        if (kind == AllowedCharioteersFort && state->allowedBuildings[AllowedChariotMaker] == 0 &&
            (uint8_t)operations->requirementAvailable(operations->userData, Chariots) ==
                0) {
            RejectPermission(state, operations, AllowedCharioteersFort, 86);
            return;
        }
    }
    *state->redrawRequested = 1;
    state->allowedBuildings[kind] =
        (uint16_t)(state->allowedBuildings[kind] == 0);
}
