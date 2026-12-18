/* Host of the cheat prompt: the window procedure cells and hotkey
   0x0041D110, window 0x55 (0x0041D210/0x0041D310/0x0041D3A0/0x0041D3F0) and
   the cheat record table 0x0057C3C8. */
#include "platform/WindowsCheats.h"
#include "platform/WindowsStartupHost.h"
#include "platform/WindowsStartupDispatch.h"
#include "platform/WindowsCityUi.h"
#include "platform/WindowsDebugPanels.h"
#include "ui/WindowDrawOperations.h"
#include "platform/WindowsGameInput.h"
#include "runtime/CityWarning.h"
#include "runtime/TextInputState.h"
#include "ui/CheatActions.h"
#include "ui/CheatLookup.h"
#include "ui/CheatSubmit.h"
#include "ui/CheatWindow.h"
#include "ui/CityHotkeys.h"
#include "ui/GenericButtonFocus.h"
#include "ui/GenericButtonInput.h"
#include "ui/WindowIds.h"
#include "ui/WindowStateActions.h"

#include <windows.h>
#include <stdio.h>

enum {
    CheatTextField = 7,      /* 0x00540B50 field 7 */
    CheatTextLength = 0x100,
    CheatTextWidth = 0x118,
    SmallFontTag = 634,      /* 0x00F56F84 */
    NormalFontTag = 635,     /* 0x00F56F8C */
    InputFontTag = 637,      /* 0x00F56F9C */
    CheatRecordCount = 34
};

typedef struct WindowsCheats {
    WindowsStartupHost *host;
    const WindowsCheatCells *cells;
    uint8_t *window;
    uint8_t cheatsDisabled;   /* 0x00578C68 */
    uint8_t cheatsEnabled;    /* 0x007027E0 */
    uint8_t sideShow;         /* 0x007027E1 */
    int32_t focus;             /* 0x007027E4 */
    uint32_t returnWindow;    /* 0x007027E8 */
    int32_t ctrlHeld;         /* 0x00E92E20 */
    int32_t executionScratch; /* count cell while no player record is bound */
    char unboundText[CheatTextLength + 1];
    GenericButton button; /* 0x0057C560 */
    GenericButtonInputState buttonInput;
    GenericButtonFocusState buttonFocus;
    const WindowsCheatCity *city;
    int32_t debugGod;         /* 0x00605A08 */
    int32_t debugUnused;      /* 0x00605A04 */
    int32_t debugEffect;      /* 0x00605A00 */
} WindowsCheats;

static WindowsCheats cheats = { .cheatsDisabled = 1 };

static void LogLine(const char *text)
{
    WindowsDiagnosticLog(text);
}

static void Unhosted(const char *name)
{
    char line[128];
    (void)snprintf(line, sizeof(line),
        "LostTomb: cheat \"%s\" accepted; its effect has no host owner yet\n", name);
    LogLine(line);
}

/* ---- Record callbacks (0x0057C3C8 + 4). The record keeps the native
   void(void) shape, so they read the cells of the running prompt. ---- */
static void HostCheatPharaohsTomb(void) /* 0x0041CFC0 */
{
    const WindowsCheatCells *const c = cheats.cells;
    if (c == NULL || c->forceWin == NULL || c->victoryCheated == NULL) {
        Unhosted("Pharaohs Tomb");
        return;
    }
    CheatPharaohsTomb(c->forceWin, c->victoryCheated);
}

static void HostCheatTreasureChest(void) /* 0x0041CFD0 */
{
    const WindowsCheatCells *const c = cheats.cells;
    if (c == NULL || c->treasury == NULL || c->playerValue == NULL) {
        Unhosted("Treasure Chest");
        return;
    }
    const TreasureChestState state = { c->treasury, c->playerValue };
    CheatTreasureChest(&state);
}

static void HostCheatSideShow(void) /* 0x0041CCF0 */
{
    CheatSideShow(&cheats.sideShow);
}

static void CheatFrameCounter(void) /* 0x0051F780, the empty RET */
{
}

static void MockAttack(int which, const char *name)
{
    const WindowsCheatCity *const city = cheats.city;
    if (city == NULL || city->mockAttack == NULL || city->mockAttack(city->userData, which) == 0)
        Unhosted(name);
}
static void HostCheatMockAttack1(void) { MockAttack(1, "mockattack1"); } /* 0x00446530 */
static void HostCheatMockAttack2(void) { MockAttack(2, "mockattack2"); } /* 0x004465A0 */

/* 0x0041CA80..0x0041CCB0 over the live city's event operations. */
#define EVENT_CHEAT(function, action, name) \
    static void function(void) \
    { \
        if (cheats.cells != NULL && cheats.cells->events != NULL) action(cheats.cells->events); \
        else Unhosted(name); \
    }
EVENT_CHEAT(cheatLifeFromDeath, CheatLifeFromDeath, "Life from Death")
EVENT_CHEAT(cheatBounty, CheatBounty, "Bounty")
EVENT_CHEAT(cheatMummysCurse, CheatMummysCurse, "Mummys Curse")
EVENT_CHEAT(cheatUnderworld, CheatUnderworld, "Underworld")
EVENT_CHEAT(cheatPharaohsGlory, CheatPharaohsGlory, "Pharaohs Glory")
EVENT_CHEAT(cheatSunDisk, CheatSunDisk, "Sun Disk")
EVENT_CHEAT(cheatMesektet, CheatMesektet, "Mesektet")
EVENT_CHEAT(cheatBirdOfPrey, CheatBirdOfPrey, "Bird of Prey")
EVENT_CHEAT(cheatSupremeCraftsman, CheatSupremeCraftsman, "Supreme Craftsman")
EVENT_CHEAT(cheatNobleDjed, CheatNobleDjed, "Noble Djed")
EVENT_CHEAT(cheatBigDave, CheatBigDave, "Big Dave")
EVENT_CHEAT(cheatGrenow, CheatGrenow, "Grenow")
EVENT_CHEAT(cheatSpiritOfTyphon, CheatSpiritOfTyphon, "Spirit of Typhon")
EVENT_CHEAT(cheatTyphonianRelief, CheatTyphonianRelief, "Typhonian Relief")
EVENT_CHEAT(cheatFuryOfSeth, CheatFuryOfSeth, "Fury of Seth")
EVENT_CHEAT(cheatSethStrikes, CheatSethStrikes, "Seth Strikes")
EVENT_CHEAT(cheatCatNip, CheatCatNip, "Cat Nip")
EVENT_CHEAT(cheatMeow, CheatMeow, "Meow")
EVENT_CHEAT(cheatCatFight, CheatCatFight, "Cat Fight")
EVENT_CHEAT(cheatKittyLitter, CheatKittyLitter, "Kitty Litter")
EVENT_CHEAT(cheatCropBusters, CheatCropBusters, "Crop Busters")
EVENT_CHEAT(cheatAmphibiousAssault, CheatAmphibiousAssault, "Amphibious Assault")
EVENT_CHEAT(cheatHailToTheChief, CheatHailToTheChief, "Hail to the Chief")
EVENT_CHEAT(cheatCrimsonTide, CheatCrimsonTide, "Crimson Tide")
EVENT_CHEAT(cheatJailBreak, CheatJailBreak, "Jail Break")
EVENT_CHEAT(cheatMummysRevenge, CheatMummysRevenge, "Mummys Revenge")
#undef EVENT_CHEAT
static void HostCheatHippoStomp(void) /* 0x0041CD00 */
{
    const WindowsCheatCity *const city = cheats.city;
    if (city == NULL || city->hippoStomp == NULL || city->hippoStomp(city->userData) == 0)
        Unhosted("Hippo Stomp");
}

static void HostCheatAncientAstronauts(void) /* 0x0041CC80 */
{
    const WindowsCheatCity *const city = cheats.city;
    if (city == NULL || city->ancientAstronauts == NULL ||
            city->ancientAstronauts(city->userData) == 0)
        Unhosted("Ancient Astronauts");
}

/* The names of 0x0057C3C8 are stored XOR 3; these are the shipped bytes. */
#define ENCODED(...) (const uint8_t[]){ __VA_ARGS__, 0 }
static const CheatRecord cheatRecords[CheatRecordCount] = {
    { ENCODED(0x53,0x6b,0x62,0x71,0x62,0x6c,0x6b,0x70,0x23,0x57,0x6c,0x6e,0x61), HostCheatPharaohsTomb, 1, {0} },
    { ENCODED(0x57,0x71,0x66,0x62,0x70,0x76,0x71,0x66,0x23,0x40,0x6b,0x66,0x70,0x77), HostCheatTreasureChest, 1, {0} },
    { ENCODED(0x50,0x6a,0x67,0x66,0x23,0x50,0x6b,0x6c,0x74), HostCheatSideShow, 1, {0} },
    { ENCODED(0x4b,0x6a,0x73,0x73,0x6c,0x23,0x50,0x77,0x6c,0x6e,0x73), HostCheatHippoStomp, 1, {0} },
    { ENCODED(0x6e,0x6c,0x60,0x68,0x62,0x77,0x77,0x62,0x60,0x68,0x32), HostCheatMockAttack1, 0, {0} },
    { ENCODED(0x6e,0x6c,0x60,0x68,0x62,0x77,0x77,0x62,0x60,0x68,0x31), HostCheatMockAttack2, 0, {0} },
    { ENCODED(0x65,0x71,0x62,0x6e,0x66,0x60,0x6c,0x76,0x6d,0x77,0x66,0x71), CheatFrameCounter, 0, {0} },
    { ENCODED(0x4f,0x6a,0x65,0x66,0x23,0x65,0x71,0x6c,0x6e,0x23,0x47,0x66,0x62,0x77,0x6b), cheatLifeFromDeath, 1, {0} },
    { ENCODED(0x41,0x6c,0x76,0x6d,0x77,0x7a), cheatBounty, 1, {0} },
    { ENCODED(0x4e,0x76,0x6e,0x6e,0x7a,0x70,0x23,0x40,0x76,0x71,0x70,0x66), cheatMummysCurse, 1, {0} },
    { ENCODED(0x56,0x6d,0x67,0x66,0x71,0x74,0x6c,0x71,0x6f,0x67), cheatUnderworld, 1, {0} },
    { ENCODED(0x53,0x6b,0x62,0x71,0x62,0x6c,0x6b,0x70,0x23,0x44,0x6f,0x6c,0x71,0x7a), cheatPharaohsGlory, 1, {0} },
    { ENCODED(0x50,0x76,0x6d,0x23,0x47,0x6a,0x70,0x68), cheatSunDisk, 1, {0} },
    { ENCODED(0x4e,0x66,0x70,0x66,0x68,0x77,0x66,0x77), cheatMesektet, 1, {0} },
    { ENCODED(0x41,0x6a,0x71,0x67,0x23,0x6c,0x65,0x23,0x53,0x71,0x66,0x7a), cheatBirdOfPrey, 1, {0} },
    { ENCODED(0x50,0x76,0x73,0x71,0x66,0x6e,0x66,0x23,0x40,0x71,0x62,0x65,0x77,0x70,0x6e,0x62,0x6d), cheatSupremeCraftsman, 1, {0} },
    { ENCODED(0x4d,0x6c,0x61,0x6f,0x66,0x23,0x47,0x69,0x66,0x67), cheatNobleDjed, 1, {0} },
    { ENCODED(0x41,0x6a,0x64,0x23,0x47,0x62,0x75,0x66), cheatBigDave, 1, {0} },
    { ENCODED(0x44,0x71,0x66,0x6d,0x6c,0x74), cheatGrenow, 1, {0} },
    { ENCODED(0x50,0x73,0x6a,0x71,0x6a,0x77,0x23,0x6c,0x65,0x23,0x57,0x7a,0x73,0x6b,0x6c,0x6d), cheatSpiritOfTyphon, 1, {0} },
    { ENCODED(0x57,0x7a,0x73,0x6b,0x6c,0x6d,0x6a,0x62,0x6d,0x23,0x51,0x66,0x6f,0x6a,0x66,0x65), cheatTyphonianRelief, 1, {0} },
    { ENCODED(0x45,0x76,0x71,0x7a,0x23,0x6c,0x65,0x23,0x50,0x66,0x77,0x6b), cheatFuryOfSeth, 1, {0} },
    { ENCODED(0x50,0x66,0x77,0x6b,0x23,0x50,0x77,0x71,0x6a,0x68,0x66,0x70), cheatSethStrikes, 1, {0} },
    { ENCODED(0x40,0x62,0x77,0x23,0x4d,0x6a,0x73), cheatCatNip, 1, {0} },
    { ENCODED(0x4e,0x66,0x6c,0x74), cheatMeow, 1, {0} },
    { ENCODED(0x40,0x62,0x77,0x23,0x45,0x6a,0x64,0x6b,0x77), cheatCatFight, 1, {0} },
    { ENCODED(0x48,0x6a,0x77,0x77,0x7a,0x23,0x4f,0x6a,0x77,0x77,0x66,0x71), cheatKittyLitter, 1, {0} },
    { ENCODED(0x40,0x71,0x6c,0x73,0x23,0x41,0x76,0x70,0x77,0x66,0x71,0x70), cheatCropBusters, 1, {0} },
    { ENCODED(0x42,0x6e,0x73,0x6b,0x6a,0x61,0x6a,0x6c,0x76,0x70,0x23,0x42,0x70,0x70,0x62,0x76,0x6f,0x77), cheatAmphibiousAssault, 1, {0} },
    { ENCODED(0x4b,0x62,0x6a,0x6f,0x23,0x77,0x6c,0x23,0x77,0x6b,0x66,0x23,0x40,0x6b,0x6a,0x66,0x65), cheatHailToTheChief, 1, {0} },
    { ENCODED(0x40,0x71,0x6a,0x6e,0x70,0x6c,0x6d,0x23,0x57,0x6a,0x67,0x66), cheatCrimsonTide, 1, {0} },
    { ENCODED(0x42,0x6d,0x60,0x6a,0x66,0x6d,0x77,0x23,0x42,0x70,0x77,0x71,0x6c,0x6d,0x62,0x76,0x77,0x70), HostCheatAncientAstronauts, 1, {0} },
    { ENCODED(0x49,0x62,0x6a,0x6f,0x23,0x41,0x71,0x66,0x62,0x68), cheatJailBreak, 1, {0} },
    { ENCODED(0x4e,0x76,0x6e,0x6e,0x7a,0x70,0x23,0x51,0x66,0x75,0x66,0x6d,0x64,0x66), cheatMummysRevenge, 1, {0} },
};
#undef ENCODED

int32_t WindowsCheatsDebugRequested(const char *commandLine)
{
    const char *p = commandLine;
    while (p != NULL && *p != '\0') {
        while (*p == ' ' || *p == '\t') ++p;
        const char *const start = p;
        while (*p != '\0' && *p != ' ' && *p != '\t') ++p;
        const size_t length = (size_t)(p - start);
        if (length == 6 && (start[0] == '-' || start[0] == '/') &&
                CompareStringA(LOCALE_INVARIANT, NORM_IGNORECASE, start + 1, 5,
                    "debug", 5) == CSTR_EQUAL) {
            return 1;
        }
    }
    return 0;
}

const uint8_t *WindowsCheatsSideShow(void)
{
    return &cheats.sideShow;
}

WindowsCheatDebugCells WindowsCheatsDebugCells(void)
{
    return (WindowsCheatDebugCells){&cheats.debugEffect, &cheats.debugUnused,
        &cheats.debugGod};
}

void WindowsCheatsSetDebug(int32_t enabled)
{
    cheats.cheatsDisabled = enabled != 0 ? 0u : 1u;
    if (enabled != 0) LogLine("LostTomb: -debug, cheat lock 0x00578C68 cleared\n");
}

/* ---- Hotkey 0x0041D110 operations ---- */
static int16_t HotkeyKeyState(void *data, int32_t key)
{
    (void)data;
    return GetAsyncKeyState(key);
}

static void HotkeyScreenshot(void *data, const char *name) /* 0x004CEED0 */
{
    (void)WindowsStartupHostCaptureFrame(data, name);
}

static void HotkeyShowCheatInput(void *data) /* 0x0041D3D0 */
{
    WindowsStartupHost *const host = data;
    WindowCheatInputShow(host->textInput.returnPressed,
        &cheats.returnWindow, cheats.window);
    host->graphics.redrawRequested = 1;
}

void WindowsCheatsOpen(WindowsStartupHost *host, uint8_t *window)
{
    if (host == NULL || window == NULL) return;
    cheats.host = host;
    cheats.window = window;
    HotkeyShowCheatInput(host);
}

static void HotkeyUnlockAll(void *data) /* 0x0041BAE0 on 0x006FDD08 */
{
    WindowsStartupHostUnlockCampaign(data);
}

static void HotkeySaveProfile(void *data) /* 0x00516A20 + 0x0041B8A0 */
{
    WindowsStartupHostSaveProfile(data);
}

void WindowsCheatsBindCity(const WindowsCheatCity *city)
{
    cheats.city = city;
}

/* The -debug cases of the key switch 0x004158D4 (lock 0x00578C68 clear);
   each ends at 0x0041635D like the native. */
static void DebugKey(WindowsStartupHost *host, uint8_t window, uintptr_t key)
{
    const WindowsCheatCity *const city = cheats.city;
    const int32_t inCity = cheats.ctrlHeld != 0 && window == WindowCity;
    switch (key) {
    case 'G': /* 0x0041590B */
        if (inCity && ++cheats.debugGod > 4) cheats.debugGod = 0;
        break;
    case 'H': /* 0x00415955 */
        if (inCity && ++cheats.debugUnused > 3) cheats.debugUnused = 1;
        break;
    case 'J': /* 0x0041599B */
        if (inCity && ++cheats.debugEffect > 4) cheats.debugEffect = 0;
        break;
    case 'K': /* 0x004159E5 */
        if (inCity && cheats.debugEffect != 0 && city != NULL && city->godEffect != NULL) {
            char line[80];
            snprintf(line, sizeof line, "LostTomb: -debug Ctrl+K god %d effect %d\n",
                (int)cheats.debugGod, (int)cheats.debugEffect);
            LogLine(line);
            city->godEffect(city->userData, cheats.debugGod, cheats.debugUnused,
                cheats.debugEffect);
        }
        break;
    case 'A': /* 0x00415F63 */
        if (inCity && city != NULL && city->allowAll != NULL) {
            *city->allowAll ^= 1;
            LogLine(*city->allowAll != 0 ? "LostTomb: -debug Ctrl+A every building allowed\n"
                : "LostTomb: -debug Ctrl+A building limits restored\n");
        }
        if (city != NULL && city->refreshBuildMenu != NULL)
            city->refreshBuildMenu(city->userData);
        if (cheats.ctrlHeld != 0 && host->settings.playerName[0] != '\0' &&
                window != WindowNameInput) {
            WindowsStartupHostUnlockCampaign(host);
            WindowsStartupHostSaveProfile(host);
        }
        break;
    case VK_NUMPAD2: /* 0x00415FD8: the debug grid 0x00E38E94, 27 below 0 */
        if (--host->settings.debugGridOverlay < 0) host->settings.debugGridOverlay = 0x1b;
        host->graphics.redrawRequested = 1;
        break;
    default:
        break;
    }
}

/* The text keys of field 7; other keys keep their window procedure path. */
static int32_t CheatTextKey(TextInputState *input, uint32_t message,
    uintptr_t key)
{
    if (message == WM_CHAR) {
        if (key >= 0x20 && key <= 0xff) KeyboardCharacter(input, (uint8_t)key);
        return 1;
    }
    if (message != WM_KEYDOWN) return 0;
    switch (key) {
    case VK_RETURN: KeyboardReturn(input); return 1;
    case VK_BACK: KeyboardBackspace(input); return 1;
    case VK_DELETE: KeyboardDelete(input); return 1;
    case VK_INSERT: KeyboardInsert(input); return 1;
    case VK_LEFT: KeyboardLeft(input); return 1;
    case VK_RIGHT: KeyboardRight(input); return 1;
    case VK_HOME: KeyboardHome(input); return 1;
    case VK_END: KeyboardEnd(input); return 1;
    default: return 0;
    }
}

int32_t WindowsCheatsWindowMessage(WindowsStartupHost *host,
    uint8_t *window, uint32_t message, uintptr_t wparam)
{
    if (host == NULL || window == NULL) return 0;
    cheats.host = host;
    cheats.window = window;
    /* 0x004158E1/0x004162D9: VK_CONTROL down and up. */
    if (message == WM_KEYDOWN && wparam == VK_CONTROL) cheats.ctrlHeld = 1;
    if (message == WM_KEYUP && wparam == VK_CONTROL) cheats.ctrlHeld = 0;
    /* Ctrl+1..4 are unbound in the native city window (Alt+1/2 take
       screenshots); F1..F4 keep their native bookmark path. */
    if (cheats.cheatsDisabled == 0 && message == WM_KEYDOWN &&
            cheats.ctrlHeld != 0 && *window == WindowCity &&
            WindowsDebugPanelsKey(wparam) != 0) {
        host->graphics.redrawRequested = 1;
        return 1;
    }
    if (cheats.cheatsDisabled == 0 && message == WM_KEYDOWN) DebugKey(host, *window, wparam);
    if (message == WM_KEYDOWN || message == WM_SYSKEYDOWN) {
        const uint8_t campaignLoaded = 1;
        const CityHotkeyState state = { window, &cheats.ctrlHeld,
            &campaignLoaded };
        const CityHotkeyOperations operations = { host,
            HotkeyKeyState, HotkeyScreenshot, HotkeyShowCheatInput,
            HotkeyUnlockAll, HotkeySaveProfile };
        if (CityHotkey(&state, &operations, (int32_t)message,
                (int32_t)wparam) != 0) {
            return 1;
        }
    }
    if (*window != WindowCheatInput) return 0;
    TextInputState *const input = &host->textInput;
    if (*input->activeField != CheatTextField ||
            input->textBuffers[CheatTextField] == NULL) {
        return message == WM_CHAR;
    }
    if (CheatTextKey(input, message, wparam) == 0) return 0;
    host->graphics.redrawRequested = 1;
    return 1;
}

/* ---- Prompt operations of 0x0041D310 ---- */
static void PromptActivate(void *data, int32_t field) /* 0x004CC500 */
{
    TextInputActivate(&((WindowsStartupHost *)data)->textInput, field);
}

static int32_t PromptFocus(void *data, int32_t x, int32_t y) /* 0x00426450 */
{
    const MouseUpdateState *const m =
        &((WindowsStartupHost *)data)->gameInput->mouse;
    return GenericButtonsGetFocus(x, y, &cheats.button, 1,
        m->logicalX, m->logicalY, &cheats.buttonFocus);
}

static void PromptWarning(void *data, int32_t message) /* 0x004E2970 (m, 0, 0) */
{
    (void)data;
    if (cheats.cells != NULL && cheats.cells->warnings != NULL)
        CityWarningPost(cheats.cells->warnings, message);
}

static void PromptSubmit(void *data) /* 0x0041D3F0 */
{
    (void)data;
    const WindowsCheatCells *const c = cheats.cells;
    const CheatSubmitContext submit = {
        (const uint8_t *)&cheats.returnWindow, cheats.window,
        c != NULL && c->text != NULL ? c->text : cheats.unboundText,
        cheats.cheatsEnabled, cheats.cheatsDisabled,
        cheatRecords, CheatRecordCount,
        /* 0x0041D010 counts into the current player record +0x44A0. */
        c != NULL && c->playerValue != NULL ? c->playerValue : &cheats.executionScratch
    };
    CheatSubmit(&submit);
}

static void PromptButtonOff(void *data) /* 0x0041D3A0 */
{
    WindowsStartupHost *const host = data;
    const CheatWindowState state = { &host->graphics.uiOriginX,
        &host->graphics.uiOriginY, &cheats.focus, &cheats.cheatsEnabled,
        NULL, host->textInput.returnPressed, NULL, NULL };
    const CheatWindowOperations operations = { .userData = host,
        .warning = PromptWarning, .submit = PromptSubmit };
    CheatWindowDisable(&state, &operations);
}

static void PromptButtonNone(void *data) /* 0x0051F780 */
{
    (void)data;
}

static int32_t PromptMouse(void *data, int32_t x, int32_t y) /* 0x004261D0 */
{
    WindowsStartupHost *const host = data;
    const MouseUpdateState *const m = &host->gameInput->mouse;
    cheats.buttonInput = (GenericButtonInputState){ .originX = x,
        .originY = y, .cursorX = m->logicalX, .cursorY = m->logicalY,
        .leftDown = m->leftButtonDown, .leftPressed = m->leftButtonPressed,
        .leftReleased = m->leftButtonReleased,
        .rightDown = m->rightButtonDown, .rightPressed = m->rightButtonPressed,
        .rightReleased = m->rightButtonReleased, .actionContext = host };
    return GenericButtonsHandleMouse(&cheats.buttonInput, &cheats.button, 1);
}

/* ---- Prompt drawing 0x0041D210 over the city UI's window leaves. The
   layout-aware leaves 0x004D62F0/0x004D63D0/0x004D65B0 take the UI origin,
   which places them at the plain 0x004CCBB0/0x00536C30/0x00536A30 points. ---- */
typedef struct CheatPromptDraw {
    WindowsStartupHost *host;
    WindowDrawOperations window;
} CheatPromptDraw;

static void DrawPanel(void *data, int32_t x, int32_t y, int32_t w, int32_t h)
{
    const CheatPromptDraw *const d = data;
    d->window.panel(d->window.userData, x, y, w, h);
}

static void DrawInnerPanel(void *data, int32_t x, int32_t y, int32_t w, int32_t h)
{
    const CheatPromptDraw *const d = data;
    d->window.innerPanel(d->window.userData, x, y, w, h,
        d->host->graphics.uiOriginX, d->host->graphics.uiOriginY);
}

static void DrawBorder(void *data, int32_t style, int32_t x, int32_t y, int32_t w,
    int32_t h, uint32_t focused)
{
    const CheatPromptDraw *const d = data;
    d->window.border(d->window.userData, style, x, y, w, h, (int32_t)focused,
        d->host->graphics.uiOriginX, d->host->graphics.uiOriginY);
}

static void HostDrawText(void *data, int32_t group, int32_t entry, int32_t x, int32_t y,
    int32_t font, uint16_t color)
{
    const CheatPromptDraw *const d = data;
    d->window.text(d->window.userData, group, entry, x, y, font, color,
        d->host->graphics.uiOriginX, d->host->graphics.uiOriginY);
}

/* 0x004CC540 over the host text input, as the saved list resets it. */
static void DrawCursorReset(void *data)
{
    const CheatPromptDraw *const d = data;
    TextCursorReset(&d->host->textInput);
}

static void DrawRawText(void *data, const char *text, int32_t x, int32_t y,
    int32_t font, uint16_t color)
{
    const CheatPromptDraw *const d = data;
    d->window.string(d->window.userData, (const uint8_t *)text, x, y, font, color);
}

static void DrawCaret(void *data, int32_t x, int32_t y, int32_t color)
{
    const CheatPromptDraw *const d = data;
    WindowsStartupHostDrawTextCaret(d->host, x, y, (uint16_t)color);
}

static const CheatWindowOperations promptOperations = {
    .inputActivate = PromptActivate, .buttonsFocus = PromptFocus,
    .buttonsMouse = PromptMouse, .warning = PromptWarning,
    .submit = PromptSubmit
};

int32_t WindowsCheatsFrame(WindowsStartupHost *host,
    uint8_t *window, const WindowsCheatCells *cells)
{
    if (host == NULL || window == NULL || *window != WindowCheatInput ||
            host->gameInput == NULL) {
        return 0;
    }
    cheats.host = host;
    cheats.window = window;
    cheats.cells = cells;
    char *const text = cells != NULL && cells->text != NULL ? cells->text : cheats.unboundText;
    if (host->textInput.textBuffers[CheatTextField] != text) {
        /* 0x00540B50: field 7 is the 256-character buffer 0x007027EC,
           280 pixels wide, punctuation allowed, small font 0x00F56F84. */
        TextInputFieldInitialize(&host->textInput, CheatTextField,
            text, CheatTextLength, CheatTextWidth, 0,
            host->spriteTags[SmallFontTag].imageIndex);
    }
    /* 0x0057C560: one 150 x 30 button, left 0x0041D3A0, right 0x0051F780,
       trigger 1 with parameters 1 and 0. */
    cheats.button = (GenericButton){ .bounds = { 0, 0, 0x96, 0x1e },
        .leftAction = PromptButtonOff, .rightAction = PromptButtonNone,
        .trigger = 1, .primaryParameter = 1, .secondaryParameter = 0 };
    const CheatWindowState state = { &host->graphics.uiOriginX,
        &host->graphics.uiOriginY, &cheats.focus, &cheats.cheatsEnabled, text,
        host->textInput.returnPressed,
        (const int32_t *)(const void *)&host->spriteTags[NormalFontTag].imageIndex,
        (const int32_t *)(const void *)&host->spriteTags[InputFontTag].imageIndex };
    CheatPromptDraw draw = { host, { 0 } };
    if (WindowsCityUiBindWindowDraw(host, &draw.window) != 0 &&
            draw.window.panel != NULL && draw.window.innerPanel != NULL &&
            draw.window.border != NULL && draw.window.text != NULL &&
            draw.window.string != NULL) {
        const CheatWindowOperations drawing = { .userData = &draw,
            .panel = DrawPanel, .innerPanel = DrawInnerPanel,
            .border = DrawBorder, .text = HostDrawText,
            .cursorReset = DrawCursorReset, .rawText = DrawRawText,
            .cursor = DrawCaret };
        CheatWindowDraw(&state, &drawing); /* 0x0041D210 */
    }
    CheatWindowOperations operations = promptOperations;
    operations.userData = host;
    CheatWindowHandleInput(&state, &operations); /* 0x0041D310 */
    if (*window != WindowCheatInput) host->graphics.redrawRequested = 1;
    cheats.cells = NULL;
    return 1;
}

const int32_t *WindowsCheatsCtrlHeld(void)
{
    return &cheats.ctrlHeld;
}
