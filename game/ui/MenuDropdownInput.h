#pragma once

#include "ui/WindowStateActions.h"
#include "ui/GenericButtonFocus.h"

typedef struct MenuDropdownAction {
    void (*invoke)(void *userData);
    void *userData;
} MenuDropdownAction;

typedef struct MenuDropdownHeaderData {
    /* Borrow the actual relocated header fields at native +8/+12. */
    const MenuDropdownRow *const *items;
    const int16_t *count;
    /* One real C action per item, replacing the native code pointer at +4. */
    const MenuDropdownAction *actions;
} MenuDropdownHeaderData;

typedef struct MenuDropdownInputContext {
    const MenuBarState *menu;
    const MenuDropdownFocusContext *focus;
    /* Parallel backing arrays, including the opaque prefix before headers.
       Every activeHeader must refer into headerStorage. */
    const MenuBarFocusRecord *headerStorage;
    const MenuDropdownHeaderData *headerData;
    const MenuDropdownRow **currentItem; /* 0x00705720 */
    uint32_t *buttonParameter; /* 0x00D3B198 */
    uint32_t *keepOpen; /* 0x0070571C, live across the action call */
} MenuDropdownInputContext;

/* Complete00425F20. Requires the real relocated catalogue and complete C
   action bindings; raw native callback tokens are never executed. */
int32_t MenuDropdownHandleInput(
    const MenuDropdownInputContext *,
    const MenuBarFocusRecord *headers, int32_t count);
