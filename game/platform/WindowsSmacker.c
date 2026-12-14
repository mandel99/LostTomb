#include "platform/WindowsSmacker.h"

#include <ddraw.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(DDSURFACEDESC) == 0x6c,
    "Smacker lock description uses the native 108-byte DirectDraw layout");
_Static_assert(sizeof(MEMORYSTATUS) == 0x20,
    "native GlobalMemoryStatus call uses the 32-byte Win32 structure");

static void ReportStatus(void *userData,
    const char *message, const char *detail, int32_t value)
{
    WindowsSmacker *const backend = userData;
    StatusLogFormat(message, detail, value, backend->statusState,
        backend->statusOperations);
}

static void BindSoundToMiles(void *userData, void *audioDriver)
{
    WindowsSmacker *const backend = userData;
    (void)backend->soundUseMiles(audioDriver);
}

static void MakeGameMediaPath(void *userData, const char *filename,
    char *path, uint32_t pathCapacity)
{
    (void)userData;
    if (pathCapacity != 0) {
        (void)snprintf(path, pathCapacity, "%s", filename);
    }
}

static int32_t ProbeMediaPath(void *userData, const char *path)
{
    FILE *file = NULL;
    (void)userData;
    if (fopen_s(&file, path, "rb") != 0 || file == NULL) {
        return 0;
    }
    (void)fclose(file);
    return 1;
}

static void ResolveMediaPath(void *userData, char *path,
    uint32_t pathCapacity)
{
    WindowsSmacker *const backend = userData;
    if (backend->resolveMediaPath != NULL) {
        backend->resolveMediaPath(backend->mediaUserData, path,
            pathCapacity);
    }
}

static void *OpenMovie(void *userData, const char *path,
    uint32_t soundFlags, uint32_t firstFrame)
{
    WindowsSmacker *const backend = userData;
    backend->movieHandle = backend->openMovie(path, soundFlags,
        firstFrame);
    return backend->movieHandle;
}

static void CloseMediaResources(void *userData)
{
    WindowsSmacker *const backend = userData;
    if (backend->closeMediaResources != NULL) {
        backend->closeMediaResources(backend->mediaUserData);
    }
}

static int32_t AvailableMemory(void *userData)
{
    (void)userData;
    /* Native 0x004CFF20 returns dwAvailPhys, not the page file. */
    return (int32_t)WindowsAvailablePhysicalMemory();
}

static int32_t WaitForMovie(void *userData, void *movie)
{
    WindowsSmacker *const backend = userData;
    return backend->waitForMovie(movie);
}

static int32_t LockSurface(void *userData, void *surface, void *rect,
    SmackerSurfaceDescription *description, uint32_t flags,
    void *event)
{
    LPDIRECTDRAWSURFACE const drawSurface = surface;
    (void)userData;
    return (int32_t)drawSurface->lpVtbl->Lock(drawSurface, rect,
        (DDSURFACEDESC *)(void *)description, flags, event);
}

static int32_t RestoreSurface(void *userData, void *surface)
{
    LPDIRECTDRAWSURFACE const drawSurface = surface;
    (void)userData;
    return (int32_t)drawSurface->lpVtbl->Restore(drawSurface);
}

static int32_t ConvertSurfaceError(void *userData, int32_t result)
{
    (void)userData;
    return (int32_t)GraphicsHresultErrorCharacter(result);
}

static void SmackToBuffer(void *userData, void *movie, int32_t x,
    int32_t y, int32_t destinationPitch, uint32_t movieHeight,
    void *surfacePixels, uint32_t surfaceBufferMode)
{
    WindowsSmacker *const backend = userData;
    backend->toBuffer(movie, x, y, destinationPitch, movieHeight,
        surfacePixels, surfaceBufferMode);
}

static void SmackDoFrame(void *userData, void *movie)
{
    WindowsSmacker *const backend = userData;
    backend->doFrame(movie);
}

static int32_t UnlockSurface(void *userData, void *surface,
    void *surfacePixels)
{
    LPDIRECTDRAWSURFACE const drawSurface = surface;
    (void)userData;
    return (int32_t)drawSurface->lpVtbl->Unlock(drawSurface, surfacePixels);
}

static void SmackNextFrame(void *userData, void *movie)
{
    WindowsSmacker *const backend = userData;
    backend->nextFrame(movie);
}

static void CloseMovie(void *userData, void *movie)
{
    WindowsSmacker *const backend = userData;
    backend->closeMovie(movie);
    if (backend->movieHandle == movie) {
        backend->movieHandle = NULL;
    }
}

static void ReportUserStop(void *userData, const char *path)
{
    ReportStatus(userData, "OK: SMK user stop:", path, 0);
}

static void ReportMemoryAfterStop(void *userData, int32_t value)
{
    ReportStatus(userData, "MEM: Max alloc after:", NULL, value);
}

int32_t WindowsSmackerOpenLibrary(WindowsSmacker *backend)
{
    memset(backend, 0, sizeof(*backend));
    backend->module = LoadLibraryA("SMACKW32.DLL");
    if (backend->module == NULL) {
        return 0;
    }

#define BIND_SMACKER(field, exportName) do { \
    FARPROC address = GetProcAddress(backend->module, exportName); \
    if (address == NULL) goto missingExport; \
    memcpy(&backend->field, &address, sizeof(backend->field)); \
} while (0)
    BIND_SMACKER(soundUseMiles, "_SmackSoundUseMSS@4");
    BIND_SMACKER(openMovie, "_SmackOpen@12");
    BIND_SMACKER(waitForMovie, "_SmackWait@4");
    BIND_SMACKER(toBuffer, "_SmackToBuffer@28");
    BIND_SMACKER(doFrame, "_SmackDoFrame@4");
    BIND_SMACKER(nextFrame, "_SmackNextFrame@4");
    BIND_SMACKER(closeMovie, "_SmackClose@4");
#undef BIND_SMACKER
    return 1;

missingExport:
    WindowsSmackerCloseLibrary(backend);
    return 0;
}

void WindowsSmackerCloseLibrary(WindowsSmacker *backend)
{
    if (backend->module != NULL) {
        (void)FreeLibrary(backend->module);
    }
    memset(backend, 0, sizeof(*backend));
}

void WindowsSmackerBindOperations(
    WindowsSmacker *backend,
    SmackerMovieOpenOperations *movieOpen,
    SmackerVideoDrawOperations *videoDraw,
    SmackerWindowVideoStopOperations *videoStop)
{
    memset(movieOpen, 0, sizeof(*movieOpen));
    movieOpen->userData = backend;
    movieOpen->bindSoundToMiles = BindSoundToMiles;
    movieOpen->reportStatus = ReportStatus;
    movieOpen->makeGameMediaPath = MakeGameMediaPath;
    movieOpen->probeMediaPath = ProbeMediaPath;
    movieOpen->resolveMediaPath = ResolveMediaPath;
    movieOpen->openMovie = OpenMovie;
    movieOpen->closeMediaResources = CloseMediaResources;
    movieOpen->availableMemory = AvailableMemory;
    movieOpen->videoDrawOperations = videoDraw;

    memset(videoDraw, 0, sizeof(*videoDraw));
    videoDraw->userData = backend;
    videoDraw->waitForMovie = WaitForMovie;
    videoDraw->lockSurface = LockSurface;
    videoDraw->restoreSurface = RestoreSurface;
    videoDraw->convertSurfaceError = ConvertSurfaceError;
    videoDraw->reportStatus = ReportStatus;
    videoDraw->smackToBuffer = SmackToBuffer;
    videoDraw->smackDoFrame = SmackDoFrame;
    videoDraw->unlockSurface = UnlockSurface;
    videoDraw->smackNextFrame = SmackNextFrame;
    videoDraw->closeMovie = CloseMovie;
    videoDraw->closeMediaResources = CloseMediaResources;
    videoDraw->availableMemory = AvailableMemory;

    memset(videoStop, 0, sizeof(*videoStop));
    videoStop->userData = backend;
    videoStop->resolveMediaPath = ResolveMediaPath;
    videoStop->closeMovie = CloseMovie;
    videoStop->closeMediaResources = CloseMediaResources;
    videoStop->reportUserStop = ReportUserStop;
    videoStop->availableMemory = AvailableMemory;
    videoStop->reportMemoryAfterStop = ReportMemoryAfterStop;
}
