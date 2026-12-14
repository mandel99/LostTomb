#pragma once

#include <stdint.h>

enum {
    ApplicationWindowClassIcon = 141,
    ApplicationWindowBlackBrush = 4,
    ApplicationWindowMetricWidth = 0,
    ApplicationWindowMetricHeight = 1,
    ApplicationWindowCursorCount = 19,
    ApplicationWindowMessageSetFocus = 0x0007,
    ApplicationWindowMessageShowWindow = 0x0018,
    ApplicationWindowMessageActivateApp = 0x001c
};

#define ApplicationWindowStyle UINT32_C(0x90080000)
#define ApplicationWindowExtendedStyle UINT32_C(0x00040000)

#if defined(_MSC_VER)
#define ApplicationWindowCallback __stdcall
#elif defined(__i386__) && defined(__GNUC__)
#define ApplicationWindowCallback __attribute__((stdcall))
#else
#define ApplicationWindowCallback
#endif

typedef intptr_t (ApplicationWindowCallback *
    ApplicationWindowProcedure)(void *window, uint32_t message,
                                       uintptr_t wparam, intptr_t lparam);

typedef enum ApplicationCursor {
    ApplicationCursorDefault,
    ApplicationCursorSword,
    ApplicationCursorClearLand,
    ApplicationCursorBoatDownB,
    ApplicationCursorBoatFigureA,
    ApplicationCursorBoatFigureB,
    ApplicationCursorBoatDownA,
    ApplicationCursorBoat,
    ApplicationCursorPersonDirection,
    ApplicationCursorCart,
    ApplicationCursorBow,
    ApplicationCursorParticlesB,
    ApplicationCursorParticlesA,
    ApplicationCursorParticlesD,
    ApplicationCursorParticlesC,
    ApplicationCursorCombat,
    ApplicationCursorBoatHorizontal,
    ApplicationCursorBoatRight,
    ApplicationCursorBoatBrush
} ApplicationCursor;

typedef struct ApplicationWindowClass {
    uint32_t style;
    ApplicationWindowProcedure windowProcedure;
    int32_t classExtraBytes;
    int32_t windowExtraBytes;
    void *instance;
    void *icon;
    void *cursor;
    void *backgroundBrush;
    const char *menuName;
    const char *className;
} ApplicationWindowClass;

typedef struct ApplicationWindowRequest {
    void *instance;
    const char *windowTitle;
    ApplicationWindowProcedure windowProcedure;
} ApplicationWindowRequest;

typedef struct ApplicationWindowCreateParameters {
    uint32_t extendedStyle;
    const char *className;
    const char *windowTitle;
    uint32_t style;
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
    void *parentWindow;
    void *menu;
    void *instance;
    void *creationParameter;
} ApplicationWindowCreateParameters;

typedef struct ApplicationWindowState {
    void *window;
    void *cursors[ApplicationWindowCursorCount];
    void *currentCursor; /* Cached selected handle from native 0x004CF460. */
    void *instance; /* module handle kept for the window (native cell E39144) */
} ApplicationWindowState;

typedef struct ApplicationWindowOperations {
    void *userData;
    void *(*findWindow)(void *userData, const char *className,
                         const char *windowTitle);
    int32_t (*isIconic)(void *userData, void *window);
    void (*openIcon)(void *userData, void *window);
    void (*setForegroundWindow)(void *userData, void *window);
    void (*sendMessage)(void *userData, void *window, uint32_t message,
                         uintptr_t wparam, intptr_t lparam);
    void *(*loadIcon)(void *userData, void *instance, uint32_t resourceId);
    void *(*getStockObject)(void *userData, uint32_t objectId);
    uint16_t (*registerClass)(void *userData,
                              const ApplicationWindowClass *windowClass);
    void *(*loadCursor)(void *userData, void *instance, uint32_t resourceId);
    int32_t (*getSystemMetric)(void *userData, int32_t metric);
    void *(*createWindow)(
        void *userData,
        const ApplicationWindowCreateParameters *parameters);
    int32_t (*updateWindow)(void *userData, void *window);
    void *(*setFocus)(void *userData, void *window);
} ApplicationWindowOperations;

/* Exact Win32 window-creation sub-block inside native 0x004CF960. Duplicate
   instance, registration-failure and creation-failure paths all return zero. */
int32_t ApplicationWindowCreate(
    ApplicationWindowState *state,
    const ApplicationWindowRequest *request,
    const ApplicationWindowOperations *operations);
