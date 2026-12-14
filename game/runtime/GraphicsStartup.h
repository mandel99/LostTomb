#pragma once

#include "core/StaticObjects.h"

#include <stdint.h>

typedef struct CityWarningClearContext CityWarningClearContext;
typedef struct GraphicsScreenResizeContext
    GraphicsScreenResizeContext;

typedef struct GraphicsPaletteEntry {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint8_t flags;
} GraphicsPaletteEntry;

typedef struct GraphicsWindowRect {
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
} GraphicsWindowRect;

GraphicsWindowRect *GraphicsWindowRectInitialize(
    GraphicsWindowRect *rectangle, int32_t left, int32_t top,
    int32_t right, int32_t bottom);

typedef struct DirectDrawSurfaceDescription {
    uint32_t structureSize;
    uint32_t flags;
    uint32_t width;
    uint32_t height;
    uint32_t capabilities;
} DirectDrawSurfaceDescription;

typedef struct DirectDrawPixelMasks {
    uint32_t red;
    uint32_t green;
    uint32_t blue;
} DirectDrawPixelMasks;

typedef struct DirectDrawSurfaceLockResult {
    void *pixels;
    uint32_t width;
    uint32_t height;
    DirectDrawPixelMasks pixelMasks;
} DirectDrawSurfaceLockResult;

/* 0x006DE518 is also the screen fade and the pixel effect's object. */
typedef ScreenFade GraphicsSurfaceContext;

typedef struct GraphicsStartupState {
    uint32_t displayInitializationInProgress; /* 0x005E06B0 */
    int32_t displaySessionActive; /* 0x00E390E0 */
    uint32_t frameRenderingEnabled; /* 0x00E3912C */
    uint8_t redrawRequested; /* 0x00E38DCA */
    GraphicsSurfaceContext surfaceContext;
    void *graphicsInterface;
    void *graphicsClipper;
    void *backBufferSurface;
    void *primarySurface;
    void *backBufferPixels;
    void *directDrawDevice;
    int32_t primarySurfaceLockStatus;
    int32_t displayModeSelection;
    int32_t colorModeSelection;
    int32_t previousDisplayMode;
    int32_t previousColorMode;
    int32_t screenWidth;
    int32_t screenHeight;
    int32_t colorModeCode;
    int32_t surfacePixelFormatSelection;
    uint8_t modeStatusByte;
    void *mainWindow;
    int32_t renderWidth; /* 0x00E38DB0 */
    int32_t renderHeight; /* 0x00E38DAC */
    int32_t uiOriginX;
    int32_t uiOriginY;
    int32_t rgb565PitchBytes;
    uint32_t framebufferBytes;
    int32_t viewportHeight;
    int32_t hitWidth;
    int32_t hitHeight;
    GraphicsWindowRect displayRectangle;
    int32_t desktopWidth;
    int32_t desktopHeight;
    uint32_t desktopColorDepth;
    int32_t windowOffsetX;
    int32_t windowOffsetY;
    /* Host preview policy. The original renderer could promote a windowed
       session to exclusive mode on post-16-bit desktops; the clean host keeps
       an explicitly requested windowed session windowed. */
    uint8_t keepWindowedMode;
    GraphicsPaletteEntry palette[256];
} GraphicsStartupState;

typedef struct GraphicsStartupOperations {
    void *userData;
    uint32_t (*releaseGraphicsInterface)(void *userData,
                                           void *graphicsInterface);
    int32_t (*createSurface)(void *userData, void *directDrawDevice,
                              const DirectDrawSurfaceDescription *description,
                              void **surface);
    int32_t (*lockSurface)(void *userData, void *surface, uint32_t flags,
                            DirectDrawSurfaceLockResult *result);
    void (*unlockSurface)(void *userData, void *surface);
    int32_t (*createClipper)(void *userData, void *directDrawDevice,
                              void **clipper);
    int32_t (*setClipperWindow)(void *userData, void *clipper,
                                  void *window);
    int32_t (*attachSurfaceClipper)(void *userData, void *surface,
                                      void *clipper);
    int32_t (*getSurfacePixelMasks)(void *userData, void *surface,
                                       DirectDrawPixelMasks *masks);
    int32_t (*getCurrentWindowId)(void *userData);
    void (*outputSurfaceDebug)(void *userData, const char *format,
                                 const void *surface);
    void (*updateWindow)(void *userData, void *window);
    int32_t (*fillSurface)(void *userData, void *surface,
                            uint32_t flags, uint32_t fillColor);
    void (*reportStatus)(void *userData, const char *message,
                          int32_t argument1, int32_t argument2);
    void *(*getDeviceContext)(void *userData, void *window);
    int32_t (*getDeviceCapability)(void *userData, void *deviceContext,
                                    int32_t capability);
    void (*releaseDeviceContext)(void *userData, void *window,
                                   void *deviceContext);
    int32_t (*getSystemMetric)(void *userData, int32_t metric);
    uint32_t (*getPaletteEntries)(void *userData, void *palette,
                                    uint32_t firstEntry, uint32_t entryCount,
                                    GraphicsPaletteEntry *entries);
    int32_t (*createDirectDraw)(void *userData, const void *driverGuid,
                                  void **directDrawDevice,
                                  void *outerUnknown);
    int32_t (*setCooperativeLevel)(void *userData,
                                     void *directDrawDevice,
                                     void *mainWindow, uint32_t flags);
    int32_t (*getWindowLong)(void *userData, void *window,
                               int32_t index);
    void (*setWindowLong)(void *userData, void *window, int32_t index,
                            uint32_t value);
    void *(*getWindowMenu)(void *userData, void *window);
    int32_t (*adjustWindowRect)(void *userData,
                                  GraphicsWindowRect *rect,
                                  uint32_t style, int32_t hasMenu,
                                  uint32_t extendedStyle);
    int32_t (*setWindowPosition)(void *userData, void *window,
                                   int32_t insertAfter, int32_t x,
                                   int32_t y, int32_t width, int32_t height,
                                   uint32_t flags);
    int32_t (*getWorkArea)(void *userData,
                             GraphicsWindowRect *rect);
    int32_t (*getWindowRect)(void *userData, void *window,
                               GraphicsWindowRect *rect);
    int32_t (*setDisplayMode)(void *userData, void *directDrawDevice,
                                uint32_t width, uint32_t height,
                                uint32_t bitsPerPixel);
    void (*setFocus)(void *userData, void *window);
    const GraphicsScreenResizeContext *screenResize;
    const CityWarningClearContext *cityWarningClear;
    void (*dispatchMessage)(void *userData, uint32_t message,
                             int32_t argument1, int32_t argument2);
} GraphicsStartupOperations;

/* Original entry 0x00426EE0. Releases clipper/surfaces in native order,
   clears the mapped back-buffer pixel pointer, and optionally releases the
   DirectDraw device. */
int32_t GraphicsResourcesRelease(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations,
    int32_t releaseDevice);

/* Native entry 0x00426FF0 creates the primary/back surfaces, probes lockability,
   installs a window clipper when windowed, and records the primary pixel masks. */
int32_t GraphicsSurfacesCreate(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations);

/* Native entry 0x00426F60. Updates the native window and clears the back
   DirectDraw surface, then the front one only when the back fill succeeded. */
int32_t GraphicsSurfacesClear(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations);

/* Native entries 0x004CFD60 and 0x004CFDC0. The first selects the logical
   dimensions; the second commits dependent geometry and resizes/focuses the
   application window. */
void GraphicsDisplaySizeSelect(
    GraphicsStartupState *state, int32_t displayMode);
void GraphicsDisplayConfigure(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations,
    int32_t displayMode);

/* Native entry 0x004D0480 binds front/back surfaces to the fade context,
   probes both lock pointers, and accepts only RGB565 or RGB555. */
int32_t GraphicsSurfaceContextInitialize(
    GraphicsSurfaceContext *context,
    void *frontSurface, void *backSurface,
    const GraphicsStartupOperations *operations);

/* Native entry 0x00427480 creates an off-screen surface with the exact caps
   and dimensions requested by the caller. */
void *GraphicsOffscreenSurfaceCreate(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations,
    uint32_t width, uint32_t height, int32_t systemMemory);

/* Native entry 0x00427510 maps HRESULT values to the character used by the
   status message. */
char GraphicsHresultErrorCharacter(int32_t result);

/* Original entry 0x00426B40. Selects the windowed/full-screen path from the
   desktop and configured render dimensions, then initializes DirectDraw. */
int32_t GraphicsEnableDirectDraw(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations);

/* Original entry 0x004D0060. Handles DirectDraw enable, flip-surface fallback,
   persisted mode values, surface-context setup, and debug output. */
int32_t GraphicsDeviceInitialize(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations);

/* Status messages reported by the session routines. */
extern const char graphicsBeginErrorMessage[];
extern const char graphicsDeviceReleasedMessage[];

/* Original entry 0x004D01E0. Releases the auxiliary interface when present;
   the display session is released only when active. */
void GraphicsSessionRelease(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations,
    int32_t releaseDevice);

/* Original entry 0x004D0220. The native routine ignores the clear result and
   leaves displayInitializationInProgress set when device initialization
   fails. */
int32_t GraphicsSessionBegin(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations);
