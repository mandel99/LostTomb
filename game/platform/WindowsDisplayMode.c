#include "platform/WindowsDisplayMode.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "assets/SpritePixelLoading.h"
#include "platform/WindowsCityUi.h"
#include "platform/WindowsClock.h"
#include "platform/WindowsStartupHost.h"
#include "runtime/CityView.h"
#include "runtime/GraphicsScreenResize.h"
#include "runtime/GraphicsStartup.h"
#include "ui/DisplayConfirmation.h"
#include "ui/GenericButtonFocus.h"
#include "ui/GenericButtonInput.h"
#include "ui/RichText.h"
#include "ui/SidebarLayout.h"
#include "ui/WindowIds.h"
#include "runtime/VideoPlayer.h"

enum {
    /* 0x00414BD0 keeps one screen of 16-bit pixels, at least this much. */
    ScreenBufferMinimumBytes = 1200000,
    ScreenBufferBytesPerPixel = 2,
    /* 0x004D75D0 reverts after this many milliseconds without an answer. */
    ConfirmationTimeoutMs = 10000,
    /* The confirmation panel's offset from the 640x480 UI origin. */
    ConfirmationPanelX = 80,
    ConfirmationPanelY = 64
};

/* The host cells of the display owner. The native keeps the confirmation's
   previous window, opening tick and button focus in globals of their own. */
static struct {
    WindowsStartupHost *host;
    uint8_t *currentWindow;                 /* 0x00E38DDA */
    CityViewContext *cityView;
    uint8_t **externalPixels;               /* 0x01265170 */
    uint8_t *noExternalPixels;
    /* 0x00414BD0 seeds the sidebar edges; the city UI and the simulation
       recompute their own copies from the render width every frame. */
    SidebarClipPositions sidebarPositions;
    GraphicsScreenMemoryOperations memory;
    GraphicsScreenResizeContext resize;
    /* The key context used while no mission key table is bound. */
    WindowKeyOperations operations;
    WindowKeyContext context;
    uint8_t keyPressed, cheatsDisabled;
    int32_t controlHeld;
    uint32_t openedTick;                    /* 0x006057E8 */
    uint32_t previousWindow;                /* 0x0070570C */
    int32_t focusedButton;                  /* 0x007056C8 */
    int32_t drawnFocus;
    RichTextState wordMetrics;
} display = { .cheatsDisabled = 1, .drawnFocus = -1 };

static uint8_t *WindowCell(WindowsStartupHost *h)
{
    return display.currentWindow != NULL ? display.currentWindow :
        &h->currentWindowId;
}

static uint32_t ClockMs(void *userData)
{
    (void)userData;
    return WindowsTimeMs();
}

static int32_t HostPostMessage(void *userData, uintptr_t window,
    uint32_t message, uintptr_t wparam, intptr_t lparam)
{
    (void)userData;
    return PostMessageA((HWND)window, message, wparam, lparam) != 0;
}

/* 0x00E38E68 is both the selected display mode and the settings value; the
   confirmed mode 0x00E38EE4 is the settings' start mode. */
static DisplayConfirmationState ConfirmationLoad(WindowsStartupHost *h)
{
    return (DisplayConfirmationState){
        .currentDisplayMode = h->settings.displayMode,
        .confirmedDisplayMode = h->settings.displayModeStart,
        .openedTick = display.openedTick,
        .currentWindow = *WindowCell(h),
        .previousWindow = display.previousWindow,
        .redrawRequested = h->graphics.redrawRequested,
        .mainWindow = (uintptr_t)h->graphics.mainWindow};
}

static void ConfirmationStore(WindowsStartupHost *h,
    const DisplayConfirmationState *s)
{
    h->settings.displayModeStart = s->confirmedDisplayMode;
    display.openedTick = s->openedTick;
    *WindowCell(h) = s->currentWindow;
    h->currentWindowId = s->currentWindow;
    display.previousWindow = s->previousWindow;
    h->graphics.redrawRequested = s->redrawRequested;
}

static void ReleaseGraphics(void *data, int32_t full) /* 0x004D01E0 */
{
    WindowsStartupHost *const h = data;
    GraphicsSessionRelease(&h->graphics, &h->graphicsOperations, full);
}

static int32_t BeginGraphicsResult(void *data) /* 0x004D0220 */
{
    WindowsStartupHost *const h = data;
    const int32_t result = GraphicsSessionBegin(&h->graphics, &h->graphicsOperations);
    /* A failed session restores the previous mode into the same cell. */
    h->settings.displayMode = h->graphics.displayModeSelection;
    return result;
}

static void BeginGraphics(void *data) /* 0x004D0220 */
{
    (void)BeginGraphicsResult(data);
}

static void ConfigureDisplay(void *data, int32_t mode) /* 0x004CFDC0 */
{
    WindowsStartupHost *const h = data;
    GraphicsDisplayConfigure(&h->graphics, &h->graphicsOperations, mode);
    h->settings.displayMode = h->graphics.displayModeSelection;
}

static uint32_t ScreenBufferBytes(const WindowsStartupHost *h)
{
    const uint32_t bytes = (uint32_t)h->graphics.renderHeight *
        (uint32_t)h->graphics.renderWidth * ScreenBufferBytesPerPixel;
    return (int32_t)bytes > ScreenBufferMinimumBytes ? bytes :
        (uint32_t)ScreenBufferMinimumBytes;
}

static void ResizeScreen(void *data) /* 0x00414BD0 */
{
    WindowsStartupHost *const h = data;
    const int32_t *const collapsed = WindowsCityUiCollapsedCell(h);
    display.memory = (GraphicsScreenMemoryOperations){h,
        h->spriteMemoryOperations.allocate, h->spriteMemoryOperations.release};
    display.resize = (GraphicsScreenResizeContext){
        .renderWidth = &h->graphics.renderWidth,
        .renderHeight = &h->graphics.renderHeight,
        .sidebarPositions = &display.sidebarPositions,
        .spritePixelContext = &h->spritePixels,
        .spritePixels = display.externalPixels != NULL ?
            display.externalPixels : &display.noExternalPixels,
        .softwareFramebuffer = &h->assetState.screenPixelBuffer,
        .cityView = display.cityView,
        .memoryOperations = &display.memory,
        .viewportWithoutSidebar = collapsed != NULL ? *collapsed : 0};
    if (display.cityView != NULL) {
        GraphicsScreenResize(&display.resize);
    } else {
        /* Without a mission the city-view cells have no host owner (a new
           scene reads the render width when it is created); the other
           steps of 0x00414BD0. */
        SidebarInitPositions((uint32_t)h->graphics.renderWidth,
            &display.sidebarPositions);
        SpriteReleasePixels(&h->spritePixels, display.resize.spritePixels, 1);
        if (h->assetState.screenPixelBuffer != NULL)
            display.memory.release(h, h->assetState.screenPixelBuffer);
        h->assetState.screenPixelBuffer = display.memory.allocate(h,
            ScreenBufferBytes(h));
    }
    /* The host keeps the image draws' copy of the same screen buffer in its
       own allocation; it takes the new screen size as well. */
    {
        void *const buffer = display.memory.allocate(h, ScreenBufferBytes(h));
        if (buffer != NULL) {
            display.memory.release(h, h->spritePixels.sharedPixelBuffer);
            h->spritePixels.sharedPixelBuffer = buffer;
        }
    }
    h->graphicsOperations.screenResize = &display.resize;
}

static void ClearWarnings(void *data) /* 0x004E2AB0 */
{
    WindowsCityUiClearWarnings(data);
}

static void OpenDisplayConfirmation(void *data) /* 0x00402DA0 */
{
    WindowsStartupHost *const h = data;
    DisplayConfirmationState s = ConfirmationLoad(h);
    DisplayConfirmationOpen(&s, ClockMs, NULL);
    ConfirmationStore(h, &s);
}

static void ConfirmationOk(void *data) /* 0x00402E10 */
{
    WindowsStartupHost *const h = data;
    DisplayConfirmationState s = ConfirmationLoad(h);
    DisplayCheckButtonOk(&s);
    ConfirmationStore(h, &s);
}

static void ConfirmationTimeout(WindowsStartupHost *h) /* 0x00402DE0 */
{
    DisplayConfirmationState s = ConfirmationLoad(h);
    DisplayConfirmationTimeout(&s, HostPostMessage, NULL);
    ConfirmationStore(h, &s);
}

static void NoAction(void *data) /* 0x0051F780 */
{
    (void)data;
}

/* Native table 0x005C68A8: one press button at the panel origin. */
static GenericButton confirmationButton[1] = {
    {{160, 112, 320, 144}, ConfirmationOk, NoAction, 0, 0, 0,
        GenericButtonTriggerPress, 0, 0}};

void WindowsDisplayModeBind(WindowsStartupHost *host,
    uint8_t *currentWindow)
{
    display.host = host;
    display.currentWindow = currentWindow;
}

void WindowsDisplayModeBindMission(CityViewContext *cityView,
    uint8_t **externalPixels)
{
    display.cityView = cityView;
    display.externalPixels = externalPixels;
}

void WindowsDisplayModeReleaseMission(uint8_t **externalPixels)
{
    if (display.externalPixels != externalPixels) return;
    display.cityView = NULL;
    display.externalPixels = NULL;
}

static void VideoRelease(void *data, uint32_t releaseDevice) /* 0x004D01E0 */
{ ReleaseGraphics(data, (int32_t)releaseDevice); }
static void VideoSetMode(void *data, uint32_t mode) /* 0x004CFDC0 */
{ ConfigureDisplay(data, (int32_t)mode); }

void WindowsDisplayModeBindVideo(VideoLoopOperations *loop)
{
    loop->releaseDisplayDevice = VideoRelease;
    loop->setDisplayMode = VideoSetMode;
    loop->resetVideoBuffers = ResizeScreen;
    loop->redrawBackground = ClearWarnings;
    loop->initializeDisplayDevice = BeginGraphicsResult;
    loop->updateDisplayConfirmation = OpenDisplayConfirmation;
}

void WindowsDisplayModeBindKeys(WindowsStartupHost *host,
    WindowKeyOperations *operations, WindowKeyContext *context)
{
    display.host = host;
    operations->releaseGraphics = ReleaseGraphics;
    operations->beginGraphics = BeginGraphics;
    operations->configureDisplay = ConfigureDisplay;
    operations->resizeScreen = ResizeScreen;
    operations->openDisplayConfirmation = OpenDisplayConfirmation;
    if (operations->clearWarnings == NULL) operations->clearWarnings = ClearWarnings;
    context->redraw = &host->graphics.redrawRequested;
    /* 0x00E38E5C: the host session stays windowed (see the F6 note in
       WindowsCityKeys.c). */
    context->fullscreen = &host->graphics.colorModeSelection;
    context->displayTransition =
        (int32_t *)(void *)&host->graphics.displayInitializationInProgress;
    context->mainWindow = &host->graphics.mainWindow;
    context->clientWidth = &host->graphics.hitWidth;
    context->clientHeight = &host->graphics.hitHeight;
    context->screenWidth = &host->graphics.renderWidth;
    context->screenHeight = &host->graphics.renderHeight;
    context->desktopWidth = &host->graphics.desktopWidth;
    context->desktopHeight = &host->graphics.desktopHeight;
}

int32_t WindowsDisplayModeKey(WindowsStartupHost *host,
    void *window, uint32_t key, intptr_t lparam, intptr_t *result)
{
    if (host == NULL || result == NULL ||
            (key != VK_F5 && (key < VK_F7 || key > VK_F9)))
        return 0;
    display.operations = (WindowKeyOperations){.userData = host};
    display.context = (WindowKeyContext){.operations = &display.operations,
        .currentWindow = WindowCell(host), .keyPressed = &display.keyPressed,
        .controlHeld = &display.controlHeld,
        .cheatsDisabled = &display.cheatsDisabled};
    WindowsDisplayModeBindKeys(host, &display.operations, &display.context);
    *result = WindowProcedureKeyboard(&display.context, window,
        WM_KEYDOWN, (uintptr_t)key, lparam);
    host->currentWindowId = *display.context.currentWindow;
    return 1;
}

/* The WindowDisplayConfirm arms of the frame 0x004D75D0: the background
   0x00534540 and the button 0x005345A0, the focus 0x00426450/0x004D6740,
   the button input 0x004261D0 and the timeout. */
void WindowsDisplayModeConfirmationFrame(WindowsStartupHost *host,
    int32_t mouseX, int32_t mouseY, uint8_t leftPressed, uint8_t rightPressed)
{
    const int32_t x = host->graphics.uiOriginX + ConfirmationPanelX;
    const int32_t y = host->graphics.uiOriginY + ConfirmationPanelY;
    GenericButtonFocusState focus = {0, 0};
    display.focusedButton = GenericButtonsGetFocus(x, y,
        confirmationButton, 1, mouseX, mouseY, &focus);
    if (host->graphics.redrawRequested != 0 ||
            display.focusedButton != display.drawnFocus) {
        WindowsStartupHostDrawDisplayConfirmation(host,
            &display.wordMetrics, display.focusedButton);
        display.drawnFocus = display.focusedButton;
    }
    GenericButtonInputState input = {.originX = x, .originY = y,
        .cursorX = mouseX, .cursorY = mouseY, .leftPressed = leftPressed,
        .rightPressed = rightPressed, .actionContext = host};
    if (GenericButtonsHandleMouse(&input, confirmationButton, 1) != 0) {
        display.drawnFocus = -1;
        return;
    }
    if ((int32_t)WindowsTimeMs() >
            (int32_t)(display.openedTick + (uint32_t)ConfirmationTimeoutMs)) {
        ConfirmationTimeout(host);
        display.drawnFocus = -1;
    }
}
