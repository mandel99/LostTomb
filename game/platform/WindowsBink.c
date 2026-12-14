#include "platform/WindowsBink.h"

#include <stddef.h>
#include <string.h>
#include <ddraw.h>

_Static_assert(sizeof(DDSURFACEDESC) == sizeof(VideoSurfaceDesc) &&
    offsetof(DDSURFACEDESC, lPitch) == offsetof(VideoSurfaceDesc, pitch) &&
    offsetof(DDSURFACEDESC, lpSurface) ==
        offsetof(VideoSurfaceDesc, surface),
    "DirectDraw surface description layout");

int32_t WindowsBinkOpenLibrary(WindowsBink *backend)
{
    memset(backend, 0, sizeof(*backend));
    backend->module = LoadLibraryA("binkw32.dll");
    if (backend->module == NULL) {
        return 0;
    }

#define BIND_BINK(field, exportName) do { \
    FARPROC address = GetProcAddress(backend->module, exportName); \
    if (address == NULL) goto missingExport; \
    memcpy(&backend->field, &address, sizeof(backend->field)); \
} while (0)
    BIND_BINK(open, "_BinkOpen@8");
    BIND_BINK(close, "_BinkClose@4");
    BIND_BINK(bufferClose, "_BinkBufferClose@4");
    BIND_BINK(doFrame, "_BinkDoFrame@4");
    BIND_BINK(nextFrame, "_BinkNextFrame@4");
    BIND_BINK(service, "_BinkService@4");
    BIND_BINK(wait, "_BinkWait@4");
    BIND_BINK(getError, "_BinkGetError@0");
    BIND_BINK(setSoundSystem, "_BinkSetSoundSystem@8");
    BIND_BINK(surfaceType, "_BinkDDSurfaceType@4");
    BIND_BINK(copyToBuffer, "_BinkCopyToBuffer@28");
    BIND_BINK(openMiles, "_BinkOpenMiles@4");
#undef BIND_BINK
    return 1;

missingExport:
    WindowsBinkCloseLibrary(backend);
    return 0;
}

void WindowsBinkCloseLibrary(WindowsBink *backend)
{
    if (backend->module != NULL) {
        (void)FreeLibrary(backend->module);
    }
    memset(backend, 0, sizeof(*backend));
}

static void CloseMovie(void *userData, void *movie)
{
    ((WindowsBink *)userData)->close(movie);
}

static void CloseBuffer(void *userData, void *buffer)
{
    ((WindowsBink *)userData)->bufferClose(buffer);
}

static void *OpenMovie(void *userData, const char *filename, uint32_t flags)
{
    return ((WindowsBink *)userData)->open(filename, flags);
}

static int32_t SetSoundSystem(void *userData, const void *openMiles,
                                uint32_t soundDevice)
{
    WindowsBink *const backend = (WindowsBink *)userData;
    return backend->setSoundSystem((FARPROC)(uintptr_t)openMiles,
        soundDevice);
}

static void DoFrame(void *userData, void *movie)
{
    ((WindowsBink *)userData)->doFrame(movie);
}

static void NextFrame(void *userData, void *movie)
{
    ((WindowsBink *)userData)->nextFrame(movie);
}

static void Service(void *userData, void *movie)
{
    ((WindowsBink *)userData)->service(movie);
}

static int32_t WaitFrame(void *userData, void *movie)
{
    return ((WindowsBink *)userData)->wait(movie);
}

static const char *LastError(void *userData)
{
    return ((WindowsBink *)userData)->getError();
}

static int32_t LockSurface(void *surface, const void *rect,
    VideoSurfaceDesc *desc, uint32_t flags, void *event)
{
    LPDIRECTDRAWSURFACE drawSurface = (LPDIRECTDRAWSURFACE)surface;
    return (int32_t)drawSurface->lpVtbl->Lock(drawSurface, (LPRECT)rect,
        (LPDDSURFACEDESC)desc, flags, (HANDLE)event);
}

static int32_t RestoreSurface(void *surface)
{
    LPDIRECTDRAWSURFACE drawSurface = (LPDIRECTDRAWSURFACE)surface;
    return (int32_t)drawSurface->lpVtbl->Restore(drawSurface);
}

static int32_t UnlockSurface(void *surface, void *pixels)
{
    LPDIRECTDRAWSURFACE drawSurface = (LPDIRECTDRAWSURFACE)surface;
    return (int32_t)drawSurface->lpVtbl->Unlock(drawSurface, pixels);
}

static int32_t PresentVideoSurface(void *userData, void *primarySurface,
    void *videoSurface, const GraphicsWindowRect *destination,
    int32_t sourceX, int32_t sourceY,
    uint32_t sourceWidth, uint32_t sourceHeight)
{
    WindowsBink *const backend = userData;
    LPDIRECTDRAWSURFACE const display = primarySurface;
    LPDIRECTDRAWSURFACE const source = videoSurface;
    LPDIRECTDRAWSURFACE const frame = backend->presentationSurface;
    const int32_t frameLeft =
        ((int32_t)backend->presentationWidth - (int32_t)sourceWidth) / 2;
    const int32_t frameTop =
        ((int32_t)backend->presentationHeight - (int32_t)sourceHeight) / 2;
    RECT movieRectangle = { frameLeft, frameTop,
        frameLeft + (LONG)sourceWidth, frameTop + (LONG)sourceHeight };
    RECT sourceRectangle = { sourceX, sourceY,
        sourceX + (LONG)sourceWidth, sourceY + (LONG)sourceHeight };
    RECT frameRectangle = { 0, 0,
        (LONG)backend->presentationWidth, (LONG)backend->presentationHeight };
    RECT clientRectangle = { destination->left, destination->top,
        destination->right, destination->bottom };
    DDBLTFX clear = { 0 };
    clear.dwSize = sizeof(clear);
    HRESULT result = frame->lpVtbl->IsLost(frame);
    if (result == DDERR_SURFACELOST) result = frame->lpVtbl->Restore(frame);
    if (result != DD_OK) return (int32_t)result;
    result = frame->lpVtbl->Blt(frame, &frameRectangle,
        NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &clear);
    if (result != DD_OK) return (int32_t)result;
    result = frame->lpVtbl->Blt(frame, &movieRectangle,
        source, &sourceRectangle, DDBLT_WAIT, NULL);
    if (result != DD_OK) return (int32_t)result;
    /* Native 00426F60 leaves black around the centered movie. Present the
       complete composed frame in one operation, as other windowed scenes do. */
    result=display->lpVtbl->Blt(display,&clientRectangle,frame,&frameRectangle,DDBLT_WAIT,NULL);
    if(result==DD_OK && backend->diagnosticFrameLimit!=0){
        ++backend->diagnosticPresented;
        DDSURFACEDESC d={0};d.dwSize=sizeof(d);
        if(frame->lpVtbl->Lock(frame,NULL,&d,DDLOCK_WAIT|DDLOCK_READONLY,NULL)==DD_OK){
            if(d.ddpfPixelFormat.dwRGBBitCount==32){
                ++backend->diagnosticPixelsChecked;
                for(uint32_t y=0;y<backend->presentationHeight;++y){
                    const uint8_t *row=(const uint8_t *)d.lpSurface+(ptrdiff_t)y*d.lPitch;
                    for(uint32_t x=0;x<backend->presentationWidth;++x){
                        uint32_t color;memcpy(&color,row+x*4u,4);
                        if((color&0x00ffffffu)!=0){
                            if((int32_t)x<frameLeft||(int32_t)x>=movieRectangle.right||
                               (int32_t)y<frameTop||(int32_t)y>=movieRectangle.bottom)
                                ++backend->diagnosticMarginNonblack;
                            else ++backend->diagnosticMovieNonblack;
                        }
                    }
                }
            }
            (void)frame->lpVtbl->Unlock(frame,NULL);
        }
    }
    return (int32_t)result;
}

static uint32_t BinkSurfaceType(void *userData, void *surface)
{
    const WindowsVideoBlit *const blit = userData;
    return blit->backend->surfaceType(surface);
}

static int32_t BinkCopyToBuffer(void *userData, void *movie,
    void *destination, int32_t pitch, uint32_t height, uint32_t x,
    uint32_t y, uint32_t flags)
{
    const WindowsVideoBlit *const blit = userData;
    return blit->backend->copyToBuffer(movie, destination, pitch, height,
        (int32_t)x, (int32_t)y, flags);
}

static void ReportBlitError(void *userData, const char *message,
    const char *detail, int32_t code)
{
    const WindowsVideoBlit *const blit = userData;
    StatusLogFormat(message, detail, code, blit->statusState,
        blit->statusOperations);
}

static const char videoPresentError[] = "ERR:SMK video frame blit failed:";

/* The native blit, then the window present of the movie rectangle. */
static void BlitMovie(void *userData, VideoPlayer *player)
{
    WindowsVideoBlit *const blit = userData;
    const BinkMovieHeader *const movie =
        (const BinkMovieHeader *)player->movie;
    int32_t result;

    /* The movie surface has the render size; a frame outside it is skipped
       instead of written past the surface. */
    if (movie != NULL && (player->x < 0 || player->y < 0 ||
            (uint32_t)player->x + movie->width > blit->movieSurfaceWidth ||
            (uint32_t)player->y + movie->height > blit->movieSurfaceHeight)) {
        return;
    }
    if (blit->refreshScreenBounds != NULL) {
        (void)blit->refreshScreenBounds(blit->screenBoundsUserData,
            blit->screenBounds);
    }
    blit->writeToPrimary = 1;
    if (VideoPlayerBlit(&blit->context, player) == 0 ||
        blit->writeToPrimary == 0) {
        return;
    }
    result = PresentVideoSurface(blit->backend, blit->primarySurface,
        blit->movieSurface, blit->screenBounds, player->x, player->y,
        movie->width, movie->height);
    if (result == (int32_t)DDERR_SURFACELOST &&
        RestoreSurface(blit->primarySurface) == DD_OK) {
        result = PresentVideoSurface(blit->backend, blit->primarySurface,
            blit->movieSurface, blit->screenBounds, player->x, player->y,
            movie->width, movie->height);
    }
    if (result != DD_OK) {
        StatusLogFormat(videoPresentError, NULL,
            (int32_t)GraphicsHresultErrorCharacter(result) + 1,
            blit->statusState, blit->statusOperations);
    }
}

void WindowsBinkBindVideoOperations(
    WindowsBink *backend, VideoPlayerBackend *player,
    VideoLoopOperations *loop, VideoOpenOperations *open,
    WindowsVideoBlit *blit)
{
    static const char lockError[] =
        "ERR:SMK releasing write_to_primary, surface lock error:";
    blit->backend = backend;
    blit->operations.userData = blit;
    blit->operations.lock = LockSurface;
    blit->operations.restore = RestoreSurface;
    blit->operations.unlock = UnlockSurface;
    blit->operations.binkSurfaceType = BinkSurfaceType;
    blit->operations.binkCopyToBuffer = BinkCopyToBuffer;
    blit->operations.reportError = ReportBlitError;
    memset(&blit->movieOrigin, 0, sizeof(blit->movieOrigin));
    blit->context.surface = &blit->movieSurface;
    blit->context.screenBounds = &blit->movieOrigin;
    blit->context.surfaceDesc = &blit->surfaceDesc;
    blit->context.writeToPrimary = &blit->writeToPrimary;
    blit->context.lockError = lockError;
    blit->context.operations = &blit->operations;
    player->userData = backend;
    player->closeMovie = CloseMovie;
    player->closeBuffer = CloseBuffer;
    loop->playerBackend = player;
    loop->binkUserData = backend;
    loop->blitUserData = blit;
    loop->blitMovie = BlitMovie;
    loop->binkDoFrame = DoFrame;
    loop->binkNextFrame = NextFrame;
    loop->binkService = Service;
    loop->binkWait = WaitFrame;
    loop->binkLastError = LastError;
    open->loopOperations = loop;
    open->binkUserData = backend;
    open->binkOpen = OpenMovie;
    open->openMiles = (const void *const *)&backend->openMiles;
    open->setSoundSystem = SetSoundSystem;
}
