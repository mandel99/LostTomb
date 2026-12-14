#include "ui/MenuButtonLayoutInit.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>

_Static_assert(offsetof(UiLayoutNode, relativeX) == 0 &&
    offsetof(UiLayoutNode, values08) == 0x08 &&
    offsetof(UiLayoutNode, next) == 0x18,
    "native 004D66F0 layout-node fields");

static int16_t SignedWordFromBits(uint16_t bits)
{
    if (bits > INT16_MAX) {
        return (int16_t)((int32_t)bits - INT32_C(0x10000));
    }
    return (int16_t)bits;
}

static int16_t LowSignedWord(int32_t value)
{
    return SignedWordFromBits((uint16_t)(uint32_t)value);
}

static int16_t WrapWordAdd(int16_t left, int16_t right)
{
    const uint16_t sum = (uint16_t)left + (uint16_t)right;
    return SignedWordFromBits(sum);
}

static void InitializeBounds(MenuRect *bounds,
    int32_t left, int32_t top, int32_t width, int32_t height)
{
    bounds->left = LowSignedWord(left);
    bounds->top = LowSignedWord(top);
    bounds->right = WrapWordAdd(
        LowSignedWord(left), LowSignedWord(width));
    bounds->bottom = WrapWordAdd(
        LowSignedWord(top), LowSignedWord(height));
}

void MenuButtonsInitialize(GenericButton *buttons,
    const MenuLayoutNode *layoutNodes)
{
    const MenuLayoutNode *node;

    for (node = layoutNodes; node != 0; node = node->next) {
        InitializeBounds(&buttons[node->buttonIndex - 1].bounds,
            node->left, node->top, node->width, node->height);
    }
}

void MenuButtonsInitializeActual(GenericButton *buttons,
    const UiLayoutNode *layoutNodes)
{
    const UiLayoutNode *node;

    for (node = layoutNodes; node != 0; node = node->next) {
        InitializeBounds(&buttons[node->relativeX - 1].bounds,
            node->values08[0], node->values08[1],
            node->values08[2], node->values08[3]);
    }
}
