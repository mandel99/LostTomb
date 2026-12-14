#include "ui/WindowStateActions.h"
#include "ui/MenuModeIds.h"
#include "commerce/ResourceIds.h"
#include "ui/WindowIds.h"
#include "walker/WalkerMotionIds.h"
#include "scenario/PlayerRecord.h"
#include "monuments/ProgressReports.h"
#include "simulation/CultureRatings.h"
#include "ui/GenericButtonFocus.h"
#include <stddef.h>

#include "core/StaticObjects.h"
#include "core/PercentageScale.h"
#include "building/BuildingTypeIds.h"
#include "commerce/TradeIds.h"

/* Complete C translation of Pharaoh.exe 0x00402BB0. */
void EditorMenuExit(
    uint8_t *currentWindow, uint8_t *redrawRequested)
{
    *currentWindow = WindowFrontMenu;
    *redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x004062F0. */
void BuildingInfoShowOrders(
    int32_t *ordersActive, uint8_t *redrawRequested)
{
    *ordersActive = 1;
    *redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0041D3D0. */
void WindowCheatInputShow(int32_t *returnPressed,
    uint32_t *returnWindow, uint8_t *currentWindow)
{
    *returnPressed = 0;
    *returnWindow = *currentWindow;
    *currentWindow = WindowCheatInput;
}

/* Complete C translation of Pharaoh.exe 0x00426B00. */
void CityRatingsStoreCultureLowest(
    int32_t *cultureExplanation, int32_t cultureLowest)
{
    *cultureExplanation = cultureLowest;
}

/* Complete C translation of Pharaoh.exe 0x00448CF0. */
void EventEditorBack(uint8_t returnWindow,
    uint8_t *currentWindow, uint8_t *redrawRequested)
{
    *redrawRequested = 1;
    *currentWindow = returnWindow;
}

/* Complete C translation of Pharaoh.exe 0x004260D0. */
void MenuBarClear(const MenuBarState *c)
{
    *c->hoveredItem=0;
    *c->selectedHeader=0;
    *c->activeHeader=NULL;
    *c->refreshMode=1;
    *c->redrawRequested=1;
}

/* Complete C translation of Pharaoh.exe 0x00485200. */
void GameUndoFinishBuild(uint32_t placementCursor,
    uint32_t *undoCursor, int32_t *undoTicks,
    int32_t *undoReady, uint8_t *redrawRequested)
{
    *undoReady = 1;
    *undoTicks = 500;
    *undoCursor = placementCursor;
    *redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x004CA980. */
void TooltipInvalidate(int32_t currentTick,
    int32_t *tooltipId, int32_t *tooltipTick)
{
    *tooltipId = 0;
    *tooltipTick = currentTick;
}

/* Complete C translation of Pharaoh.exe 0x00406190. */
void BuildSidebarHoverUpdate(int32_t mouseX, int32_t mouseY,
    int32_t left, int32_t top, int32_t right, int32_t bottom,
    int32_t *hovered)
{
    *hovered = mouseX >= left && mouseX < right &&
        mouseY >= top && mouseY < bottom;
}

/* Complete C translation of Pharaoh.exe 0x00521060. */
void WindowAdvisorsDrawForeground(
    int32_t *foregroundState, uint8_t *redrawRequested)
{
    if (*foregroundState < 6) {
        *foregroundState = 6;
        *redrawRequested = 1;
    }
}

/* Complete C translation of Pharaoh.exe 0x00403320. */
void SettingsChangeGameSpeed(uint32_t buttonParameter,
    uint32_t editorMode, int32_t *gameSpeed,
    uint8_t *redrawRequested)
{
    if (editorMode == EditorModeMapEditor) return;
    if (buttonParameter == 1u) *gameSpeed -= 10;
    else if (buttonParameter == 0u) *gameSpeed += 10;
    if (*gameSpeed < 10) *gameSpeed = 10;
    if (*gameSpeed > 100) *gameSpeed = 100;
    *redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x00416BA0. */
void HotkeyChangeGameSpeed(uint32_t down,
    uint8_t currentWindow, uint32_t *buttonParameter, uint32_t editorMode,
    int32_t *gameSpeed, uint8_t *redrawRequested)
{
    if (currentWindow == WindowCity) {
        *buttonParameter = down;
        SettingsChangeGameSpeed(down, editorMode, gameSpeed,
            redrawRequested);
    }
}

static uint32_t SelectWarship(CityShipSelectionState *state,
    int32_t walkerId)
{
    state->selectedWarshipId = walkerId;
    state->selectedWarshipActive = 1;
    state->redrawRequested = 1;
    state->currentWindow = WindowWarshipCommand;
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x0040B6D0. */
uint32_t CitySelectWarship(
    CityShipSelectionState *state)
{
    int32_t headIndex;
    int32_t walkerId;

    if ((state->currentWindow == WindowCity &&
         state->editorConstructionTool != BuildingNone) ||
        state->selectedGrid == 0) {
        return 0;
    }
    headIndex = state->cursorX + state->cursorY * 228 +
        state->gridStart;
    walkerId = WalkerFindLinkedType78(state->walkers,
        state->walkerHeads, headIndex);
    if (walkerId > 0 && state->walkers[walkerId].requestEventId >= 0) {
        return SelectWarship(state, walkerId);
    }
    for (int32_t i = 0; i < 8; ++i) {
        walkerId = WalkerFindLinkedType78(state->walkers,
            state->walkerHeads, headIndex + state->directionDeltas[i]);
        if (walkerId > 0 &&
            state->walkers[walkerId].requestEventId < 0) {
            return SelectWarship(state, walkerId);
        }
    }
    return 0;
}

static uint32_t SelectTransport(CityShipSelectionState *state,
    int32_t walkerId)
{
    state->selectedTransportId = walkerId;
    state->selectedTransportActive = 1;
    state->redrawRequested = 1;
    state->currentWindow = WindowTransportCommand;
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x0040B790. */
uint32_t CitySelectTransport(
    CityShipSelectionState *state)
{
    int32_t headIndex;
    int32_t walkerId;

    if ((state->currentWindow == WindowCity &&
         state->editorConstructionTool != BuildingNone) ||
        state->selectedGrid == 0) {
        return 0;
    }
    headIndex = state->cursorX + state->cursorY * 228 +
        state->gridStart;
    walkerId = WalkerFindLinkedType77(state->walkers,
        state->walkerHeads, headIndex);
    if (walkerId > 0) return SelectTransport(state, walkerId);
    for (int32_t i = 0; i < 8; ++i) {
        walkerId = WalkerFindLinkedType77(state->walkers,
            state->walkerHeads, headIndex + state->directionDeltas[i]);
        if (walkerId > 0) return SelectTransport(state, walkerId);
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00409E40. */
uint32_t OverlayMenuHandleSubmenu(
    OverlaySubmenuState *state)
{
    if (state->focusedFormation == 0 && state->focusedWalker == 0) {
        if ((int32_t)((uint32_t)state->currentTick -
            (uint32_t)state->lastFocusTick) > 500) {
            state->submenuOpen = 0;
            state->submenuCount = 0;
        }
        return 0;
    }
    state->lastFocusTick = state->currentTick;
    if (state->focusedFormation != 0) {
        state->submenuIndex = state->focusedFormation - 1;
        state->submenuOpen = state->submenuIds[state->focusedFormation];
        state->submenuCount = SubmenuItemCount(
            state->submenuRows, state->submenuOpen);
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00406B40. */
void TransportShipButton(TransportShipButtonState *state)
{
    WalkerQueryRecord *walker;
    int32_t percentage;

    const int32_t transportId = *state->transportId;

    *state->selectedTransportId = (uint32_t)transportId;
    if (transportId <= 0 || *state->inputLocked != 0u) return;
    walker = &state->walkers[transportId];
    percentage = ScaleValueToPercent(walker->hitPoints,
        walker->maximumHitPoints).value;
    if ((walker->actionState == TransportShipActionSailingToDock ||
         walker->actionState == TransportShipActionDocked) &&
        percentage <= 15) return;
    if (*state->buttonParameter == 3u &&
        (walker->actionState == TransportShipActionSailingToDock ||
         walker->actionState == TransportShipActionDocked ||
         percentage == 100)) return;
    switch (*state->buttonParameter) {
        case 0:
            walker->actionState = TransportShipActionHoldingPosition;
            *state->selectedTransportActive = 1;
            *state->currentWindow = WindowTransportCommand;
            *state->redrawRequested = 1;
            break;
        case 1:
            walker->actionState = TransportShipActionEvading;
            walker->waitTicks = 75;
            walker->transportOrder15c = 16;
            *state->selectedTransportActive = 0;
            *state->currentWindow = WindowCity;
            *state->redrawRequested = 1;
            break;
        case 2:
            walker->actionState = (uint8_t)(TransportShipActionSailingToLegion +
                (walker->transportState130 != 0u));
            *state->selectedTransportActive = 1;
            *state->currentWindow = WindowTransportCommand;
            *state->redrawRequested = 1;
            break;
        case 3:
            *state->selectedTransportActive = 0;
            state->assignBuilding(state->callbackContext,
                transportId);
            *state->currentWindow = WindowTransportCommand;
            *state->redrawRequested = 1;
            break;
        default:
            break;
    }
}

/* Complete C translation of Pharaoh.exe 0x00406E80. */
void TransportShipReturnButton(
    TransportShipButtonState *state,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int16_t *slotWalkers, int32_t selectedWalkerId,
    BuildingTileResolver resolveTile, void *resolveContext)
{
    WalkerQueryRecord *walker;
    int32_t percentage;

    const int32_t transportId = *state->transportId;

    *state->selectedTransportId = (uint32_t)transportId;
    if (transportId <= 0) return;
    walker = &state->walkers[transportId];
    percentage = ScaleValueToPercent(walker->hitPoints,
        walker->maximumHitPoints).value;
    if ((walker->actionState == TransportShipActionSailingToDock ||
         walker->actionState == TransportShipActionDocked) &&
        percentage <= 15) return;
    if (*state->buttonParameter == 4u) {
        int16_t destinationX;
        int16_t destinationY;
        const int32_t buildingId = walker->buildingId;

        if (ShipIsDocked(state->walkers, buildings,
            transportId)) return;
        /* The native callback reloads buttonParameter after the query. */
        if (*state->buttonParameter == 4u) {
            walker->actionState = TransportShipActionMoving;
            *state->selectedTransportActive = 0;
            resolveTile(resolveContext, buildings[buildingId].x,
                buildings[buildingId].y, buildings[buildingId].size,
                &destinationX, &destinationY);
            walker->sourceX = walker->x;
            walker->sourceY = walker->y;
            walker->destinationX = destinationX;
            walker->destinationY = destinationY;
            WalkerDetachSlotLink(state->walkers, slotWalkers,
                selectedWalkerId);
        }
    }
    *state->currentWindow = WindowCity;
    *state->redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x00406250. leftEdges is the native
   block 0x00F53DBC: cell 1 tests F53DC4 ([2]), cell 2 F53DC0, cell 3 F53DBC. */
void TopMenuHoverIndex(int32_t mouseX, int32_t mouseY,
    const int32_t leftEdges[3], int32_t *hovered)
{
    int32_t index;
    *hovered = 0;
    if (mouseY <= 3 || mouseY >= 18) return;
    for (index = 0; index < 3; ++index) {
        const int32_t edge = leftEdges[2 - index];
        if (mouseX > edge && mouseX < edge + 128)
            *hovered = index + 1;
    }
}

/* Complete C translation of Pharaoh.exe 0x0040C760. */
void TradeAdvisorScroll(uint32_t buttonParameter,
    int32_t itemCount, int32_t *firstVisible, uint8_t *redrawRequested)
{
    if (buttonParameter == 0u) {
        if (--*firstVisible < 1) *firstVisible = 1;
    } else {
        ++*firstVisible;
        if (*firstVisible + 13 > itemCount)
            *firstVisible = itemCount - 13;
    }
    *redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x00416B10. */
void WindowSampleMapValue(
    MapSampleState *state, int32_t sampleIndex)
{
    if (state->currentWindow == WindowLegionCommand || state->currentWindow == WindowFortLegionCommand ||
        state->currentWindow == WindowTransportCommand || state->currentWindow == WindowWarshipCommand)
        state->currentWindow = WindowCity;
    else if (state->currentWindow != WindowCity) return;
    if (sampleIndex >= 0 && sampleIndex < 5) {
        const int32_t offset = state->viewY / 2 +
            (state->viewX / 2 + state->mapBaseY) * 231 +
            state->mapBaseX;
        state->sampledValues[sampleIndex * 2] = state->mapValues[offset];
    }
}

/* Complete C translation of Pharaoh.exe 0x00426090. */
void MenuBarClose(const MenuBarState *c)
{
    *c->currentWindow=(uint8_t)*c->returnWindow;
    *c->flagDe1=2;
    *c->flagDe0=1;
    *c->hoveredItem=0;
    *c->selectedHeader=0;
    *c->activeHeader=NULL;
    *c->refreshMode=1;
    *c->redrawRequested=1;
}

/* Complete C translation of Pharaoh.exe 0x00426030. */
int32_t MenuBarSelect(const MenuBarState *c,
    const MenuBarFocusRecord *headers)
{
    if(*c->leftPressed==0 || *c->hoveredHeader<1) return 0;
    *c->hoveredItem=0;
    *c->returnWindow=*c->currentWindow;
    *c->currentWindow=WindowCityTopMenu;
    const uint32_t offsetBits=(*c->selectedHeader-1u)*16u;
    const int64_t offset=offsetBits<=INT32_MAX?(int64_t)offsetBits:
        (int64_t)offsetBits-INT64_C(0x100000000);
    *c->activeHeader=headers+(ptrdiff_t)(offset/16);
    *c->refreshMode=1;
    *c->redrawRequested=1;
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x004264D0. */
void PopupWindowOpen(PopupWindowState *state,
    uint32_t key, void (*callback)(void), uint32_t mode)
{
    state->previousWindow = state->currentWindow;
    state->popupY = state->originY + 0x50;
    state->popupX = state->originX + 0x50;
    state->currentWindow = WindowPopup;
    state->popupFlag = 0;
    state->callback = callback;
    state->callbackUsesContext = 0;
    state->callbackContext = 0;
    state->key = key;
    state->mode = mode;
    state->redrawRequested = 1;
}

void PopupWindowOpenContext(PopupWindowState *state,
    uint32_t key,void (*callback)(const void *),const void *context,uint32_t mode)
{
    PopupWindowOpen(state,key,0,mode);
    state->contextCallback=callback;
    state->callbackContext=context;
    state->callbackUsesContext=1;
}

void PopupWindowInvokeCallback(const PopupWindowState *state)
{
    if (state->callbackUsesContext)
        state->contextCallback(state->callbackContext);
    else state->callback();
}

/* Complete C translation of Pharaoh.exe 0x00426590. */
void PopUpValidationConfirm(PopupWindowState *state)
{
    state->popupFlag = 1;
    PopupWindowInvokeCallback(state);
    state->redrawRequested = 1;
    state->currentWindow = (uint8_t)state->previousWindow;
}

/* Complete C translation of Pharaoh.exe 0x004265B0. */
void PopUpValidationCancel(PopupWindowState *state)
{
    state->popupFlag = 0;
    PopupWindowInvokeCallback(state);
    state->redrawRequested = 1;
    state->currentWindow = (uint8_t)state->previousWindow;
}

/* Complete C translation of Pharaoh.exe 0x0040A6C0. */
void LaborAdvisorOpenPriority(const int32_t *categoryRecords,
    int32_t buttonParameter, int32_t *selectedCategory, int32_t *priorityLimit,
    uint8_t *currentWindow, uint8_t *redrawRequested)
{
    int32_t used = 0;
    *selectedCategory = buttonParameter;
    for (int32_t i = 0; i < LaborCategories; ++i)
        if (categoryRecords[i * LaborCategoryStride] > 0) ++used;
    *priorityLimit = used;
    if (used < 9 && categoryRecords[buttonParameter * LaborCategoryStride] == 0)
        *priorityLimit = used + 1;
    *currentWindow = WindowLaborPriority;
    *redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040A260. */
void FinanceAdvisorChangeTax(int32_t buttonParameter, int32_t *taxRate,
    void (*estimateTaxes)(void *), const LaborActionOperations *operations,
    uint8_t *redrawRequested)
{
    if (buttonParameter == 1) --*taxRate;
    else if (buttonParameter == 0) ++*taxRate;
    if (*taxRate < 0) *taxRate = 0;
    else if (*taxRate > 25) *taxRate = 25;
    estimateTaxes(operations->userData);
    operations->financeTotals(operations->userData);
    operations->financeTribute(operations->userData);
    *redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040A1D0. */
void LaborAdvisorChangeWages(int32_t buttonParameter, int32_t *wageRate,
    const LaborActionOperations *operations, uint8_t *redrawRequested)
{
    if (buttonParameter == 1) --*wageRate;
    else if (buttonParameter == 0) ++*wageRate;
    if (*wageRate < 0) *wageRate = 0;
    else if (*wageRate > 100) *wageRate = 100;
    operations->estimateWages(operations->userData);
    operations->financeTotals(operations->userData);
    operations->financeTribute(operations->userData);
    *redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040A730. */
void LaborAdvisorSetPriority(int32_t *categoryRecords,
    int32_t buttonParameter, int32_t selectedCategory, int32_t order[9],
    const LaborActionOperations *operations, uint8_t *currentWindow,
    uint8_t *redrawRequested)
{
#define PRIORITY(i) categoryRecords[(i) * LaborCategoryStride]
    int32_t direction;
    const int32_t old = PRIORITY(selectedCategory);
    *currentWindow = WindowAdvisors;
    *redrawRequested = 1;
    if (old == buttonParameter) return;
    if (old == 0 && buttonParameter != 0) direction = 1;
    else if (old != 0 && buttonParameter == 0) direction = -1;
    else direction = old >= buttonParameter ? 1 : -1;
    PRIORITY(selectedCategory) = buttonParameter;
    for (int32_t i = 0; i < 9; ++i) order[i] = i;
    for (int32_t pass = 0; pass < 9; ++pass) {
        for (int32_t i = 1; i < 9; ++i) {
            const int32_t current = order[i], previous = order[i - 1];
            const int32_t currentPriority = PRIORITY(current);
            if (currentPriority == 0) continue;
            const int32_t previousPriority = PRIORITY(previous);
            int32_t swap = previousPriority == 0 || previousPriority > currentPriority;
            if (previousPriority == currentPriority)
                swap = (selectedCategory == current && direction == 1) ||
                    (selectedCategory == previous && direction == -1);
            if (swap) {
                order[i - 1] = current;
                order[i] = previous;
            }
        }
    }
    for (int32_t i = 0; i < 9; ++i)
        if (PRIORITY(order[i]) != 0) PRIORITY(order[i]) = i + 1;
#undef PRIORITY
    operations->allocateCategories(operations->userData);
    operations->rebuildShares(operations->userData);
    operations->noOperation(operations->userData);
    operations->noOperation(operations->userData);
    operations->assignBuildings(operations->userData);
}

/* Request page dialog actions: complete C translations of the native bodies named
   at each function. PLAYER() names a field of the current player record. */
#define PLAYER(f) (((ScenarioPlayerRuntime *)(void *)c->player)->f)
static int32_t ReqAdd(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }
void RequestOpenDonate(const RequestDialogContext *c)
{
    *c->currentWindow = WindowDonate;
    if (PLAYER(donationAmount) > PLAYER(personalSavings)) PLAYER(donationAmount) = PLAYER(personalSavings);
    *c->redrawRequested = 1;
}
void RequestOpenSalary(const RequestDialogContext *c)
{
    if (PLAYER(salaryEnabled) == 0) return;
    if (c->buttonParameter == 0) { *c->currentWindow = WindowSalary; *c->redrawRequested = 1; return; }
    if (c->titlePanel != NULL) c->titlePanel(c->userData);
    *c->currentWindow = WindowSalaryFromInfo;
    *c->redrawRequested = 1;
}
void RequestOpenGift(const RequestDialogContext *c)
{
    *c->currentWindow = WindowGift;
    if (PLAYER(giftChoice) == 2 && PLAYER(giftCost[2]) > PLAYER(personalSavings)) PLAYER(giftChoice) = 1;
    if (PLAYER(giftChoice) == 1 && PLAYER(giftCost[1]) > PLAYER(personalSavings)) PLAYER(giftChoice) = 0;
    *c->redrawRequested = 1;
}
void RequestSalaryBack(const RequestDialogContext *c)
{
    if (*c->currentWindow == WindowSalary) *c->currentWindow = WindowAdvisors;
    else if (*c->currentWindow == WindowSalaryFromInfo) *c->currentWindow = WindowBuildingInfo;
    *c->redrawRequested = 1;
}
void RequestSetSalary(const RequestDialogContext *c)
{
    if (PLAYER(countdownValue) > 0) return;
    PLAYER(rankClamped) = c->buttonParameter;
    PLAYER(salary) = c->rateValues[c->buttonParameter];
    c->estimateSalary(c->userData);
    c->kingdomExplanation(c->userData);
    *c->redrawRequested = 1;
    *c->currentWindow = *c->currentWindow == WindowSalary ? WindowAdvisors : WindowBuildingInfo;
}
void RequestDonate(const RequestDialogContext *c)
{
    PLAYER(treasury) = ReqAdd(PLAYER(treasury), PLAYER(donationAmount));
    PLAYER(carriedIncomeCurrentYear) = (uint32_t)ReqAdd((int32_t)PLAYER(carriedIncomeCurrentYear), PLAYER(donationAmount));
    PLAYER(personalSavings) = (int32_t)((uint32_t)PLAYER(personalSavings) - (uint32_t)PLAYER(donationAmount));
    c->financeTotals(c->userData);
    c->financeTribute(c->userData);
    *c->currentWindow = WindowAdvisors;
    *c->redrawRequested = 1;
}
void RequestDonationAmount(const RequestDialogContext *c)
{
    static const int32_t amounts[5] = {0, 500, 2000, 5000, 1000000};
    if (c->buttonParameter >= 0 && c->buttonParameter <= 4)
        PLAYER(donationAmount) = amounts[c->buttonParameter];
    if (PLAYER(donationAmount) > PLAYER(personalSavings)) PLAYER(donationAmount) = PLAYER(personalSavings);
    if (PLAYER(donationAmount) < 0) PLAYER(donationAmount) = 0;
    *c->redrawRequested = 1;
}
void RequestDonationStep(const RequestDialogContext *c)
{
    if (c->buttonParameter == 1) PLAYER(donationAmount) = ReqAdd(PLAYER(donationAmount), -10);
    else if (c->buttonParameter == 0) PLAYER(donationAmount) = ReqAdd(PLAYER(donationAmount), 10);
    if (PLAYER(donationAmount) > PLAYER(personalSavings)) PLAYER(donationAmount) = PLAYER(personalSavings);
    if (PLAYER(donationAmount) < 0) PLAYER(donationAmount) = 0;
    *c->redrawRequested = 1;
}
void RequestSelectGift(const RequestDialogContext *c)
{
    const int32_t p = c->buttonParameter;
    if (p >= 1 && p <= 3 && PLAYER(giftCost[p - 1]) > PLAYER(personalSavings)) return;
    PLAYER(giftChoice) = ReqAdd(p, -1);
    *c->redrawRequested = 1;
}
void RequestSendGift(const RequestDialogContext *c)
{
    if (PLAYER(giftCost[0]) > PLAYER(personalSavings)) return;
    RequestApplyGift(c);
    *c->currentWindow = WindowAdvisors;
    *c->redrawRequested = 1;
}
void RequestApplyGift(const RequestDialogContext *c)
{
    const int32_t gift = PLAYER(giftChoice);
    const int32_t cost = gift == 0 ? PLAYER(giftCost[0]) : gift == 1 ? PLAYER(giftCost[1]) :
        PLAYER(giftCost[2]);
    if (cost > PLAYER(personalSavings)) return;
    /* 0x004E96C0 by gifts already sent this year (+0x4560, set to sent+1) and size. */
    static const int8_t bonus[4][3] = {{3, 5, 10}, {1, 3, 5}, {0, 1, 3}, {0, 0, 1}};
    const int32_t sent = PLAYER(giftCount);
    const int32_t row = sent <= 0 ? 0 : sent;
    if (row <= 3) {
        PLAYER(giftCount) = row + 1;
        if (gift >= 0 && gift <= 2) CityRatingsChangeKingdom(c->kingdomRating, bonus[row][gift]);
    }
    PLAYER(giftSent) = 0;
    if (gift >= 0 && gift <= 2) PLAYER(giftNameIndex[gift]) = ReqAdd(PLAYER(giftNameIndex[gift]), 1);
    for (int32_t i = 0; i < 3; ++i) if (PLAYER(giftNameIndex[i]) >= 4) PLAYER(giftNameIndex[i]) = 0;
    PLAYER(personalSavings) = (int32_t)((uint32_t)PLAYER(personalSavings) - (uint32_t)cost);
}
void RequestDialogBack(const RequestDialogContext *c)
{
    *c->currentWindow = WindowAdvisors;
    *c->redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040CF20: an unfinished monument
   (progress below 100) centres the city view on it. The player's monument
   list is +0x473C; the building type selects the progress check. */
void MonumentAdvisorGoto(const MonumentGotoContext *c)
{
    int32_t building, type, gridOffset, progress = 0;
    int16_t word;
    PyramidProgressReport report;
    building = ((const ScenarioPlayerRuntime *)(const void *)c->player)->monumentBuildingIds[c->buttonParameter];
    const BuildingTypeRecord *const b =
        (const BuildingTypeRecord *)(const void *)c->buildings + building;
    type = b->buildingType;
    void *const u = c->userData;
    switch (type) {
    case Pyramid: c->pyramidReport(u, building, (uint8_t *)&report); progress = report.percent; break;
    case SmallObelisk: case LargeObelisk: progress = b->pyramidWorkPhase; break;
    case Sphinx: word = ((const ScenarioPlayerRuntime *)(const void *)c->player)->sphinxStage; progress = word >= 16 ? 100 : 0; break;
    case SunTemple: progress = c->sunTempleProgress(u, building, 0); break;
    case Mausoleum: progress = c->mausoleumProgress(u, building, 0); break;
    case AlexandriaLibrary: progress = c->libraryProgress(u, building, 0); break;
    case Caesareum: progress = c->caesareumProgress(u, building, 0); break;
    case Lighthouse: progress = c->lighthouseProgress(u, building, 0); break;
    case SmallRoyalTomb: progress = c->smallTombProgress(u, building, 0); break;
    case AbuSimbel: progress = c->abuSimbelProgress(u, building, 0); break;
    case MediumRoyalTomb: progress = c->mediumTombProgress(u, building, 0); break;
    case LargeRoyalTomb: progress = c->largeTombProgress(u, building, 0); break;
    case GrandRoyalTomb: progress = c->grandTombProgress(u, building, 0); break;
    default: return;
    }
    if (progress >= 100) return;
    gridOffset = b->gridOffset;
    c->focusTile(u, gridOffset);
    *c->currentWindow = WindowCity;
    *c->redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040ACE0: the selected rating. */
void RatingsAdvisorSelect(uint8_t *player, int32_t buttonParameter,
    uint8_t *redrawRequested)
{
    *redrawRequested = 1;
    ((ScenarioPlayerRuntime *)(void *)player)->selectedRating = buttonParameter;
}
/* Complete C translation of Pharaoh.exe 0x00559860: the resource list filter byte. */
void ResourceAdvisorToggleFilter(uint8_t *player, uint8_t *redrawRequested)
{
    *redrawRequested = 1;
    ScenarioPlayerRuntime *const record = (ScenarioPlayerRuntime *)(void *)player;
    record->resourceListFilter = (uint8_t)(record->resourceListFilter == 0);
}

void FestivalSelectGod(const FestivalDialogContext *c)
{
    if (c->godsEnabled[c->buttonParameter] != 0) PLAYER(festivalGodChoice) = c->buttonParameter;
    *c->redrawRequested = 1;
}
void FestivalSelectSize(const FestivalDialogContext *c)
{
    if (PLAYER(treasury) <= -5000) return;
    if (PLAYER(festivalGrandUnavailable) != 0 && c->buttonParameter == 3) return; /* grand unavailable */
    if (PLAYER(festivalSquareX) == -1 || PLAYER(festivalSquareY) == -1) return; /* festival square */
    PLAYER(festivalSizeChoice) = c->buttonParameter;
    *c->festivalCostStep = c->buttonParameter * 10;
    *c->redrawRequested = 1;
}
void FestivalHoldAction(const FestivalDialogContext *c)
{
    if (PLAYER(treasury) <= -5000) return;
    const int32_t size = PLAYER(festivalSizeChoice);
    PLAYER(festivalGod) = PLAYER(festivalGodChoice);
    PLAYER(festivalSize) = size;
    PLAYER(festivalMonthsLeft) = size == 1 ? 2 : size == 2 ? 3 : 4;
    if (PLAYER(festivalWaitA) == 0) PLAYER(festivalWaitA) = 12;
    else if (PLAYER(festivalWaitB) == 0) PLAYER(festivalWaitB) = 12;
    else PLAYER(festivalMonthsLeft) += PLAYER(festivalWaitA);
    const int32_t cost = size == 1 ? PLAYER(festivalSmallCost) : size == 2 ? PLAYER(festivalLargeCost) : PLAYER(festivalGrandCost);
    PLAYER(treasury) -= cost;
    PLAYER(specialExpensesCurrentYear) += (uint32_t)cost;
    if (size == 3 && c->withdrawCity != NULL)
        c->withdrawCity(c->userData, c->currentPlayer, Beer, PLAYER(festivalGrandBeer));
    *c->currentWindow = (uint8_t)(c->secondaryParameter != 0 ? WindowBuildingInfo : WindowAdvisors);
    *c->redrawRequested = 1;
}
void FestivalBackAction(const FestivalDialogContext *c)
{
    *c->redrawRequested = 1;
    *c->currentWindow = (uint8_t)(c->secondaryParameter != 0 ? WindowBuildingInfo : WindowAdvisors);
}

#define RESOURCE_SETTING(f) (((ScenarioPlayerRuntime *)(void *)c->player)->f[c->resource])
void ResourceSettingsToggleIndustry(const ResourceSettingsActionContext *c)
{
    const int32_t i = c->resource == Straw ? 1 : c->resource;
    if (c->industryTotal[i] > 0) RESOURCE_SETTING(resourcePermissions) = (int16_t)(RESOURCE_SETTING(resourcePermissions) == 0);
}
static void TradeAmountFromKeep(const ResourceSettingsActionContext *c)
{
    c->exportKeepUpdate(c->userData);
    RESOURCE_SETTING(tradeAmountHundreds) = (int16_t)(c->exportKeep[c->resource] / 100);
}
static void TradeWarning(const ResourceSettingsActionContext *c, int32_t title, int32_t body)
{
    c->selectText(c->userData, 5, title);
    c->selectTextSecondary(c->userData, 5, body);
    (void)c->messageBox(c->userData, *c->currentText, *c->secondaryText, 0);
}
void ResourceSettingsImport(const ResourceSettingsActionContext *c)
{
    if (!c->potentialImport(c->userData, c->resource)) {
        TradeWarning(c, 0x70, 0x71);
        return;
    }
    if (!c->canImport(c->userData, c->resource)) {
        TradeWarning(c, 0x74, 0x76);
        return;
    }
    switch (RESOURCE_SETTING(tradeStatus)) {
    case TradeStatusImport: RESOURCE_SETTING(tradeStatus) = TradeStatusNone; break;
    case TradeStatusImportAsNeeded: RESOURCE_SETTING(tradeStatus) = TradeStatusImport; TradeAmountFromKeep(c); break;
    case TradeStatusNone: case TradeStatusExport: case TradeStatusExportSurplus: RESOURCE_SETTING(tradeStatus) = TradeStatusImportAsNeeded; break;
    default: break;
    }
}
void ResourceSettingsExport(const ResourceSettingsActionContext *c)
{
    if (!c->potentialExport(c->userData, c->resource)) {
        TradeWarning(c, 0x72, 0x73);
        return;
    }
    if (!c->canExport(c->userData, c->resource)) {
        TradeWarning(c, 0x74, 0x75);
        return;
    }
    switch (RESOURCE_SETTING(tradeStatus)) {
    case TradeStatusExport: RESOURCE_SETTING(tradeStatus) = TradeStatusNone; break;
    case TradeStatusExportSurplus: RESOURCE_SETTING(tradeStatus) = TradeStatusExport; TradeAmountFromKeep(c); break;
    case TradeStatusNone: case TradeStatusImport: case TradeStatusImportAsNeeded: RESOURCE_SETTING(resourceStockpiled) = 0; RESOURCE_SETTING(tradeStatus) = TradeStatusExportSurplus; break;
    default: break;
    }
}
/* 0x00559C60: clamp to 0..limit; resources 10..30 use table 559CAC, others 15000. */
static int32_t TradeAmountLimit(int32_t resource, int32_t amount)
{
    static const uint8_t kind[21] = {0,2,1,2,2,2,2,2,2,2,2,2,2,2,1,1,1,2,0,2,1};
    static const int32_t limit[3] = {10000, 30000, 15000};
    if (amount < 0) return 0;
    const int32_t l = (uint32_t)(resource - 10) <= 20u ? limit[kind[resource - 10]] : 15000;
    return amount > l ? l : amount;
}
void ResourceSettingsAmount(const ResourceSettingsActionContext *c)
{
    if (c->buttonParameter == 1) --RESOURCE_SETTING(tradeAmountHundreds);
    else if (c->buttonParameter == 0) ++RESOURCE_SETTING(tradeAmountHundreds);
    RESOURCE_SETTING(tradeAmountHundreds) = (int16_t)(TradeAmountLimit(c->resource, RESOURCE_SETTING(tradeAmountHundreds) * 100) / 100);
}
void ResourceSettingsStockpile(const ResourceSettingsActionContext *c)
{
    if (RESOURCE_SETTING(resourceStockpiled) != 0) RESOURCE_SETTING(resourceStockpiled) = 0;
    else {
        RESOURCE_SETTING(resourceStockpiled) = 1;
        if (RESOURCE_SETTING(tradeStatus) == TradeStatusExport || RESOURCE_SETTING(tradeStatus) == TradeStatusExportSurplus) RESOURCE_SETTING(tradeStatus) = TradeStatusNone;
    }
    *c->redrawRequested = 1;
}
/* Complete C translation of Pharaoh.exe 0x005598F0: none, import, export in
   turn, skipping a direction the resource cannot trade; export clears the
   stockpile flag. */
void ResourceSettingsCycleTrade(const ResourceSettingsActionContext *c)
{
    RESOURCE_SETTING(tradeStatus) = (int16_t)(RESOURCE_SETTING(tradeStatus) + 1);
    if (RESOURCE_SETTING(tradeStatus) >= TradeStatusImportAsNeeded) RESOURCE_SETTING(tradeStatus) = TradeStatusNone;
    if (RESOURCE_SETTING(tradeStatus) == 1 && !c->canImport(c->userData, c->resource))
        RESOURCE_SETTING(tradeStatus) = TradeStatusExport;
    if (RESOURCE_SETTING(tradeStatus) != TradeStatusExport) return;
    if (!c->canExport(c->userData, c->resource)) RESOURCE_SETTING(tradeStatus) = TradeStatusNone;
    RESOURCE_SETTING(resourceStockpiled) = 0;
}
#undef RESOURCE_SETTING
#undef PLAYER

void ResourceAdvisorSelect(const ResourceSelectContext *c)
{
    const int32_t scroll = ((const ScenarioPlayerRuntime *)(const void *)c->player)->resourceScroll;
    const int32_t resource = c->resourceList[scroll + c->buttonParameter];
    *c->resource = resource;
    (void)c->tradeStatusUpdate(c->userData, resource);
    *c->currentWindow = WindowResourceSettings;
    *c->redrawRequested = 1;
}

void ResourceSettingsReturn(const ResourceSelectContext *c)
{
    c->enterCity(c->userData);
    *c->redrawRequested = 1;
}
