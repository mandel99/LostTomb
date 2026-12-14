#include "platform/WindowsVideoIo.h"
#include "platform/WindowsStartupHost.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdio.h>

static uint32_t VideoTick(void *userData)
{
    (void)userData;
    return GetTickCount();
}

static int32_t PeekRemoveMessage(void *userData,
                                   VideoMessage *message)
{
    MSG nativeMessage;
    WindowsStartupHost *host=userData;
    if(host!=NULL && host->bink.diagnosticFrameLimit!=0 &&
       host->bink.diagnosticPresented>=host->bink.diagnosticFrameLimit &&
       host->bink.diagnosticSkipSent==0){
        host->bink.diagnosticSkipSent=1;
        char path[MAX_PATH];
        DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_VIDEO_STATE",path,sizeof(path));
        if(n>0&&n<sizeof(path)){
            FILE *out=fopen(path,"wb");
            if(out!=NULL){fprintf(out,"{\"frames\":%u,\"pixels_checked\":%u,\"margin_nonblack\":%u,\"movie_nonblack\":%u}\n",
                (unsigned)host->bink.diagnosticPresented,(unsigned)host->bink.diagnosticPixelsChecked,
                (unsigned)host->bink.diagnosticMarginNonblack,(unsigned)host->bink.diagnosticMovieNonblack);fclose(out);}
        }
        *message=(VideoMessage){0};message->messageId=WM_KEYDOWN;message->wparam=VK_SPACE;
        return 1; /* Diagnostic input through the actual native stop branch. */
    }
    if (PeekMessageA(&nativeMessage, NULL, 0, 0, PM_REMOVE) == 0) {
        return 0;
    }
    message->window = nativeMessage.hwnd;
    message->messageId = nativeMessage.message;
    message->wparam = nativeMessage.wParam;
    message->lparam = nativeMessage.lParam;
    message->time = nativeMessage.time;
    message->pointX = nativeMessage.pt.x;
    message->pointY = nativeMessage.pt.y;
    return 1;
}

static MSG NativeMessageFrom(const VideoMessage *message)
{
    MSG nativeMessage;
    nativeMessage.hwnd = (HWND)message->window;
    nativeMessage.message = message->messageId;
    nativeMessage.wParam = (WPARAM)message->wparam;
    nativeMessage.lParam = (LPARAM)message->lparam;
    nativeMessage.time = message->time;
    nativeMessage.pt.x = message->pointX;
    nativeMessage.pt.y = message->pointY;
    return nativeMessage;
}

static void HostTranslateMessage(void *userData,
                              const VideoMessage *message)
{
    const MSG nativeMessage = NativeMessageFrom(message);
    (void)userData;
    (void)TranslateMessage(&nativeMessage);
}

static void HostDispatchMessage(void *userData,
                             const VideoMessage *message)
{
    const MSG nativeMessage = NativeMessageFrom(message);
    (void)userData;
    (void)DispatchMessageA(&nativeMessage);
}

static void HostShowCursor(void *userData, int32_t visible)
{
    (void)userData;
    (void)ShowCursor(visible != 0);
}

static MovieProbeFile *OpenProbeFile(void *userData,
                                              const char *filename,
                                              const char *mode)
{
    FILE *file = NULL;
    (void)userData;
    (void)fopen_s(&file, filename, mode);
    return (MovieProbeFile *)file;
}

static int32_t CloseProbeFile(void *userData, MovieProbeFile *file)
{
    (void)userData;
    return fclose((FILE *)file);
}

static void HostOutputDebugString(void *userData, const char *message)
{
    (void)userData;
    OutputDebugStringA(message);
}

void WindowsVideoIoBind(
    VideoLoopOperations *loop, VideoOpenOperations *open)
{
    loop->tick = VideoTick;
    loop->peekRemoveMessage = PeekRemoveMessage;
    loop->translateMessage = HostTranslateMessage;
    loop->dispatchMessage = HostDispatchMessage;
    loop->showCursor = HostShowCursor;
    open->openProbeFile = OpenProbeFile;
    open->closeProbeFile = CloseProbeFile;
    open->outputDebugString = HostOutputDebugString;
    open->probeMode = "rb";
    open->openError = "Unable to load BINK!\n";
}
