#include "runtime/ApplicationWindowStartup.h"
#include "ApplicationIdentity.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void FailCheck(const char *expression, int line)
{
    (void)fprintf(stderr, "check failed on line %d: %s\n", line, expression);
    exit(1);
}

#define CHECK(expression) \
    do { \
        if (!(expression)) { \
            FailCheck(#expression, __LINE__); \
        } \
    } while (0)

enum StartupTestEvent {
    StartupTestDirectory = 1,
    StartupTestMetricWidth,
    StartupTestMetricHeight,
    StartupTestStatus,
    StartupTestComInitialize,
    StartupTestFindWindow,
    StartupTestIsIconic,
    StartupTestForeground,
    StartupTestSendMessage
};

typedef struct StartupTestState {
    uint32_t events[16];
    uint32_t eventCount;
    void *existingWindow;
    uint32_t messageIds[3];
    uint32_t messageCount;
    char currentDirectory[32];
    char localizedTitle[32];
    uint32_t allocationCount;
} StartupTestState;

static void RecordEvent(StartupTestState *state, uint32_t event)
{
    CHECK(state->eventCount < sizeof(state->events) / sizeof(state->events[0]));
    state->events[state->eventCount++] = event;
}

static uint32_t GetCurrentDirectory(void *userData,
    uint32_t bufferCapacity, char *buffer)
{
    StartupTestState *state = (StartupTestState *)userData;
    const uint32_t bytes = (uint32_t)strlen(state->currentDirectory) + 1;
    RecordEvent(state, StartupTestDirectory);
    CHECK(bufferCapacity == ApplicationDirectoryQueryBytes);
    CHECK(bytes <= bufferCapacity);
    (void)memcpy(buffer, state->currentDirectory, bytes);
    return bytes - 1;
}

static int32_t GetSystemMetric(void *userData, int32_t metric)
{
    StartupTestState *state = (StartupTestState *)userData;
    if (metric == 0) {
        RecordEvent(state, StartupTestMetricWidth);
        return 1920;
    }
    CHECK(metric == 1);
    RecordEvent(state, StartupTestMetricHeight);
    return 1080;
}

static void ReportStatus(void *userData, const char *message,
    int32_t argument1, int32_t argument2)
{
    StartupTestState *state = (StartupTestState *)userData;
    RecordEvent(state, StartupTestStatus);
    CHECK(strcmp(message, "Debug and status report on ") == 0);
    CHECK(argument1 == 0 && argument2 == 0);
}

static int32_t CoInitialize(void *userData, void *reserved)
{
    StartupTestState *state = (StartupTestState *)userData;
    RecordEvent(state, StartupTestComInitialize);
    CHECK(reserved == NULL);
    return 0;
}

static void *FindWindow(void *userData, const char *className,
                         const char *windowTitle)
{
    StartupTestState *state = (StartupTestState *)userData;
    RecordEvent(state, StartupTestFindWindow);
    CHECK(strcmp(className, "WinSJBClass") == 0);
    CHECK(strcmp(windowTitle, CleanWindowTitleAnsi) == 0);
    return state->existingWindow;
}

static int32_t IsIconic(void *userData, void *window)
{
    StartupTestState *state = (StartupTestState *)userData;
    RecordEvent(state, StartupTestIsIconic);
    CHECK(window == state->existingWindow);
    return 0;
}

static void SetForegroundWindow(void *userData, void *window)
{
    StartupTestState *state = (StartupTestState *)userData;
    RecordEvent(state, StartupTestForeground);
    CHECK(window == state->existingWindow);
}

static void SendMessage(void *userData, void *window, uint32_t message,
    uintptr_t wparam, intptr_t lparam)
{
    StartupTestState *state = (StartupTestState *)userData;
    RecordEvent(state, StartupTestSendMessage);
    CHECK(window == state->existingWindow);
    CHECK(state->messageCount < 3);
    CHECK(lparam == 0);
    CHECK(wparam == (state->messageCount == 0 ? 0u : 1u));
    state->messageIds[state->messageCount++] = message;
}

static void *LoadIcon(void *userData, void *instance, uint32_t resourceId)
{
    (void)userData;
    (void)instance;
    (void)resourceId;
    return NULL;
}

static void *GetStockObject(void *userData, uint32_t objectId)
{
    (void)userData;
    (void)objectId;
    return NULL;
}

static uint16_t RegisterClass(void *userData,
    const ApplicationWindowClass *windowClass)
{
    (void)userData;
    (void)windowClass;
    return 0;
}

static void *LoadCursor(void *userData, void *instance, uint32_t resourceId)
{
    (void)userData;
    (void)instance;
    (void)resourceId;
    return NULL;
}

static void *CreateWindow(void *userData,
    const ApplicationWindowCreateParameters *parameters)
{
    (void)userData;
    (void)parameters;
    return NULL;
}

static int32_t UpdateWindow(void *userData, void *window)
{
    (void)userData;
    (void)window;
    return 0;
}

static void *SetFocus(void *userData, void *window)
{
    (void)userData;
    (void)window;
    return NULL;
}

static VideoPlayer *AllocateVideoPlayer(void *userData,
    uint32_t nativeByteCount)
{
    StartupTestState *state = (StartupTestState *)userData;
    ++state->allocationCount;
    CHECK(nativeByteCount == ApplicationVideoPlayerNativeBytes);
    return NULL;
}

static intptr_t ApplicationWindowCallback DummyWindowProcedure(
    void *window, uint32_t message, uintptr_t wparam, intptr_t lparam)
{
    (void)window;
    (void)message;
    (void)wparam;
    (void)lparam;
    return 0;
}

static void TestOrderAndDuplicateInstanceEarlyReturn(void)
{
    StartupTestState fake = { 0 };
    static TextCatalogStorage textStorage;
    TextCatalog catalog = {
        textStorage.primaryHeader, textStorage.primaryIndex,
        &textStorage.primaryText, textStorage.mediaIndex,
        &textStorage.mediaText
    };
    TextSelection selection = { &catalog, NULL };
    GraphicsStartupState graphics = { 0 };
    ApplicationWindowStartupStorage startup = { 0 };
    ApplicationWindowStartupState startupCells;
    ApplicationWindowStartupRequest request = {
        &fake, 2, &selection, DummyWindowProcedure
    };
    ApplicationDirectoryOperations directoryOperations = {
        &fake, GetCurrentDirectory
    };
    GraphicsStartupOperations graphicsOperations = { 0 };
    ApplicationWindowOperations windowOperations = { 0 };
    ApplicationWindowStartupOperations operations = { 0 };
    const char title[] = "Main menu";
    uint32_t index;

    (void)memcpy(fake.currentDirectory, "C:\\Pharaoh\\",
        sizeof("C:\\Pharaoh\\"));
    fake.existingWindow = &fake;
    *catalog.primaryText = (void *)title;
    catalog.primaryIndex[9].textOffset = 0;
    selection.current = "stale title";
    graphicsOperations.userData = &fake;
    graphicsOperations.getSystemMetric = GetSystemMetric;
    graphicsOperations.reportStatus = ReportStatus;
    windowOperations.userData = &fake;
    windowOperations.findWindow = FindWindow;
    windowOperations.isIconic = IsIconic;
    windowOperations.setForegroundWindow = SetForegroundWindow;
    windowOperations.sendMessage = SendMessage;
    windowOperations.loadIcon = LoadIcon;
    windowOperations.getStockObject = GetStockObject;
    windowOperations.registerClass = RegisterClass;
    windowOperations.loadCursor = LoadCursor;
    windowOperations.getSystemMetric = GetSystemMetric;
    windowOperations.createWindow = CreateWindow;
    windowOperations.updateWindow = UpdateWindow;
    windowOperations.setFocus = SetFocus;
    operations.userData = &fake;
    operations.directoryOperations = &directoryOperations;
    operations.graphicsOperations = &graphicsOperations;
    operations.windowOperations = &windowOperations;
    operations.coInitialize = CoInitialize;
    operations.allocateVideoPlayer = AllocateVideoPlayer;

    ApplicationWindowStartupBind(&startupCells, &startup);
    memset(startup.resetState.preWindowFlags, 0xff,
        sizeof(startup.resetState.preWindowFlags));
    startup.resetState.preWindowStatus = UINT8_C(0xff);
    for (index = 0; index < ApplicationWindowResetWordCount;
         ++index) {
        startup.resetState.preWindowWords[index] = -1;
    }

    CHECK(ApplicationWindowInitialize(&startupCells, &graphics,
        &request, &operations) == 0);
    CHECK(strcmp(startup.directory.path, fake.currentDirectory) == 0);
    CHECK(startup.directory.runtimeErrno == 0);
    CHECK(startup.randomGenerator.seed1 == UINT32_C(0x54657687));
    CHECK(startup.randomGenerator.seed2 == UINT32_C(0x72641663));
    CHECK(startup.randomGenerator.seed3 == UINT32_C(0x34518632));
    for (index = 0; index < ApplicationWindowResetFlagCount;
         ++index) {
        CHECK(startup.resetState.preWindowFlags[index] == 0);
    }
    CHECK(startup.resetState.preWindowStatus == 0);
    for (index = 0; index < ApplicationWindowResetWordCount;
         ++index) {
        CHECK(startup.resetState.preWindowWords[index] == 0);
    }
    CHECK(selection.current == title);
    CHECK(startup.geometry.windowWidth == 800);
    CHECK(startup.geometry.windowHeight == 600);
    CHECK(graphics.screenWidth == 800 && graphics.screenHeight == 600);
    CHECK(graphics.desktopWidth == 1920 && graphics.desktopHeight == 1080);
    CHECK(graphics.modeStatusByte == 1);
    CHECK(fake.messageCount == 3);
    CHECK(fake.messageIds[0] == ApplicationWindowMessageSetFocus);
    CHECK(fake.messageIds[1] == ApplicationWindowMessageShowWindow);
    CHECK(fake.messageIds[2] == ApplicationWindowMessageActivateApp);
    CHECK(fake.allocationCount == 0);
    CHECK(fake.events[0] == StartupTestDirectory);
    CHECK(fake.events[1] == StartupTestMetricWidth);
    CHECK(fake.events[2] == StartupTestMetricHeight);
    CHECK(fake.events[3] == StartupTestStatus);
    CHECK(fake.events[4] == StartupTestComInitialize);
    CHECK(fake.events[5] == StartupTestFindWindow);
    CHECK(fake.events[6] == StartupTestIsIconic);
    CHECK(fake.events[7] == StartupTestForeground);
}

int main(void)
{
    TestOrderAndDuplicateInstanceEarlyReturn();
    return 0;
}
