#pragma once

#include <stdint.h>

typedef struct StorageOrderForegroundState {
    int32_t buildingInfoX; /* 0x00EADD90 */
    int32_t buildingInfoY; /* 0x00EADD8C */
    int32_t buildingInfoHeight; /* 0x00EADD84 */
    int32_t infoWidthBlocks; /* 0x00EADD88 */
    int32_t focusButtonId; /* 0x007056C8 */
    int32_t normalFont; /* 0x00F56F8C */
} StorageOrderForegroundState;

typedef struct StorageOrderForegroundOperations {
    void *userData;
    /* 0x004D63D0 */
    void (*drawButtonBorder)(void *userData, int32_t style,
        int32_t x, int32_t y, int32_t width, int32_t height,
        int32_t focused, int32_t originX, int32_t originY);
    /* 0x004D6250 */
    void (*drawCenteredLanguage)(void *userData, int32_t group,
        int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t font, int32_t color, int32_t originX, int32_t originY);
} StorageOrderForegroundOperations;

void BuildingInfoDrawBazaarForeground(
    const StorageOrderForegroundState *state,
    const StorageOrderForegroundOperations *operations);
void BuildingInfoDrawGranaryForeground(
    const StorageOrderForegroundState *state,
    const StorageOrderForegroundOperations *operations);
void BuildingInfoDrawStorageYardForeground(
    const StorageOrderForegroundState *state,
    const StorageOrderForegroundOperations *operations);
