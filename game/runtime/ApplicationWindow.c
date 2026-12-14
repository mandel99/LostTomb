#include "runtime/ApplicationWindow.h"

#include <stddef.h>

enum ApplicationCursorResourceId {
    ApplicationCursorResourceDefault = 0x66,
    ApplicationCursorResourceSword = 0x88,
    ApplicationCursorResourceClearLand = 0x82,
    ApplicationCursorResourceBoatDownB = 0x93,
    ApplicationCursorResourceBoatFigureA = 0x90,
    ApplicationCursorResourceBoatFigureB = 0x91,
    ApplicationCursorResourceBoatDownA = 0x92,
    ApplicationCursorResourceBoat = 0x8e,
    ApplicationCursorResourcePersonDirection = 0x96,
    ApplicationCursorResourceCart = 0x95,
    ApplicationCursorResourceBow = 0x94,
    ApplicationCursorResourceParticlesB = 0x99,
    ApplicationCursorResourceParticlesA = 0x98,
    ApplicationCursorResourceParticlesD = 0x9b,
    ApplicationCursorResourceParticlesC = 0x9a,
    ApplicationCursorResourceCombat = 0x9c,
    ApplicationCursorResourceBoatHorizontal = 0x9d,
    ApplicationCursorResourceBoatRight = 0x9f,
    ApplicationCursorResourceBoatBrush = 0xa0
};

static const char nativeWindowClassName[] = "WinSJBClass";

typedef struct ApplicationCursorResource {
    ApplicationCursor cursor;
    uint32_t resourceId;
} ApplicationCursorResource;

static const ApplicationCursorResource cursorResources[
    ApplicationWindowCursorCount] = {
    { ApplicationCursorDefault, ApplicationCursorResourceDefault },
    { ApplicationCursorSword, ApplicationCursorResourceSword },
    { ApplicationCursorClearLand, ApplicationCursorResourceClearLand },
    { ApplicationCursorBoatDownB, ApplicationCursorResourceBoatDownB },
    { ApplicationCursorBoatFigureA, ApplicationCursorResourceBoatFigureA },
    { ApplicationCursorBoatFigureB, ApplicationCursorResourceBoatFigureB },
    { ApplicationCursorBoatDownA, ApplicationCursorResourceBoatDownA },
    { ApplicationCursorBoat, ApplicationCursorResourceBoat },
    { ApplicationCursorPersonDirection, ApplicationCursorResourcePersonDirection },
    { ApplicationCursorCart, ApplicationCursorResourceCart },
    { ApplicationCursorBow, ApplicationCursorResourceBow },
    { ApplicationCursorParticlesB, ApplicationCursorResourceParticlesB },
    { ApplicationCursorParticlesA, ApplicationCursorResourceParticlesA },
    { ApplicationCursorParticlesD, ApplicationCursorResourceParticlesD },
    { ApplicationCursorParticlesC, ApplicationCursorResourceParticlesC },
    { ApplicationCursorCombat, ApplicationCursorResourceCombat },
    { ApplicationCursorBoatHorizontal, ApplicationCursorResourceBoatHorizontal },
    { ApplicationCursorBoatRight, ApplicationCursorResourceBoatRight },
    { ApplicationCursorBoatBrush, ApplicationCursorResourceBoatBrush }
};

_Static_assert(sizeof(cursorResources) / sizeof(cursorResources[0]) ==
    ApplicationWindowCursorCount, "native cursor resource count");

static int32_t FocusExistingWindow(
    const ApplicationWindowOperations *operations, void *window)
{
    if (operations->isIconic(operations->userData, window) != 0) {
        operations->openIcon(operations->userData, window);
    }
    operations->setForegroundWindow(operations->userData, window);
    operations->sendMessage(operations->userData, window,
        ApplicationWindowMessageSetFocus, 0, 0);
    operations->sendMessage(operations->userData, window,
        ApplicationWindowMessageShowWindow, 1, 0);
    operations->sendMessage(operations->userData, window,
        ApplicationWindowMessageActivateApp, 1, 0);
    return 0;
}

static int32_t RegisterNativeWindowClass(
    const ApplicationWindowRequest *request,
    const ApplicationWindowOperations *operations)
{
    ApplicationWindowClass windowClass;
    windowClass.style = 0;
    windowClass.windowProcedure = request->windowProcedure;
    windowClass.classExtraBytes = 0;
    windowClass.windowExtraBytes = 0;
    windowClass.instance = request->instance;
    windowClass.icon = operations->loadIcon(operations->userData,
        request->instance, ApplicationWindowClassIcon);
    windowClass.cursor = NULL;
    windowClass.backgroundBrush = operations->getStockObject(
        operations->userData, ApplicationWindowBlackBrush);
    windowClass.menuName = NULL;
    windowClass.className = nativeWindowClassName;
    return operations->registerClass(operations->userData,
        &windowClass) != 0;
}

static void LoadNativeCursors(ApplicationWindowState *state,
    const ApplicationWindowRequest *request,
    const ApplicationWindowOperations *operations)
{
    uint32_t cursorIndex;
    for (cursorIndex = 0;
         cursorIndex < ApplicationWindowCursorCount;
         ++cursorIndex) {
        const ApplicationCursorResource *const resource =
            &cursorResources[cursorIndex];
        state->cursors[resource->cursor] = operations->loadCursor(
            operations->userData, request->instance,
            resource->resourceId);
    }
}

int32_t ApplicationWindowCreate(
    ApplicationWindowState *state,
    const ApplicationWindowRequest *request,
    const ApplicationWindowOperations *operations)
{
    void *existingWindow = operations->findWindow(operations->userData,
        nativeWindowClassName, request->windowTitle);
    if (existingWindow != NULL) {
        return FocusExistingWindow(operations, existingWindow);
    }

    if (RegisterNativeWindowClass(request, operations) == 0) {
        return 0;
    }

    LoadNativeCursors(state, request, operations);
    state->instance = request->instance;

    int32_t windowHeight = operations->getSystemMetric(
        operations->userData, ApplicationWindowMetricHeight);
    int32_t windowWidth = operations->getSystemMetric(
        operations->userData, ApplicationWindowMetricWidth);
    const ApplicationWindowCreateParameters parameters = {
        ApplicationWindowExtendedStyle,
        nativeWindowClassName,
        request->windowTitle,
        ApplicationWindowStyle,
        0,
        0,
        windowWidth,
        windowHeight,
        NULL,
        NULL,
        request->instance,
        NULL
    };
    state->window = operations->createWindow(operations->userData,
        &parameters);
    if (state->window == NULL) {
        return 0;
    }

    (void)operations->updateWindow(operations->userData, state->window);
    (void)operations->setFocus(operations->userData, state->window);
    return 1;
}
