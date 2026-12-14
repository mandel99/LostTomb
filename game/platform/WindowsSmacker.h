#pragma once

#define WIN32_LEAN_AND_MEAN
#include "platform/WindowsPhysicalMemory.h"
#include <windows.h>

#include "runtime/GraphicsStartup.h"
#include "runtime/SmackerWindowVideoStart.h"
#include "runtime/StatusLogFormat.h"

typedef struct WindowsSmacker {
    HMODULE module;
    int (WINAPI *soundUseMiles)(void *audioDriver);
    void *(WINAPI *openMovie)(const char *path, uint32_t soundFlags,
        uint32_t firstFrame);
    int (WINAPI *waitForMovie)(void *movie);
    void (WINAPI *toBuffer)(void *movie, int32_t x, int32_t y,
        int32_t destinationPitch, uint32_t movieHeight,
        void *surfacePixels, uint32_t surfaceBufferMode);
    void (WINAPI *doFrame)(void *movie);
    void (WINAPI *nextFrame)(void *movie);
    void (WINAPI *closeMovie)(void *movie);
    void *movieHandle;
    GraphicsStartupState *graphics;
    StatusLogFormatState *statusState;
    const StatusLogFormatOperations *statusOperations;
    void *mediaUserData;
    void (*resolveMediaPath)(void *userData, char *path,
        uint32_t pathCapacity);
    void (*closeMediaResources)(void *userData);
} WindowsSmacker;

int32_t WindowsSmackerOpenLibrary(WindowsSmacker *backend);
void WindowsSmackerCloseLibrary(WindowsSmacker *backend);
void WindowsSmackerBindOperations(
    WindowsSmacker *backend,
    SmackerMovieOpenOperations *movieOpen,
    SmackerVideoDrawOperations *videoDraw,
    SmackerWindowVideoStopOperations *videoStop);
