#include "ui/WindowProcedureKeys.h"
#include "building/BuildingTypeIds.h"
#include "rendering/OverlayIds.h"
#include "ui/AdvisorIds.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "ui/WindowIds.h"
#include "military/FormationIds.h"
#include "walker/WalkerTypeIds.h"

_Static_assert(offsetof(NativeLegionRecord, strengthClass) == 0x04 &&
    offsetof(NativeLegionRecord, movementMode) == 0x2a &&
    offsetof(NativeLegionRecord, previousMovementMode) == 0x62 &&
    offsetof(NativeLegionRecord, alternateOrder) == 0x77 &&
    offsetof(NativeLegionRecord, moveOrderActive) == 0x7e &&
    sizeof(NativeLegionRecord) == 0x90, "legion record layout");
_Static_assert(offsetof(BuildingTypeRecord, buildingType) == 0x10,
    "building type offset");

/* 0x00414D68: this window passes only mouse, paint and cursor messages. */
/* The legion kind whose formations have a fort command (0x00415403). */

/* The building types whose info window scrolls its storage orders
   (0x00415B0E). */
enum {
    StorageOrdersTypeA = 0x48,
    StorageOrdersTypeB = 0x49,
    StorageOrdersTypeC = 0xc1
};

/* The second building info kinds of 0x00EADD50. */
enum { InfoKindLegion = 4, InfoKindWarship = 5, InfoKindTransport = 6 };

#define OPS(c) ((c)->operations)
#define CALL0(c, op) do { if (OPS(c)->op != NULL) OPS(c)->op(OPS(c)->userData); } while (0)
#define CALL(c, op, ...) do { if (OPS(c)->op != NULL) \
    OPS(c)->op(OPS(c)->userData, __VA_ARGS__); } while (0)

static int32_t Increment(int32_t value)
{
    return (int32_t)((uint32_t)value + 1u);
}

static int32_t CommandWindow(uint8_t window)
{
    return window == WindowLegionCommand || window == WindowFortLegionCommand ||
        window == WindowTransportCommand || window == WindowWarshipCommand;
}

static int32_t StorageOrdersInfo(const WindowKeyContext *c)
{
    const int16_t type = c->buildings[*c->selectedBuilding].buildingType;
    return type == StorageOrdersTypeA || type == StorageOrdersTypeC ||
        type == StorageOrdersTypeB;
}

/* 0x0041522B..0x004152A7: H/E/K/R move the transport, W returns it; the
   button parameter is restored after the call. */
static void TransportKey(const WindowKeyContext *c, uint32_t key)
{
    uint32_t parameter;
    switch (key) {
    case 'H': case 'h': parameter = 0; break;
    case 'E': case 'e': parameter = 1; break;
    case 'K': case 'k': parameter = 2; break;
    case 'R': case 'r': parameter = 3; break;
    case 'W': case 'w': parameter = 4; break;
    default: return;
    }
    const uint32_t saved = *c->buttonParameter;
    *c->buttonParameter = parameter;
    if (parameter == 4) CALL0(c, transportReturn);
    else CALL0(c, transportButton);
    *c->buttonParameter = saved;
}

/* 0x00415309..0x00415385: H/N/A/R order the warship, W returns it. */
static void WarshipKey(const WindowKeyContext *c, uint32_t key)
{
    uint32_t parameter;
    switch (key) {
    case 'H': case 'h': parameter = 0; break;
    case 'N': case 'n': parameter = 1; break;
    case 'A': case 'a': parameter = 2; break;
    case 'R': case 'r': parameter = 3; break;
    case 'W': case 'w': parameter = 4; break;
    default: return;
    }
    const uint32_t saved = *c->buttonParameter;
    *c->buttonParameter = parameter;
    if (parameter == 4) CALL0(c, warshipReturn);
    else CALL0(c, warshipButton);
    *c->buttonParameter = saved;
}

/* 0x004153E3..0x00415486 and the shared 0x0041583D/0x00415882: the legion
   keys of the fort's building info. */
static void InfoLegionKey(const WindowKeyContext *c, int32_t formation,
    uint32_t key)
{
    const NativeLegionRecord *const legion = &c->legions[formation];
    switch (key) {
    case 'T': case 't':
        *c->buttonParameter = 0;
        CALL0(c, legionOrderButton);
        break;
    case 'L': case 'l':
        if (legion->strengthClass == Charioteer) break;
        *c->buttonParameter = 1;
        CALL0(c, legionOrderButton);
        break;
    case 'N': case 'n':
        *c->buttonParameter = 2;
        CALL0(c, legionOrderButton);
        break;
    case 'M': case 'm':
        *c->buttonParameter = 3;
        CALL0(c, legionOrderButton);
        if (legion->movementMode == FormationLayoutMopUp) *c->currentWindow = WindowCity;
        break;
    case 'C': case 'c':
        if (legion->strengthClass == Charioteer && legion->moveOrderActive == 0) {
            *c->buttonParameter = 1;
            CALL0(c, legionOrderButton);
        }
        break;
    case 'R': case 'r': CALL0(c, legionOrderToggle); break;
    case 'F': case 'f': CALL0(c, legionReturn); break;
    default: break;
    }
}

/* 0x004157D3..0x004158AE: the legion command window. */
static void LegionCommandKey(const WindowKeyContext *c, int32_t formation,
    uint32_t key)
{
    NativeLegionRecord *const legion = &c->legions[formation];
    switch (key) {
    case 'T': case 't':
        legion->movementMode = legion->alternateOrder != 0 ? FormationLayoutTightLineTurned : FormationLayoutTightLine;
        break;
    case 'L': case 'l':
        if (legion->strengthClass == Charioteer) break;
        legion->movementMode = legion->alternateOrder != 0 ? FormationLayoutLooseLineTurned : FormationLayoutLooseLine;
        break;
    case 'R': case 'r':
        *c->buttonSecondaryParameter = 1;
        CALL0(c, legionOrderToggle);
        break;
    case 'N': case 'n': legion->movementMode = FormationLayoutCharge; break;
    case 'M': case 'm':
        legion->previousMovementMode = legion->movementMode;
        legion->movementMode = FormationLayoutMopUp;
        break;
    case 'F': case 'f':
        *c->selectedFormationId = formation;
        CALL0(c, legionReturn);
        break;
    case 'C': case 'c':
        if (legion->strengthClass == Charioteer && legion->moveOrderActive == 0)
            *c->currentWindow = WindowFortLegionCommand;
        break;
    default: break;
    }
}

/* 0x004151C8..0x00415795: the overlay swap, overlay and advisor hotkeys and
   the legion focus of the city windows. */
static void GeneralKey(const WindowKeyContext *c, uint8_t window, uint32_t key)
{
    static const struct { uint32_t key; int32_t overlay; } overlays[] = {
        {'F', OverlayFire}, {'D', OverlayDamage}, {'C', OverlayCrime}, {'T', OverlayProblems}, {'W', OverlayWater}, {'H', OverlayHideCliffs},
        {'X', OverlayTaxIncome}, {'Y', OverlayMalaria}, {'Z', OverlayDisease}};
    static const struct { uint32_t key; uint32_t advisor; } advisors[] = {
        {'`', AdvisorLabor}, {'1', AdvisorMilitary}, {'2', AdvisorPolitical}, {'3', AdvisorRatings}, {'4', AdvisorTrade}, {'5', AdvisorPopulation}, {'6', AdvisorHealth},
        {'7', AdvisorEducation}, {'8', AdvisorEntertainment}, {'9', AdvisorReligion}, {'0', AdvisorFinance}, {'-', AdvisorSummary}, {'=', AdvisorMonuments}};
    if (key == ' ' && (window == WindowFortLegionCommand ||
            window == WindowTransportCommand || window == WindowWarshipCommand ||
            window == WindowCity)) {
        if (window != WindowCity) *c->currentWindow = WindowCity;
        const int32_t previous = *c->previousOverlay;
        *c->previousOverlay = *c->overlay;
        *c->overlay = previous;
        *c->redraw = 1;
        CALL0(c, refreshTombOverlay);
    }
    if (*c->editorActive != 0) {
        if (key == 'H' || key == 'h') *c->alternateOverlay = *c->alternateOverlay == 0;
        return;
    }
    for (size_t i = 0; i < sizeof overlays / sizeof overlays[0]; ++i) {
        if (key == overlays[i].key || key == overlays[i].key + ('a' - 'A'))
            CALL(c, toggleOverlay, overlays[i].overlay);
    }
    for (size_t i = 0; i < sizeof advisors / sizeof advisors[0]; ++i) {
        if (key == advisors[i].key) {
            CALL(c, showAdvisor, advisors[i].advisor);
            return;
        }
    }
    if (key == 'L' || key == 'l') CALL0(c, focusNextLegion);
}

/* WM_CHAR 0x004150C2. */
static void Character(const WindowKeyContext *c, uint32_t key)
{
    CALL(c, textCharacter, key);
    if (key == '[') {
        CALL(c, changeGameSpeed, 1);
    } else if (key == ']') {
        CALL(c, changeGameSpeed, 0);
    } else {
        if (key == 'P' || key == 'p') {
            /* 0x0041510D: the command windows pause as the city window. */
            const uint8_t window = *c->currentWindow;
            if (CommandWindow(window)) *c->currentWindow = WindowCity;
            if (*c->currentWindow == WindowCity && *c->editorActive == 0) {
                *c->gamePaused = *c->gamePaused == 0;
                CALL0(c, clearWarnings);
            }
            *c->currentWindow = window;
        }
        if ((key == 'M' || key == 'm') && *c->editorActive == 0) {
            *c->extraCameraBounds = 0;
            *c->placementToggle = *c->placementToggle == 0;
        }
    }
    const uint8_t window = *c->currentWindow;
    const int32_t formation = *c->selectedFormation;
    switch (window) {
    case WindowLegionCommand:
        LegionCommandKey(c, formation, key);
        return;
    case WindowFortLegionCommand:
        if (formation != 0) {
            *c->currentWindow = WindowLegionCommand;
            LegionCommandKey(c, formation, key);
            return;
        }
        break;
    case WindowTransportCommand:
        if (*c->transportEnabled != 0) {
            *c->panelTransportId = *c->selectedTransport;
            TransportKey(c, key);
            return;
        }
        break;
    case WindowWarshipCommand:
        if (*c->shipEnabled != 0) {
            *c->panelWarshipId = *c->selectedShip;
            WarshipKey(c, key);
            return;
        }
        break;
    case WindowBuildingInfo:
        if (*c->buildingInfoKind == InfoKindLegion) {
            InfoLegionKey(c, formation, key);
            return;
        }
        if (*c->buildingInfoKind == InfoKindWarship) {
            *c->panelWarshipId = *c->selectedShip;
            WarshipKey(c, key);
            return;
        }
        if (*c->buildingInfoKind == InfoKindTransport) {
            /* 0x004154F8 stores the transport in the warship cell. */
            *c->panelWarshipId = *c->selectedTransport;
            TransportKey(c, key);
            return;
        }
        break;
    case WindowNumericInput:
        if (key >= '0' && key <= '9') {
            *c->buttonParameter = key - '0';
            CALL0(c, numericDigit);
        }
        return;
    default:
        break;
    }
    GeneralKey(c, window, key);
}

/* VK_DOWN 0x00415AB5 and VK_UP 0x00415BBD (down 1, up 0). */
static void VerticalArrow(const WindowKeyContext *c, uint32_t down)
{
    const uint8_t window = *c->currentWindow;
    switch (window) {
    case WindowAdvisors:
        if (*c->advisor == AdvisorTrade) {
            *c->buttonParameter = down;
            CALL0(c, tradeAdvisorScroll);
        }
        break;
    case WindowBuildingInfo:
        if (StorageOrdersInfo(c)) {
            *c->buttonParameter = down;
            if (*c->selectionMode != 0) CALL0(c, storageOrdersScroll);
            else CALL0(c, toggleOrdersView);
        }
        break;
    case WindowFileDialog: case WindowMapFileDialog:
        *c->buttonParameter = down;
        CALL0(c, fileListScroll);
        break;
    case WindowMapSelection:
        *c->buttonParameter = down;
        CALL0(c, mapListScroll);
        break;
    case WindowPlayerSelection:
        *c->buttonParameter = down;
        CALL0(c, playerListScroll);
        break;
    default:
        /* 0x00415B95: the down key moves the text cursor right. */
        if (down != 0) CALL0(c, textRight);
        else CALL0(c, textLeft);
        CALL(c, nudgeEmpireObject, down != 0 ? 4 : 0, *c->controlHeld != 0 ? 8 : 1);
        break;
    }
    if (down != 0) *c->keyScrollSouth = 1;
    else *c->keyScrollNorth = 1;
}

/* VK_PRIOR 0x00415CD9 and VK_NEXT 0x00415DFC (next 1, prior 0). */
static void PageKey(const WindowKeyContext *c, uint32_t next)
{
    switch (*c->currentWindow) {
    case WindowCity:
        *c->buttonParameter = next != 0 ? 1 : 2;
        CALL0(c, rotateCity);
        break;
    case WindowFileDialog: case WindowMapFileDialog:
        *c->buttonParameter = next;
        for (int32_t i = 0; i < 12; ++i) CALL0(c, fileListScroll);
        *c->redraw = 1;
        break;
    case WindowMapSelection:
        *c->buttonParameter = next;
        for (int32_t i = 0; i < 15; ++i) CALL0(c, mapListScroll);
        *c->redraw = 1;
        break;
    case WindowPlayerSelection:
        *c->buttonParameter = next;
        for (int32_t i = 0; i < 12; ++i) CALL0(c, playerListScroll);
        *c->redraw = 1;
        break;
    case WindowAdvisors:
        if (*c->advisor != AdvisorTrade) break;
        *c->buttonParameter = next;
        for (int32_t i = 0; i < 12; ++i) CALL0(c, tradeAdvisorScroll);
        *c->redraw = 1;
        break;
    case WindowBuildingInfo:
        if (!StorageOrdersInfo(c)) break;
        *c->buttonParameter = next;
        for (int32_t i = 0; OPS(c)->storageOrdersVisibleRows != NULL &&
                i < OPS(c)->storageOrdersVisibleRows(OPS(c)->userData); ++i)
            CALL0(c, storageOrdersScroll);
        *c->redraw = 1;
        break;
    default:
        break;
    }
}

/* VK_F5 0x0041609F: center the window around the client size. */
static void CenterWindow(const WindowKeyContext *c, HWND window)
{
    RECT rect;
    (void)GetClientRect(window, &rect);
    (void)SetRect(&rect, 0, 0, *c->clientWidth, *c->clientHeight);
    const DWORD extended = (DWORD)GetWindowLongA(window, GWL_EXSTYLE);
    const BOOL menu = GetMenu(window) != NULL;
    const DWORD style = (DWORD)GetWindowLongA(window, GWL_STYLE);
    (void)AdjustWindowRectEx(&rect, style, menu, extended);
    (void)SetWindowPos(window, NULL, (*c->desktopWidth - *c->screenWidth) / 2,
        (*c->desktopHeight - *c->screenHeight) / 2, rect.right - rect.left,
        rect.bottom - rect.top, SWP_NOZORDER | SWP_NOACTIVATE);
}

/* VK_F7..VK_F9 0x004161B7, 0x0041621B, 0x00416248. */
static void LocalDisplayMode(const WindowKeyContext *c, int32_t mode)
{
    *c->displayTransition = 1;
    CALL(c, releaseGraphics, 1);
    CALL(c, configureDisplay, mode);
    CALL0(c, resizeScreen);
    CALL0(c, clearWarnings);
    CALL0(c, beginGraphics);
    *c->displayTransition = 0;
    CALL0(c, openDisplayConfirmation);
    *c->redraw = 1;
}

/* WM_KEYDOWN 0x004158BA; returns 1 when the procedure returns 0. */
static int32_t KeyDown(const WindowKeyContext *c, HWND window, uint32_t key)
{
    *c->keyPressed = 1;
    const int32_t debugKeys = *c->cheatsDisabled == 0;
    const int32_t cityDebug = debugKeys && *c->controlHeld != 0 &&
        *c->currentWindow == WindowCity;
    switch (key) {
    case VK_CONTROL: *c->controlHeld = 1; break;
    case VK_SHIFT: *c->shiftHeld = 1; break;
    case VK_F12: *c->showAll = *c->showAll == 0; break;
    case 'G': case 'g':
        if (cityDebug) {
            *c->debugGod = Increment(*c->debugGod);
            if (*c->debugGod > 4) *c->debugGod = 0;
        }
        break;
    case 'H': case 'h':
        if (cityDebug) {
            *c->debugLevel = Increment(*c->debugLevel);
            if (*c->debugLevel > 3) *c->debugLevel = 1;
        }
        break;
    case 'J': case 'j':
        if (cityDebug) {
            *c->debugEffect = Increment(*c->debugEffect);
            if (*c->debugEffect > 4) *c->debugEffect = 0;
        }
        break;
    case 'K': case 'k':
        if (cityDebug && *c->debugEffect != 0)
            CALL(c, godDebugEffect, *c->debugGod, *c->debugLevel, *c->debugEffect);
        break;
    case VK_HOME:
        CALL0(c, textHome);
        if (*c->currentWindow == WindowCity) {
            *c->buttonParameter = 0;
            CALL0(c, rotateCity);
        }
        break;
    case VK_END: CALL0(c, textEnd); break;
    case VK_RIGHT:
        CALL0(c, textRight);
        CALL(c, nudgeEmpireObject, 2, *c->controlHeld != 0 ? 8 : 1);
        *c->keyScrollEast = 1;
        break;
    case VK_LEFT:
        CALL0(c, textLeft);
        CALL(c, nudgeEmpireObject, 6, *c->controlHeld != 0 ? 8 : 1);
        *c->keyScrollWest = 1;
        break;
    case VK_DOWN: VerticalArrow(c, 1); break;
    case VK_UP: VerticalArrow(c, 0); break;
    case VK_PRIOR: PageKey(c, 0); break;
    case VK_NEXT: PageKey(c, 1); break;
    case VK_INSERT: CALL0(c, textInsert); break;
    case VK_DELETE:
        if (*c->currentWindow == WindowNumericInput) CALL0(c, numericCancel);
        else CALL0(c, textDelete);
        break;
    case VK_BACK: CALL0(c, textBackspace); break;
    case VK_RETURN:
        if (*c->currentWindow == WindowNumericInput) CALL0(c, numericConfirm);
        else CALL0(c, textDelete);
        CALL0(c, textReturn);
        break;
    case 'A': case 'a':
        if (!debugKeys) break;
        if (*c->controlHeld != 0 && *c->currentWindow == WindowCity)
            *c->allowAllBuildings ^= 1;
        CALL0(c, updateBuildMenu);
        CALL0(c, updateBuildButtons);
        if (*c->controlHeld != 0 && *c->campaignLoaded != 0 &&
                *c->currentWindow != WindowNameInput) {
            CALL0(c, unlockCampaign);
            const char *const path = OPS(c)->playerRecordPath != NULL ?
                OPS(c)->playerRecordPath(OPS(c)->userData) : NULL;
            CALL(c, saveCampaignProfile, path);
        }
        break;
    case VK_NUMPAD2:
        if (debugKeys) {
            *c->debugGridOverlay = (int32_t)((uint32_t)*c->debugGridOverlay - 1u);
            if (*c->debugGridOverlay < 0) *c->debugGridOverlay = 27;
        }
        break;
    case VK_NUMPAD3:
        if (*c->currentWindow == WindowNumericInput && !debugKeys) {
            *c->buttonParameter = 3;
            CALL0(c, numericDigit);
        }
        break;
    case VK_F1: case VK_F2: case VK_F3: case VK_F4:
        if (*c->controlHeld != 0) CALL(c, setBookmark, (int32_t)(key - VK_F1));
        else CALL(c, goToBookmark, (int32_t)(key - VK_F1));
        break;
    case VK_F5:
        if (*c->fullscreen == 0) CenterWindow(c, window);
        break;
    case VK_F6:
        /* 0x0041614C: switch between window and full screen. */
        *c->displayTransition = 1;
        *c->fullscreen = *c->fullscreen == 0;
        CALL(c, releaseGraphics, 1);
        CALL0(c, beginGraphics);
        *c->displayTransition = 0;
        (void)SetActiveWindow(NULL);
        (void)SetActiveWindow((HWND)*c->mainWindow);
        (void)SetForegroundWindow((HWND)*c->mainWindow);
        (void)ShowWindow((HWND)*c->mainWindow, SW_MAXIMIZE);
        *c->redraw = 1;
        break;
    case VK_F7: case VK_F8: case VK_F9: {
        const uint8_t current = *c->currentWindow;
        if (current == WindowSelectList || current == WindowSelectListAlt ||
                current == WindowNumericInput ||
                (key == VK_F7 && current == WindowEditorEmpireMap))
            break;
        LocalDisplayMode(c, (int32_t)(key - VK_F6));
        break;
    }
    case VK_ESCAPE: {
        CALL0(c, stopVideo);
        CALL(c, selectText, 5, 0);
        CALL(c, selectSecondaryText, 5, 1);
        const int32_t answer = OPS(c)->messageBox != NULL ?
            OPS(c)->messageBox(OPS(c)->userData, *c->secondaryText,
                *c->currentText, 4) : 0;
        *c->rawButtonBits = 0;
        if (answer == IDYES) {
            *c->quitRequested = 1;
            *c->redraw = 1;
        }
        return 1;
    }
    default:
        break;
    }
    return 0;
}

/* WM_SYSKEYDOWN 0x00415071. */
static void SystemKeyDown(const WindowKeyContext *c, HWND window, uint32_t key)
{
    switch (key) {
    case 'X': (void)PostMessageA(window, WM_KEYDOWN, VK_ESCAPE, 0); break;
    case 'Z': case 'z': CALL0(c, refreshFloodEditor); break;
    case 'D': case 'd': *c->extraCameraBounds = *c->extraCameraBounds == 0; break;
    default: break;
    }
}

intptr_t WindowProcedureKeyboard(const WindowKeyContext *c,
    void *window, uint32_t message, uintptr_t wparam, intptr_t lparam)
{
    const HWND handle = (HWND)window;
    const uint32_t key = (uint32_t)wparam;
    if (*c->currentWindow == WindowModalMessageBox)
        return (intptr_t)DefWindowProcA(handle, message, wparam, lparam);
    CALL(c, cityHotkey, message, key);
    switch (message) {
    case WM_KEYDOWN:
        if (KeyDown(c, handle, key) != 0) return 0;
        break;
    case WM_KEYUP:
        if (key == VK_SHIFT) *c->shiftHeld = 0;
        else if (key == VK_CONTROL) *c->controlHeld = 0;
        break;
    case WM_CHAR: Character(c, key); break;
    case WM_SYSKEYDOWN: SystemKeyDown(c, handle, key); break;
    default: break;
    }
    return (intptr_t)DefWindowProcA(handle, message, wparam, lparam);
}
