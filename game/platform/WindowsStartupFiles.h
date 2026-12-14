#pragma once

#include "runtime/ApplicationMediaProbe.h"
#include "runtime/FileLoading.h"
#include "runtime/FileSize.h"
#include "runtime/SettingsIni.h"
#include "runtime/StatusLogFormat.h"
#include "runtime/TextLoading.h"

typedef struct WindowsStartupFileStatus {
    StatusLogFormatState *state;
    const StatusLogFormatOperations *operations;
} WindowsStartupFileStatus;

/* These use the same Win32 HANDLE representation as fileSizes->openFile.
   A HANDLE from that provider must never be passed to CRT _read/_lseek. */
int32_t WindowsStartupHandleRead(int32_t handle,
    void *destination, uint32_t byteCount);
int32_t WindowsStartupHandleSeek(int32_t handle,
    int32_t offset, int32_t origin);

void WindowsStartupFileOperationsBind(
    FileReadOperations *files,
    FileSizeOperations *fileSizes,
    TextFileOperations *texts,
    SettingsIniOperations *ini,
    StartupMediaProbeOperations *media);
