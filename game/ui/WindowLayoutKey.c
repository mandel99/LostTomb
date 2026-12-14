#include "ui/WindowLayoutKey.h"
#include "runtime/TextLoading.h"

#include <stddef.h>
#include <stdint.h>

enum {
    WindowLayoutSpecialKey = 7,
    WindowLayoutKeyOffset = 100
};

static int32_t WrapAdd(int32_t left, int32_t right)
{
    const uint32_t resultBits = (uint32_t)left + (uint32_t)right;
    if ((resultBits & UINT32_C(0x80000000)) != 0) {
        return (int32_t)((int64_t)resultBits - INT64_C(0x100000000));
    }
    return (int32_t)resultBits;
}

int32_t UiLayoutWindowKey(int32_t windowKey,
    int32_t windowSevenLayoutBase)
{
    if (windowKey == WindowLayoutSpecialKey) {
        return WrapAdd(windowSevenLayoutBase,
            WindowLayoutKeyOffset);
    }
    return windowKey;
}

int32_t UiLayoutGroupMaxWidth(
    const UiLayoutTextContext *context, int32_t group)
{
    int32_t maximum = 1;
    int32_t entry = 1;
    TextSelect(context->selection, WrapAdd(group, 1), 0);
    *context->currentText00e20768 = context->selection->current;
    const char *const end = *context->currentText00e20768;
    TextSelect(context->selection, group, entry);
    *context->currentText00e20768 = context->selection->current;
    do {
        const int32_t width = BitmapTextWidthNative(context->font,
            (const uint8_t *)*context->currentText00e20768,
            context->glyphMap, context->currentGlyph);
        if (maximum < width) maximum = width;
        entry = WrapAdd(entry, 1);
        TextSelect(context->selection, group, entry);
        *context->currentText00e20768 = context->selection->current;
    } while (*context->currentText00e20768 != end);
    return maximum;
}

void UiLayoutInitColumnWidths(
    const UiLayoutTextContext *context, int32_t columns[6])
{
    static const int32_t groups[6] = {1, 2, 3, 4, 7, 10};
    for (int32_t column = 0; column < 6; ++column) {
        columns[column] = UiLayoutGroupMaxWidth(context,
            groups[column]) / 16 + 2;
    }
}

void UiLayoutInitLabelWidth(
    const UiLayoutTextContext *context, GenericButton buttons[30],
    int32_t *labelColumns, int32_t *labelWidth)
{
    const int32_t width = UiLayoutGroupMaxWidth(context, 0x1c);
    const int32_t columns = width / 16 + (width % 16 != 0);
    const uint16_t right = (uint16_t)(((uint32_t)columns + 7u) * 16u);
    *labelColumns = columns;
    for (int32_t button = 0; button < 30; ++button) {
        buttons[button].bounds.right = (int16_t)right;
    }
    *labelWidth = (int32_t)((uint32_t)columns * 16u);
}

/* Complete C translations of Pharaoh.exe 0x004D5ED0, 0x004D5EE0 and
   0x004D5F60. */
int32_t UiLayoutLabelWidth(int32_t storedWidth)
{
    return storedWidth + 20;
}

int32_t UiLayoutLabelColumns(int32_t storedColumns)
{
    return storedColumns;
}

int32_t UiLayoutColumnWidth(
    const int32_t columnWidths[5], int32_t column)
{
    return column >= 0 && column < 5 ? columnWidths[column] : 10;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004D5FE0. */
UiLayoutNode *UiLayoutFind(
    const UiLayoutEntry *entries, int32_t kind, int32_t mode,
    int32_t relativeX, int32_t relativeY)
{
    int32_t list;
    UiLayoutNode *node;
    if (kind == 1) list = 0;
    else if (kind == 2) list = 1;
    else if (kind == 3 || kind == 4) list = 2;
    else return NULL;
    node = entries[mode].lists[list];
    while (node != NULL) {
        if (node->relativeX == relativeX && node->relativeY == relativeY)
            return node;
        node = node->next;
    }
    return NULL;
}
