#include "ui/StorageOrderForeground.h"

static void DrawOrdersButton(
    const StorageOrderForegroundState *state,
    const StorageOrderForegroundOperations *operations,
    int32_t languageGroup, int32_t languageEntry)
{
    operations->drawButtonBorder(operations->userData, 0,
        state->buildingInfoX + 100,
        state->buildingInfoHeight * 16 - 34 + state->buildingInfoY,
        (state->infoWidthBlocks - 12) * 16, 20,
        state->focusButtonId == 1,
        state->buildingInfoX, state->buildingInfoY);
    operations->drawCenteredLanguage(operations->userData,
        languageGroup, languageEntry,
        state->buildingInfoX + 80,
        state->buildingInfoHeight * 16 - 30 + state->buildingInfoY,
        (state->infoWidthBlocks - 10) * 16,
        state->normalFont, 0,
        state->buildingInfoX, state->buildingInfoY);
}

/* Complete two-callee C translation of Pharaoh.exe 0x00501140. */
void BuildingInfoDrawBazaarForeground(
    const StorageOrderForegroundState *state,
    const StorageOrderForegroundOperations *operations)
{
    DrawOrdersButton(state, operations, 97, 6);
}

/* Complete two-callee C translation of Pharaoh.exe 0x00501A40. */
void BuildingInfoDrawGranaryForeground(
    const StorageOrderForegroundState *state,
    const StorageOrderForegroundOperations *operations)
{
    DrawOrdersButton(state, operations, 98, 5);
}

/* Complete two-callee C translation of Pharaoh.exe 0x005026F0. */
void BuildingInfoDrawStorageYardForeground(
    const StorageOrderForegroundState *state,
    const StorageOrderForegroundOperations *operations)
{
    DrawOrdersButton(state, operations, 99, 2);
}
