#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ddraw.h>

#include <stdio.h>
#include <string.h>

#include "platform/WindowsGraphics.h"

static uint32_t ReleaseGraphicsInterface(void *userData,
    void *graphicsInterface)
{
    IUnknown *const unknown = (IUnknown *)graphicsInterface;
    (void)userData;
    return unknown->lpVtbl->Release(unknown);
}

static int32_t HostCreateSurface(void *userData, void *directDrawDevice,
    const DirectDrawSurfaceDescription *source, void **surface)
{
    DDSURFACEDESC description;
    LPDIRECTDRAWSURFACE created = NULL;
    LPDIRECTDRAW draw = (LPDIRECTDRAW)directDrawDevice;
    (void)userData;

    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    description.dwFlags = source->flags;
    description.dwWidth = source->width;
    description.dwHeight = source->height;
    description.ddsCaps.dwCaps = source->capabilities;
    const HRESULT result = draw->lpVtbl->CreateSurface(draw, &description,
        &created, NULL);
    *surface = created;
    return (int32_t)result;
}

static int32_t LockSurface(void *userData, void *surface, uint32_t flags,
    DirectDrawSurfaceLockResult *result)
{
    DDSURFACEDESC description;
    LPDIRECTDRAWSURFACE drawSurface = (LPDIRECTDRAWSURFACE)surface;
    (void)userData;

    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    const HRESULT status = drawSurface->lpVtbl->Lock(drawSurface, NULL,
        &description, flags, NULL);
    if (status == DD_OK) {
        result->pixels = description.lpSurface;
        result->width = description.dwWidth;
        result->height = description.dwHeight;
        result->pixelMasks.red = description.ddpfPixelFormat.dwRBitMask;
        result->pixelMasks.green = description.ddpfPixelFormat.dwGBitMask;
        result->pixelMasks.blue = description.ddpfPixelFormat.dwBBitMask;
        /* A windowed XRGB surface receives the host's 16-bit frame. The
           frame is 565, the format of Windows' 16-bit display emulation in
           which the original runs; its colour constants (the editor status
           0xFAC1, orange-red) assume it. */
        if (description.ddpfPixelFormat.dwRGBBitCount == 32u &&
                description.ddpfPixelFormat.dwRBitMask == 0x00ff0000u &&
                description.ddpfPixelFormat.dwGBitMask == 0x0000ff00u &&
                description.ddpfPixelFormat.dwBBitMask == 0x000000ffu) {
            result->pixelMasks.red = 0xf800u;
            result->pixelMasks.green = 0x07e0u;
            result->pixelMasks.blue = 0x001fu;
        }
    }
    return (int32_t)status;
}

static void UnlockSurface(void *userData, void *surface)
{
    LPDIRECTDRAWSURFACE drawSurface = (LPDIRECTDRAWSURFACE)surface;
    (void)userData;
    (void)drawSurface->lpVtbl->Unlock(drawSurface, NULL);
}

static int32_t HostCreateClipper(void *userData, void *directDrawDevice,
    void **clipper)
{
    LPDIRECTDRAWCLIPPER created = NULL;
    LPDIRECTDRAW draw = (LPDIRECTDRAW)directDrawDevice;
    (void)userData;
    const HRESULT result = draw->lpVtbl->CreateClipper(draw, 0, &created,
        NULL);
    *clipper = created;
    return (int32_t)result;
}

static int32_t SetClipperWindow(void *userData, void *clipper,
    void *window)
{
    LPDIRECTDRAWCLIPPER drawClipper = (LPDIRECTDRAWCLIPPER)clipper;
    (void)userData;
    return (int32_t)drawClipper->lpVtbl->SetHWnd(drawClipper, 0,
        (HWND)window);
}

static int32_t AttachSurfaceClipper(void *userData, void *surface,
    void *clipper)
{
    LPDIRECTDRAWSURFACE drawSurface = (LPDIRECTDRAWSURFACE)surface;
    (void)userData;
    return (int32_t)drawSurface->lpVtbl->SetClipper(drawSurface,
        (LPDIRECTDRAWCLIPPER)clipper);
}

static int32_t GetSurfacePixelMasks(void *userData, void *surface,
    DirectDrawPixelMasks *masks)
{
    DDSURFACEDESC description;
    LPDIRECTDRAWSURFACE drawSurface = (LPDIRECTDRAWSURFACE)surface;
    (void)userData;

    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    description.dwFlags = DDSD_PIXELFORMAT;
    description.ddpfPixelFormat.dwSize = sizeof(description.ddpfPixelFormat);
    const HRESULT result = drawSurface->lpVtbl->GetSurfaceDesc(drawSurface,
        &description);
    if (result == DD_OK) {
        masks->red = description.ddpfPixelFormat.dwRBitMask;
        masks->green = description.ddpfPixelFormat.dwGBitMask;
        masks->blue = description.ddpfPixelFormat.dwBBitMask;
    }
    return (int32_t)result;
}

static void HostUpdateWindow(void *userData, void *window)
{
    (void)userData;
    (void)UpdateWindow((HWND)window);
}

static int32_t FillSurface(void *userData, void *surface, uint32_t flags,
    uint32_t fillColor)
{
    DDBLTFX effects;
    LPDIRECTDRAWSURFACE drawSurface = (LPDIRECTDRAWSURFACE)surface;
    (void)userData;
    memset(&effects, 0, sizeof(effects));
    effects.dwSize = sizeof(effects);
    effects.dwFillColor = fillColor;
    return (int32_t)drawSurface->lpVtbl->Blt(drawSurface, NULL, NULL, NULL,
        flags, &effects);
}

static void OutputSurfaceDebug(void *userData, const char *format,
    const void *surface)
{
    char text[160];
    (void)userData;
    (void)snprintf(text, sizeof(text), format,
        (unsigned int)(uintptr_t)surface);
    OutputDebugStringA(text);
}

static void *GetDeviceContext(void *userData, void *window)
{
    (void)userData;
    return GetDC((HWND)window);
}

static int32_t GetDeviceCapability(void *userData, void *deviceContext,
    int32_t capability)
{
    (void)userData;
    return GetDeviceCaps((HDC)deviceContext, capability);
}

static void ReleaseDeviceContext(void *userData, void *window,
    void *deviceContext)
{
    (void)userData;
    (void)ReleaseDC((HWND)window, (HDC)deviceContext);
}

static int32_t GetSystemMetric(void *userData, int32_t metric)
{
    (void)userData;
    return GetSystemMetrics(metric);
}

static uint32_t HostGetPaletteEntries(void *userData, void *palette,
    uint32_t firstEntry, uint32_t entryCount,
    GraphicsPaletteEntry *entries)
{
    (void)userData;
    return GetPaletteEntries((HPALETTE)palette, firstEntry, entryCount,
        (LPPALETTEENTRY)entries);
}

static int32_t CreateDirectDraw(void *userData, const void *driverGuid,
    void **directDrawDevice, void *outerUnknown)
{
    LPDIRECTDRAW draw = NULL;
    (void)userData;
    const HRESULT result = DirectDrawCreate((GUID *)driverGuid, &draw,
        (IUnknown *)outerUnknown);
    *directDrawDevice = draw;
    return (int32_t)result;
}

static int32_t HostSetCooperativeLevel(void *userData,
    void *directDrawDevice, void *mainWindow, uint32_t flags)
{
    LPDIRECTDRAW draw = (LPDIRECTDRAW)directDrawDevice;
    (void)userData;
    return (int32_t)draw->lpVtbl->SetCooperativeLevel(draw,
        (HWND)mainWindow, flags);
}

static int32_t HostGetWindowLong(void *userData, void *window, int32_t index)
{
    (void)userData;
    return (int32_t)GetWindowLongA((HWND)window, index);
}

static void HostSetWindowLong(void *userData, void *window, int32_t index,
    uint32_t value)
{
    (void)userData;
    (void)SetWindowLongA((HWND)window, index, (LONG)value);
}

static void *GetWindowMenu(void *userData, void *window)
{
    (void)userData;
    return GetMenu((HWND)window);
}

static int32_t HostAdjustWindowRect(void *userData,
    GraphicsWindowRect *rect, uint32_t style, int32_t hasMenu,
    uint32_t extendedStyle)
{
    RECT nativeRect = { rect->left, rect->top, rect->right, rect->bottom };
    (void)userData;
    const BOOL result = AdjustWindowRectEx(&nativeRect, style,
        hasMenu != 0, extendedStyle);
    rect->left = nativeRect.left;
    rect->top = nativeRect.top;
    rect->right = nativeRect.right;
    rect->bottom = nativeRect.bottom;
    return result != 0;
}

static int32_t SetWindowPosition(void *userData, void *window,
    int32_t insertAfter, int32_t x, int32_t y, int32_t width,
    int32_t height, uint32_t flags)
{
    (void)userData;
    return SetWindowPos((HWND)window, (HWND)(INT_PTR)insertAfter, x, y,
        width, height, flags) != 0;
}

static int32_t GetWorkArea(void *userData, GraphicsWindowRect *rect)
{
    RECT nativeRect;
    (void)userData;
    const BOOL result = SystemParametersInfoA(SPI_GETWORKAREA, 0,
        &nativeRect, 0);
    if (result != 0) {
        rect->left = nativeRect.left;
        rect->top = nativeRect.top;
        rect->right = nativeRect.right;
        rect->bottom = nativeRect.bottom;
    }
    return result != 0;
}

static int32_t HostGetWindowRect(void *userData, void *window,
    GraphicsWindowRect *rect)
{
    RECT nativeRect;
    (void)userData;
    const BOOL result = GetWindowRect((HWND)window, &nativeRect);
    if (result != 0) {
        rect->left = nativeRect.left;
        rect->top = nativeRect.top;
        rect->right = nativeRect.right;
        rect->bottom = nativeRect.bottom;
    }
    return result != 0;
}

static int32_t HostSetDisplayMode(void *userData, void *directDrawDevice,
    uint32_t width, uint32_t height, uint32_t bitsPerPixel)
{
    LPDIRECTDRAW draw = (LPDIRECTDRAW)directDrawDevice;
    (void)userData;
    return (int32_t)draw->lpVtbl->SetDisplayMode(draw, width, height,
        bitsPerPixel);
}

static void HostSetFocus(void *userData, void *window)
{
    (void)userData;
    (void)SetFocus((HWND)window);
}

void WindowsGraphicsBindPlatformOperations(
    GraphicsStartupOperations *operations)
{
    operations->releaseGraphicsInterface = ReleaseGraphicsInterface;
    operations->createSurface = HostCreateSurface;
    operations->lockSurface = LockSurface;
    operations->unlockSurface = UnlockSurface;
    operations->createClipper = HostCreateClipper;
    operations->setClipperWindow = SetClipperWindow;
    operations->attachSurfaceClipper = AttachSurfaceClipper;
    operations->getSurfacePixelMasks = GetSurfacePixelMasks;
    operations->updateWindow = HostUpdateWindow;
    operations->fillSurface = FillSurface;
    operations->outputSurfaceDebug = OutputSurfaceDebug;
    operations->getDeviceContext = GetDeviceContext;
    operations->getDeviceCapability = GetDeviceCapability;
    operations->releaseDeviceContext = ReleaseDeviceContext;
    operations->getSystemMetric = GetSystemMetric;
    operations->getPaletteEntries = HostGetPaletteEntries;
    operations->createDirectDraw = CreateDirectDraw;
    operations->setCooperativeLevel = HostSetCooperativeLevel;
    operations->getWindowLong = HostGetWindowLong;
    operations->setWindowLong = HostSetWindowLong;
    operations->getWindowMenu = GetWindowMenu;
    operations->adjustWindowRect = HostAdjustWindowRect;
    operations->setWindowPosition = SetWindowPosition;
    operations->getWorkArea = GetWorkArea;
    operations->getWindowRect = HostGetWindowRect;
    operations->setDisplayMode = HostSetDisplayMode;
    operations->setFocus = HostSetFocus;
}
