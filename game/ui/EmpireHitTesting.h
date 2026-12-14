#pragma once

#include <stdint.h>
#include "commerce/EmpireQueries.h"
#include "ui/GenericButtonInput.h"

typedef struct EmpireHitObject {
    uint8_t type;
    uint8_t inUse;
    uint8_t animationFrame;
    uint8_t reserved;
    int16_t x;
    int16_t y;
    int16_t width;
    int16_t height;
    uint8_t reserved2[8];
    int16_t expandedX;
    int16_t expandedY;
    uint8_t reserved3, textId, reserved4, cityStateByte;
    uint8_t reserved5[0x62 - 0x1c];
} EmpireHitObject;

typedef struct EmpireEventMarker {
    int32_t eventId;
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
} EmpireEventMarker;

typedef struct EmpireHitTestView {
    const volatile uint8_t *rightWentDown;
    const volatile int32_t *mouseX;
    const volatile int32_t *mouseY;
    const volatile int32_t *windowWidth;
    const volatile int32_t *windowHeight;
    const volatile int32_t *horizontalInset;
    const volatile int32_t *topInset;
    const volatile int32_t *bottomInset;
    const volatile int32_t *scrollX;
    const volatile int32_t *scrollY;
    const volatile int32_t *expandedLayout;
    const volatile EmpireHitObject *objects;
    const volatile EmpireEventMarker *markers;
    const volatile int32_t *markerCount;
    volatile int32_t *distanceX;
    volatile int32_t *distanceY;
    volatile uint8_t *redrawRequested;
} EmpireHitTestView;

typedef struct EmpireTradeTooltipView {
    /* Empire map: objects 0x0077F748, selected object 0x00784F14.
       The editor price tooltip uses the editor selection 0x0077591C. */
    const EmpireObjectRecord *objects; /* 0x0077F748 */
    const EmpireCityRecord *cities; /* 0x0077DE00 */
    const EmpireTradeAmounts *routeLimits;
    int32_t selectedObject; /* 0x00784F14 */
    int32_t selectedCity; /* 0x00784F18 */
    int32_t screenWidth; /* 0x00E38DB0 */
    int32_t screenHeight; /* 0x00E38DAC */
    int32_t mouseX; /* 0x00E38E34 */
    int32_t mouseY; /* 0x00E38E30 */
    int16_t raBonus;
    int16_t raPenalty;
    int16_t raMinorPenalty;
    int32_t *textWidth; /* 0x00E20778 */
} EmpireTradeTooltipView;

int32_t EmpirePickObjectOnRightPress(
    const EmpireHitTestView *view);
void EmpireFindNearestTarget(const EmpireHitTestView *view,
    volatile int32_t *objectId, volatile int32_t *eventMarkerIndex);
int32_t EmpireTradeTooltipResource(
    const EmpireTradeTooltipView *view, uint8_t *bought);
int32_t EditorTradePricesTooltipResource(
    const EmpireTradeTooltipView *view,
    const GenericButton ourCitySoldRows[8], /* 0x005C3EC0 */
    const GenericButton tradeRows[16], uint8_t *bought); /* 0x005C4048 */

/* Complete typed C translations of Pharaoh.exe entries. */
uint8_t EmpireObjectResourceSoldAndBought(
    const EmpireTradeTooltipView *view, int32_t object, int32_t resource); /* 0x0052DAC0 */
void EmpireHitObjectRemove(EmpireHitObject objects[200],
    int32_t index);                                                              /* 0x00442540 */
