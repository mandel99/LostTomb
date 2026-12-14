#include "runtime/ApplicationWindow.h"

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

enum WindowTestCall {
    WindowTestFind = 1,
    WindowTestIconic,
    WindowTestOpenIcon,
    WindowTestForeground,
    WindowTestSend,
    WindowTestLoadIcon,
    WindowTestStockObject,
    WindowTestRegister,
    WindowTestLoadCursor,
    WindowTestMetric,
    WindowTestCreate,
    WindowTestUpdate,
    WindowTestFocus
};

typedef struct WindowTestState {
    void *existingWindow;
    void *createdWindow;
    int32_t registerResult;
    uint32_t calls[64];
    uint32_t callCount;
    uint32_t cursorIds[ApplicationWindowCursorCount];
    int32_t metricIds[2];
    uint32_t cursorCount;
    uint32_t metricCount;
    uint32_t sentMessages[3];
    uint32_t sentMessageCount;
    void *instanceToken;
    void *iconToken;
    void *brushToken;
} WindowTestState;

static const uint32_t expectedCursorIds[
    ApplicationWindowCursorCount] = {
    0x66, 0x88, 0x82, 0x93, 0x90, 0x91, 0x92, 0x8e, 0x96, 0x95,
    0x94, 0x99, 0x98, 0x9b, 0x9a, 0x9c, 0x9d, 0x9f, 0xa0
};

static void RecordCall(WindowTestState *state, uint32_t call)
{
    CHECK(state->callCount < sizeof(state->calls) / sizeof(state->calls[0]));
    state->calls[state->callCount++] = call;
}

static void *FindWindow(void *userData, const char *className,
                         const char *windowTitle)
{
    WindowTestState *state = (WindowTestState *)userData;
    RecordCall(state, WindowTestFind);
    CHECK(strcmp(className, "WinSJBClass") == 0);
    CHECK(strcmp(windowTitle, "localized title") == 0);
    return state->existingWindow;
}

static int32_t IsIconic(void *userData, void *window)
{
    WindowTestState *state = (WindowTestState *)userData;
    RecordCall(state, WindowTestIconic);
    CHECK(window == state->existingWindow);
    return 1;
}

static void OpenIcon(void *userData, void *window)
{
    WindowTestState *state = (WindowTestState *)userData;
    RecordCall(state, WindowTestOpenIcon);
    CHECK(window == state->existingWindow);
}

static void SetForegroundWindow(void *userData, void *window)
{
    WindowTestState *state = (WindowTestState *)userData;
    RecordCall(state, WindowTestForeground);
    CHECK(window == state->existingWindow);
}

static void SendMessage(void *userData, void *window, uint32_t message,
                         uintptr_t wparam, intptr_t lparam)
{
    WindowTestState *state = (WindowTestState *)userData;
    RecordCall(state, WindowTestSend);
    CHECK(window == state->existingWindow);
    CHECK(wparam == (message == ApplicationWindowMessageSetFocus ?
        0u : 1u));
    CHECK(lparam == 0);
    CHECK(state->sentMessageCount < 3);
    state->sentMessages[state->sentMessageCount++] = message;
}

static void *LoadIcon(void *userData, void *instance, uint32_t resourceId)
{
    WindowTestState *state = (WindowTestState *)userData;
    RecordCall(state, WindowTestLoadIcon);
    CHECK(instance == &state->instanceToken);
    CHECK(resourceId == ApplicationWindowClassIcon);
    return &state->iconToken;
}

static void *GetStockObject(void *userData, uint32_t objectId)
{
    WindowTestState *state = (WindowTestState *)userData;
    RecordCall(state, WindowTestStockObject);
    CHECK(objectId == ApplicationWindowBlackBrush);
    return &state->brushToken;
}

static uint16_t RegisterClass(void *userData,
    const ApplicationWindowClass *windowClass)
{
    WindowTestState *state = (WindowTestState *)userData;
    RecordCall(state, WindowTestRegister);
    CHECK(windowClass->style == 0);
    CHECK(windowClass->windowProcedure != NULL);
    CHECK(windowClass->classExtraBytes == 0);
    CHECK(windowClass->windowExtraBytes == 0);
    CHECK(windowClass->instance == &state->instanceToken);
    CHECK(windowClass->icon == &state->iconToken);
    CHECK(windowClass->cursor == NULL);
    CHECK(windowClass->backgroundBrush == &state->brushToken);
    CHECK(windowClass->menuName == NULL);
    CHECK(strcmp(windowClass->className, "WinSJBClass") == 0);
    return (uint16_t)state->registerResult;
}

static void *LoadCursor(void *userData, void *instance, uint32_t resourceId)
{
    WindowTestState *state = (WindowTestState *)userData;
    const uint32_t index = state->cursorCount++;
    RecordCall(state, WindowTestLoadCursor);
    CHECK(instance == &state->instanceToken);
    CHECK(index < ApplicationWindowCursorCount);
    CHECK(resourceId == expectedCursorIds[index]);
    state->cursorIds[index] = resourceId;
    return (void *)(uintptr_t)(index + 1);
}

static int32_t GetSystemMetric(void *userData, int32_t metric)
{
    WindowTestState *state = (WindowTestState *)userData;
    const uint32_t index = state->metricCount++;
    RecordCall(state, WindowTestMetric);
    CHECK(index < 2);
    state->metricIds[index] = metric;
    return metric == ApplicationWindowMetricWidth ? 1024 : 768;
}

static void *CreateWindow(void *userData,
    const ApplicationWindowCreateParameters *parameters)
{
    WindowTestState *state = (WindowTestState *)userData;
    RecordCall(state, WindowTestCreate);
    CHECK(parameters->extendedStyle ==
        ApplicationWindowExtendedStyle);
    CHECK(strcmp(parameters->className, "WinSJBClass") == 0);
    CHECK(strcmp(parameters->windowTitle, "localized title") == 0);
    CHECK(parameters->style == ApplicationWindowStyle);
    CHECK(parameters->x == 0 && parameters->y == 0);
    CHECK(parameters->width == 1024 && parameters->height == 768);
    CHECK(parameters->parentWindow == NULL && parameters->menu == NULL);
    CHECK(parameters->instance == &state->instanceToken);
    CHECK(parameters->creationParameter == NULL);
    return state->createdWindow;
}

static int32_t UpdateWindow(void *userData, void *window)
{
    WindowTestState *state = (WindowTestState *)userData;
    RecordCall(state, WindowTestUpdate);
    CHECK(window == state->createdWindow);
    return 1;
}

static void *SetFocus(void *userData, void *window)
{
    WindowTestState *state = (WindowTestState *)userData;
    RecordCall(state, WindowTestFocus);
    CHECK(window == state->createdWindow);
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

static const ApplicationWindowOperations testOperations = {
    NULL,
    FindWindow,
    IsIconic,
    OpenIcon,
    SetForegroundWindow,
    SendMessage,
    LoadIcon,
    GetStockObject,
    RegisterClass,
    LoadCursor,
    GetSystemMetric,
    CreateWindow,
    UpdateWindow,
    SetFocus
};

static void TestCreatesFullscreenWindowAndLoadsCursors(void)
{
    WindowTestState fake = { 0 };
    ApplicationWindowOperations operations = testOperations;
    ApplicationWindowRequest request;
    ApplicationWindowState state = { 0 };

    fake.registerResult = 1;
    fake.createdWindow = &fake;
    operations.userData = &fake;
    request.instance = &fake.instanceToken;
    request.windowTitle = "localized title";
    request.windowProcedure = DummyWindowProcedure;

    CHECK(ApplicationWindowCreate(&state, &request, &operations) == 1);
    CHECK(state.window == fake.createdWindow);
    CHECK(fake.cursorCount == ApplicationWindowCursorCount);
    CHECK(fake.metricCount == 2);
    CHECK(fake.metricIds[0] == ApplicationWindowMetricHeight);
    CHECK(fake.metricIds[1] == ApplicationWindowMetricWidth);
    CHECK(fake.calls[0] == WindowTestFind);
    CHECK(fake.calls[1] == WindowTestLoadIcon);
    CHECK(fake.calls[2] == WindowTestStockObject);
    CHECK(fake.calls[3] == WindowTestRegister);
    CHECK(fake.calls[4] == WindowTestLoadCursor);
    CHECK(fake.calls[23] == WindowTestMetric);
    CHECK(fake.calls[24] == WindowTestMetric);
    CHECK(fake.calls[25] == WindowTestCreate);
    CHECK(fake.calls[26] == WindowTestUpdate);
    CHECK(fake.calls[27] == WindowTestFocus);
}

static void TestExistingWindowGetsNativeFocusMessages(void)
{
    WindowTestState fake = { 0 };
    ApplicationWindowOperations operations = testOperations;
    ApplicationWindowRequest request;
    ApplicationWindowState state = { 0 };

    fake.existingWindow = &fake;
    operations.userData = &fake;
    request.instance = &fake.instanceToken;
    request.windowTitle = "localized title";
    request.windowProcedure = DummyWindowProcedure;

    CHECK(ApplicationWindowCreate(&state, &request, &operations) == 0);
    CHECK(fake.callCount == 7);
    CHECK(fake.calls[0] == WindowTestFind);
    CHECK(fake.calls[1] == WindowTestIconic);
    CHECK(fake.calls[2] == WindowTestOpenIcon);
    CHECK(fake.calls[3] == WindowTestForeground);
    CHECK(fake.sentMessageCount == 3);
    CHECK(fake.sentMessages[0] == ApplicationWindowMessageSetFocus);
    CHECK(fake.sentMessages[1] == ApplicationWindowMessageShowWindow);
    CHECK(fake.sentMessages[2] == ApplicationWindowMessageActivateApp);
    CHECK(fake.cursorCount == 0);
    CHECK(fake.registerResult == 0);
    CHECK(state.window == NULL);
}

static void TestRegistrationFailureStopsBeforeCursorLoads(void)
{
    WindowTestState fake = { 0 };
    ApplicationWindowOperations operations = testOperations;
    ApplicationWindowRequest request;
    ApplicationWindowState state = { 0 };

    operations.userData = &fake;
    state.window = &fake;
    request.instance = &fake.instanceToken;
    request.windowTitle = "localized title";
    request.windowProcedure = DummyWindowProcedure;

    CHECK(ApplicationWindowCreate(&state, &request, &operations) == 0);
    CHECK(state.window == &fake);
    CHECK(fake.callCount == 4);
    CHECK(fake.calls[3] == WindowTestRegister);
    CHECK(fake.cursorCount == 0);
    CHECK(fake.metricCount == 0);
}

static void TestCreateFailureStoresNullWindow(void)
{
    WindowTestState fake = { 0 };
    ApplicationWindowOperations operations = testOperations;
    ApplicationWindowRequest request;
    ApplicationWindowState state = { 0 };

    fake.registerResult = 1;
    operations.userData = &fake;
    state.window = &fake;
    request.instance = &fake.instanceToken;
    request.windowTitle = "localized title";
    request.windowProcedure = DummyWindowProcedure;

    CHECK(ApplicationWindowCreate(&state, &request, &operations) == 0);
    CHECK(state.window == NULL);
    CHECK(fake.cursorCount == ApplicationWindowCursorCount);
    CHECK(fake.metricCount == 2);
    CHECK(fake.calls[fake.callCount - 1] == WindowTestCreate);
}

int main(void)
{
    TestCreatesFullscreenWindowAndLoadsCursors();
    TestExistingWindowGetsNativeFocusMessages();
    TestRegistrationFailureStopsBeforeCursorLoads();
    TestCreateFailureStoresNullWindow();
    return 0;
}
