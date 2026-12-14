#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <string.h>

#include "platform/WindowsApplicationWindow.h"

static void *HostFindWindow(void *userData, const char *className,
    const char *windowTitle)
{
    (void)userData;
    /* Diagnostic only: a capture run must not hand over to an already
       running game window (such as the original opened for comparison). */
    if (GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CAPTURE", NULL, 0) != 0) {
        return NULL;
    }
    return FindWindowA(className, windowTitle);
}

static int32_t HostIsIconic(void *userData, void *window)
{
    (void)userData;
    return IsIconic((HWND)window) != 0;
}

static void HostOpenIcon(void *userData, void *window)
{
    (void)userData;
    (void)OpenIcon((HWND)window);
}

static void HostSetForegroundWindow(void *userData, void *window)
{
    (void)userData;
    (void)SetForegroundWindow((HWND)window);
}

static void HostSendMessage(void *userData, void *window, uint32_t message,
    uintptr_t wparam, intptr_t lparam)
{
    (void)userData;
    (void)SendMessageA((HWND)window, message, (WPARAM)wparam,
        (LPARAM)lparam);
}

static void *HostLoadIcon(void *userData, void *instance, uint32_t resourceId)
{
    (void)userData;
    return LoadIconA((HINSTANCE)instance,
        MAKEINTRESOURCEA((WORD)resourceId));
}

static void *HostGetStockObject(void *userData, uint32_t objectId)
{
    (void)userData;
    return GetStockObject((int)objectId);
}

static uint16_t HostRegisterClass(void *userData,
    const ApplicationWindowClass *description)
{
    WNDCLASSA windowClass;
    (void)userData;

    windowClass.style = description->style;
    windowClass.lpfnWndProc = (WNDPROC)description->windowProcedure;
    windowClass.cbClsExtra = description->classExtraBytes;
    windowClass.cbWndExtra = description->windowExtraBytes;
    windowClass.hInstance = (HINSTANCE)description->instance;
    windowClass.hIcon = (HICON)description->icon;
    windowClass.hCursor = (HCURSOR)description->cursor;
    windowClass.hbrBackground = (HBRUSH)description->backgroundBrush;
    windowClass.lpszMenuName = description->menuName;
    windowClass.lpszClassName = description->className;
    return (uint16_t)RegisterClassA(&windowClass);
}

static void *HostLoadCursor(void *userData, void *instance,
    uint32_t resourceId)
{
    (void)userData;
    return LoadCursorA((HINSTANCE)instance,
        MAKEINTRESOURCEA((WORD)resourceId));
}

static int32_t GetSystemMetric(void *userData, int32_t metric)
{
    (void)userData;
    return GetSystemMetrics(metric);
}

static void *HostCreateWindow(void *userData,
    const ApplicationWindowCreateParameters *parameters)
{
    (void)userData;
    return CreateWindowExA(parameters->extendedStyle,
        parameters->className, parameters->windowTitle, parameters->style,
        parameters->x, parameters->y, parameters->width,
        parameters->height, (HWND)parameters->parentWindow,
        (HMENU)parameters->menu, (HINSTANCE)parameters->instance,
        parameters->creationParameter);
}

static int32_t HostUpdateWindow(void *userData, void *window)
{
    (void)userData;
    return UpdateWindow((HWND)window) != 0;
}

static void *HostSetFocus(void *userData, void *window)
{
    (void)userData;
    return SetFocus((HWND)window);
}

void WindowsApplicationWindowOperationsInitialize(
    ApplicationWindowOperations *operations)
{
    memset(operations, 0, sizeof(*operations));
    operations->findWindow = HostFindWindow;
    operations->isIconic = HostIsIconic;
    operations->openIcon = HostOpenIcon;
    operations->setForegroundWindow = HostSetForegroundWindow;
    operations->sendMessage = HostSendMessage;
    operations->loadIcon = HostLoadIcon;
    operations->getStockObject = HostGetStockObject;
    operations->registerClass = HostRegisterClass;
    operations->loadCursor = HostLoadCursor;
    operations->getSystemMetric = GetSystemMetric;
    operations->createWindow = HostCreateWindow;
    operations->updateWindow = HostUpdateWindow;
    operations->setFocus = HostSetFocus;
}
