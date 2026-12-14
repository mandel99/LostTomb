#include "ui/EmpireHitTesting.h"
#include "commerce/ResourceIds.h"
#include "runtime/MouseUpdate.h"
#include "core/MemoryFill.h"
#include "core/MemoryStrings.h"
#include "commerce/EmpireQueries.h"

#include <stddef.h>

enum { HitPadding = 8, NearbyDistance = 30, ObjectDistance = 10000 };

_Static_assert(sizeof(EmpireHitObject) == 0x62 &&
    offsetof(EmpireHitObject, inUse) == 1 &&
    offsetof(EmpireHitObject, x) == 4 &&
    offsetof(EmpireHitObject, width) == 8 &&
    offsetof(EmpireHitObject, expandedX) == 20,
    "native empire object hit-test layout");
_Static_assert(sizeof(EmpireEventMarker) == 20 &&
    offsetof(EmpireEventMarker, x) == 4,
    "native empire event-marker layout");

static int32_t AddCoordinate(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left + (uint32_t)right);
}

static int32_t EmpireTooltipTraded(
    const EmpireTradeTooltipView *view, int32_t object,
    int32_t resource, int32_t bought)
{
    uint32_t trades = bought != 0 ?
        EmpireObjectCityBuysResource(
            view->objects, object, (uint32_t)resource) :
        EmpireObjectCitySellsResource(
            view->objects, object, (uint32_t)resource);
    return trades != 0u && EmpireCityHasTradeLimit(
        view->cities, view->routeLimits, view->selectedCity, resource,
        view->raBonus, view->raPenalty, view->raMinorPenalty);
}

static int32_t EmpireTooltipRowResource(
    const EmpireTradeTooltipView *view, int32_t object,
    int32_t left, int32_t y, int32_t bought)
{
    int32_t resource;
    *view->textWidth = 0;
    for (resource = Grain; resource < 36; ++resource) {
        if (!EmpireTooltipTraded(view, object, resource, bought)) continue;
        if (MouseInsideRect(view->mouseX, view->mouseY,
            *view->textWidth + left, y, 19, 17)) return resource;
        *view->textWidth += 32;
    }
    return 0;
}

static int32_t EmpireTooltipColumnResource(
    const EmpireTradeTooltipView *view, int32_t object,
    int32_t left, int32_t y, int32_t bought)
{
    int32_t resource;
    int32_t column = 0;
    int32_t count = 0;
    for (resource = Grain; resource < 36; ++resource) {
        if (!EmpireTooltipTraded(view, object, resource, bought)) continue;
        if (MouseInsideRect(view->mouseX, view->mouseY,
            column * 135 + left, y, 26, 26)) return resource;
        ++column;
        if ((++count & 1) == 0) {
            column = 0;
            y += 20;
        }
    }
    return 0;
}

/* Complete mapped-callee C translation of Pharaoh.exe 0x004C9340. */
int32_t EmpireTradeTooltipResource(
    const EmpireTradeTooltipView *view, uint8_t *bought)
{
    const int32_t object = view->selectedObject - 1;
    const EmpireCityRecord *city = &view->cities[view->selectedCity];
    const int32_t baseX = (view->screenWidth - 500) / 2;
    int32_t y;
    int32_t resource;
    if (city->kind != EmpireCityPharaohTrade && city->kind != EmpireCityEgyptianTrade && city->kind != EmpireCityForeignTrade) return 0;
    y = view->screenHeight - 108;
    if (city->isOpen == 0u) {
        resource = EmpireTooltipRowResource(
            view, object, baseX + 100, y + 28, 0);
        if (resource != ResourceNone) {
            *bought = 0;
            return resource;
        }
        resource = EmpireTooltipRowResource(
            view, object, baseX + 100, y + 50, 1);
        if (resource != ResourceNone) {
            *bought = 1;
            return resource;
        }
        return 0;
    }
    y += 15;
    resource = EmpireTooltipColumnResource(view, object, baseX, y, 0);
    if (resource != ResourceNone) {
        *bought = 0;
        return resource;
    }
    resource = EmpireTooltipColumnResource(
        view, object, baseX + 280, y, 1);
    if (resource != ResourceNone) {
        *bought = 1;
        return resource;
    }
    return 0;
}

static int32_t TradePriceTooltipResource(
    const EmpireTradeTooltipView *view, int32_t object,
    const GenericButton *rows, int32_t bought)
{
    int32_t resource;
    int32_t row = 0;
    for (resource = Grain; resource < 36; ++resource) {
        uint32_t trades = bought != 0 ?
            EmpireObjectCityBuysResource(
                view->objects, object, (uint32_t)resource) :
            EmpireObjectCitySellsResource(
                view->objects, object, (uint32_t)resource);
        if (trades == 0u) continue;
        if (MouseInsideRect(view->mouseX, view->mouseY,
            rows[row].bounds.left + 223,
            rows[row].bounds.top + view->screenHeight - 114,
            26, 26)) return resource;
        ++row;
    }
    return 0;
}

/* Complete mapped-callee C translation of Pharaoh.exe 0x004C95D0. */
int32_t EditorTradePricesTooltipResource(
    const EmpireTradeTooltipView *view,
    const GenericButton ourCitySoldRows[8],
    const GenericButton tradeRows[16], uint8_t *bought)
{
    const int32_t object = view->selectedObject;
    const uint8_t type = view->objects[object].cityType;
    int32_t resource;
    if (type != 1u && type != 3u && type != EmpireCityForeignTrade) {
        if (type == EmpireCityOurs) {
            resource = TradePriceTooltipResource(
                view, object, ourCitySoldRows, 0);
            if (resource != ResourceNone) {
                *bought = 1;
                return resource;
            }
        }
        return 0;
    }
    resource = TradePriceTooltipResource(view, object, tradeRows, 0);
    if (resource != ResourceNone) {
        *bought = 0;
        return resource;
    }
    resource = TradePriceTooltipResource(view, object, tradeRows + 8, 1);
    if (resource != ResourceNone) {
        *bought = 1;
        return resource;
    }
    return 0;
}

static int32_t SubtractCoordinate(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left - (uint32_t)right);
}

static int32_t AxisDistance(int32_t point, int32_t center)
{
    return point >= center ? SubtractCoordinate(point, center) :
        SubtractCoordinate(center, point);
}

static int32_t RecordDistance(const EmpireHitTestView *view,
    int32_t x, int32_t y, int32_t centerX, int32_t centerY)
{
    const int32_t dx = AxisDistance(x, centerX);
    const int32_t dy = AxisDistance(y, centerY);
    *view->distanceX = dx;
    *view->distanceY = dy;
    return dx >= dy ? dx : dy;
}

static int32_t FindObject(const EmpireHitTestView *view,
    int32_t x, int32_t y, int32_t bestDistance,
    volatile int32_t *objectId)
{
    int32_t index;
    *objectId = 0;
    for (index = 0; index < EmpireObjectCount; ++index) {
        const volatile EmpireHitObject *object = &view->objects[index];
        int32_t left;
        int32_t top;
        int32_t distance;
        if (object->inUse == 0u) break;
        if (*view->expandedLayout != 0) {
            left = object->expandedX;
            top = object->expandedY;
        } else {
            left = object->x;
            top = object->y;
        }
        if (x < SubtractCoordinate(left, HitPadding) ||
            x >= AddCoordinate(AddCoordinate(left, object->width), HitPadding) ||
            y < SubtractCoordinate(top, HitPadding) ||
            y >= AddCoordinate(AddCoordinate(top, object->height), HitPadding))
            continue;
        distance = RecordDistance(view, x, y,
            AddCoordinate(left, object->width / 2),
            AddCoordinate(top, object->height / 2));
        if (distance < bestDistance) {
            bestDistance = distance;
            *objectId = index + 1;
        }
    }
    return bestDistance;
}

/* Complete C translation of Pharaoh.exe 0x00407870. */
int32_t EmpirePickObjectOnRightPress(
    const EmpireHitTestView *view)
{
    int32_t objectId;
    int32_t mouseX;
    int32_t mouseY;
    int32_t insetX;
    int32_t insetY;
    if (*view->rightWentDown == 0u) return 0;
    mouseX = *view->mouseX;
    insetX = *view->horizontalInset;
    if (mouseX < insetX || mouseX >=
        SubtractCoordinate(*view->windowWidth,
            AddCoordinate(insetX, insetX))) return 0;
    mouseY = *view->mouseY;
    insetY = *view->topInset;
    if (mouseY < insetY || mouseY >= SubtractCoordinate(
        SubtractCoordinate(*view->windowHeight, *view->bottomInset),
        insetY)) return 0;
    (void)FindObject(view,
        AddCoordinate(SubtractCoordinate(*view->scrollX, insetX), mouseX),
        AddCoordinate(SubtractCoordinate(*view->scrollY, insetY), mouseY),
        ObjectDistance, &objectId);
    *view->redrawRequested = 1;
    return objectId;
}

/* Complete C translation of Pharaoh.exe 0x00407A10. */
void EmpireFindNearestTarget(const EmpireHitTestView *view,
    volatile int32_t *objectId, volatile int32_t *eventMarkerIndex)
{
    int32_t bestDistance = FindObject(view,
        AddCoordinate(SubtractCoordinate(*view->mouseX,
            *view->horizontalInset), *view->scrollX),
        AddCoordinate(SubtractCoordinate(*view->mouseY,
            *view->topInset), *view->scrollY),
        NearbyDistance, objectId);
    int32_t index;
    *eventMarkerIndex = -1;
    for (index = 0; index < *view->markerCount; ++index) {
        const volatile EmpireEventMarker *marker = &view->markers[index];
        const int32_t distance = RecordDistance(view,
            *view->mouseX, *view->mouseY,
            AddCoordinate(marker->x, marker->width / 2),
            AddCoordinate(marker->y, marker->height / 2));
        if (distance < bestDistance) {
            bestDistance = distance;
            *objectId = 0;
            *eventMarkerIndex = index;
        }
    }
}

/* 0x0052DAC0: the object both sells and buys `resource` and the selected city
   (0x00784F18) has a trade limit for it. */
uint8_t EmpireObjectResourceSoldAndBought(
    const EmpireTradeTooltipView *view, int32_t object, int32_t resource)
{
    return EmpireObjectCitySellsResource(view->objects, object, (uint32_t)resource) != 0 &&
        EmpireObjectCityBuysResource(view->objects, object, (uint32_t)resource) != 0 &&
        EmpireCityHasTradeLimit(view->cities, view->routeLimits, view->selectedCity,
            resource, view->raBonus, view->raPenalty, view->raMinorPenalty);
}

/* 0x00442540: clear an in-use object and shift the following in-use objects of
   the 200-entry table (0x0077F748) down by one. */
void EmpireHitObjectRemove(EmpireHitObject objects[200], int32_t index)
{
    if (objects[index].inUse == 0) {
        return;
    }
    MemoryFillBytes((uint32_t *)(void *)&objects[index], sizeof objects[index], 0);
    for (int32_t i = index + 1; i - 1 < 199; ++i) {
        if (objects[i].inUse == 0) {
            return;
        }
        MemoryCopyForwardWords8(&objects[i], &objects[i - 1], (int)sizeof objects[i]);
        MemoryFillBytes((uint32_t *)(void *)&objects[i], sizeof objects[i], 0);
    }
}
