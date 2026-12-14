#pragma once

#include <stdint.h>
#include "ui/BitmapFont.h"
#include "ui/GenericButtonInput.h"

typedef struct UiLayoutNode {
    int32_t relativeX;
    int32_t relativeY;
    int32_t values08[4];
    struct UiLayoutNode *next;
} UiLayoutNode;

_Static_assert(sizeof(UiLayoutNode) == 0x1c,
    "native UI layout node size changed");

typedef struct UiLayoutEntry {
    UiLayoutNode *lists[3];
    int32_t buttonsInitialized;
} UiLayoutEntry;

_Static_assert(sizeof(UiLayoutEntry) == 0x10,
    "three native layout lists and one DWORD flag");

typedef struct UiLayoutTextContext {
    TextSelection *selection; /* 0x00E20764 */
    const BitmapFont *font; /* native font 0x00F56F8C */
    const uint8_t *glyphMap; /* 0x005E047C */
    uint32_t *currentGlyph; /* 0x00D3B5C0 */
    const char **currentText00e20768; /* 0x00E20768 */
} UiLayoutTextContext;

/* Complete native 0x004D5F80, 0x004D5DD0 and 0x004D5E70.
   The catalog must contain the native adjacent-group sentinel entry.
   Buttons are logical C records converted from the 30 native 28-byte rows. */
int32_t UiLayoutGroupMaxWidth(
    const UiLayoutTextContext *context, int32_t group);
void UiLayoutInitColumnWidths(
    const UiLayoutTextContext *context, int32_t columns[6]);
void UiLayoutInitLabelWidth(
    const UiLayoutTextContext *context, GenericButton buttons[30],
    int32_t *labelColumns, int32_t *labelWidth);

/* Original entry 0x004D5D70. The special layout base is read from native
   state only for window key 7. */
int32_t UiLayoutWindowKey(int32_t windowKey,
    int32_t windowSevenLayoutBase);
int32_t UiLayoutLabelWidth(int32_t storedWidth);
int32_t UiLayoutLabelColumns(int32_t storedColumns);
int32_t UiLayoutColumnWidth(
    const int32_t columnWidths[5], int32_t column);
UiLayoutNode *UiLayoutFind(
    const UiLayoutEntry *entries, int32_t kind, int32_t mode,
    int32_t relativeX, int32_t relativeY);
