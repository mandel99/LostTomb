#pragma once

#include "ui/GenericButtonInput.h"
#include "ui/WindowLayoutKey.h"

typedef struct MenuLayoutNode {
    int32_t buttonIndex;
    int32_t reserved;
    int32_t left;
    int32_t top;
    int32_t width;
    int32_t height;
    struct MenuLayoutNode *next;
} MenuLayoutNode;

/* Original entry 0x004D66F0. Node indices are one-based and must refer to an
   existing button, matching the native linked-list data contract. */
void MenuButtonsInitialize(GenericButton *buttons,
    const MenuLayoutNode *layoutNodes);

/* Same 004D66F0 rules, borrowing the actual 0x1C-byte layout nodes.
   relativeX is the one-based button index; values08 are left/top/width/
   height. Neither the list nor its bounds are copied to a normalized list. */
void MenuButtonsInitializeActual(GenericButton *buttons,
    const UiLayoutNode *layoutNodes);
