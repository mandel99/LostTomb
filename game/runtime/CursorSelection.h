#pragma once

#include <stdint.h>

#include "runtime/ApplicationWindow.h"

typedef enum CursorSelector {
    CursorSelectorSlot00 = 0x00,
    CursorSelectorSlot01 = 0x01,
    CursorSelectorSlot02 = 0x02,
    CursorSelectorSlot03 = 0x03,
    CursorSelectorSlot04 = 0x04,
    CursorSelectorSlot05 = 0x05,
    CursorSelectorSlot06 = 0x06,
    CursorSelectorSlot07 = 0x07,
    CursorSelectorSlot08 = 0x08,
    CursorSelectorSlot09 = 0x09,
    CursorSelectorSlot0a = 0x0a,
    CursorSelectorSlot0b = 0x0b,
    CursorSelectorSlot0c = 0x0c,
    CursorSelectorSlot0d = 0x0d,
    CursorSelectorSlot0e = 0x0e,
    CursorSelectorSlot0f = 0x0f,
    CursorSelectorSlot10 = 0x10,
    CursorSelectorSlot11 = 0x11,
    CursorSelectorSlot12 = 0x12,
    CursorSelectorCount = 0x13
} CursorSelector;

typedef struct CursorSelectionOperations {
    void *context;
    void *(*setCursor)(void *context, void *cursorHandle); /* IAT 0x0056F1BC */
} CursorSelectionOperations;

/* Native entry 0x004CF460. Selector values map to named handles loaded by
   ApplicationWindowCreate; values outside 0x00..0x12 select default. */
void CursorSelect(
    ApplicationWindowState *state,
    const CursorSelectionOperations *operations,
    uint32_t selector);
