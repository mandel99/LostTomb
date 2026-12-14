#include "ui/MenuDropdownInput.h"
#include "ui/WindowIds.h"

#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(MenuDropdownRow) == 16, "native menu item stride");
_Static_assert(sizeof(MenuBarFocusRecord) == 16, "native header stride");

static ptrdiff_t NativeItemOffset(uint32_t index)
{
    const uint32_t bits = index * UINT32_C(16) - UINT32_C(16);
    const int64_t bytes = bits <= INT32_MAX ? (int64_t)bits :
        (int64_t)bits - INT64_C(0x100000000);
    return (ptrdiff_t)(bytes / 16);
}

int32_t MenuDropdownHandleInput(
    const MenuDropdownInputContext *context,
    const MenuBarFocusRecord *headers, int32_t count)
{
    const MenuBarState *const menu = context->menu;
    const uint8_t clicked = *menu->leftPressed;
    *context->keepOpen = 0;

    if (clicked != 0) {
        const uint32_t row = *menu->hoveredItem;
        if (row == 0) {
            MenuBarClose(menu);
            return 1;
        }
        const uint8_t returnWindow = (uint8_t)*menu->returnWindow;
        const MenuBarFocusRecord *const header = *menu->activeHeader;
        *menu->menuRedrawMode = 1;
        *menu->menuRedraw = 1;
        *menu->currentWindow = returnWindow;
        const MenuDropdownHeaderData *const data =
            context->headerData + (header - context->headerStorage);
        const ptrdiff_t offset = NativeItemOffset(row);
        const MenuDropdownRow *const item = *data->items + offset;
        *context->currentItem = item;
        memcpy(context->buttonParameter, item->parameter,
            sizeof(*context->buttonParameter));
        const MenuDropdownAction *const action = data->actions + offset;
        /* A NULL invoke is a row whose real C owner is not bound in this host
           yet; it is skipped rather than called through a missing pointer. */
        if (action->invoke != NULL) action->invoke(action->userData);
        if (*context->keepOpen != 1) {
            MenuBarClear(menu);
            return 1;
        }
        *menu->redrawRequested = 1;
        *menu->refreshMode = 1;
        *menu->currentWindow = WindowCityTopMenu;
        return 1;
    }

    const int32_t hit = MenuBarFocus(headers, count,
        *context->focus->cursorX, *context->focus->cursorY);
    if ((uint32_t)hit != *menu->selectedHeader && hit != 0) {
        *menu->selectedHeader = (uint32_t)hit;
        *menu->menuRedrawMode = 1;
        *menu->menuRedraw = 1;
        const MenuBarFocusRecord *const header =
            headers + NativeItemOffset((uint32_t)hit);
        *menu->hoveredItem = 0;
        *menu->activeHeader = header;
        *menu->refreshMode = 1;
        *menu->redrawRequested = 1;
    }
    const MenuBarFocusRecord *const header = *menu->activeHeader;
    const MenuDropdownHeaderData *const data =
        context->headerData + (header - context->headerStorage);
    const int32_t y = header->top;
    const int32_t x = header->left;
    const int32_t itemCount = *data->count;
    const MenuDropdownRow *const items = *data->items;
    *menu->hoveredItem = (uint32_t)MenuDropdownFocus(context->focus,
        items, itemCount, x, y);
    return 0;
}
