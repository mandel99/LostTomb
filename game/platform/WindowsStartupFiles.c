#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "platform/WindowsStartupFiles.h"

static ReadOnlyFile *OpenReadFile(void *userData,
    const char *filename)
{
    FILE *file = NULL;
    (void)userData;
    (void)fopen_s(&file, filename, "rb");
    return (ReadOnlyFile *)file;
}

static size_t ReadFileSize(void *userData, ReadOnlyFile *file)
{
    (void)userData;
    return (size_t)_filelength(_fileno((FILE *)file));
}

static size_t ReadFileElements(void *userData, void *destination,
    size_t elementSize, size_t elementCount, ReadOnlyFile *file)
{
    (void)userData;
    return fread(destination, elementSize, elementCount, (FILE *)file);
}

static int32_t SeekReadFile(void *userData, ReadOnlyFile *file,
    int32_t offset, int32_t origin)
{
    (void)userData;
    return fseek((FILE *)file, offset, origin);
}

static void CloseReadFile(void *userData, ReadOnlyFile *file)
{
    (void)userData;
    (void)fclose((FILE *)file);
}

static int32_t OpenFileSizeHandle(void *userData, const char *filename,
    uint32_t nativeFlags)
{
    HANDLE file;
    SECURITY_ATTRIBUTES security;
    (void)userData;
    if (nativeFlags != FileOpenFlagsNative8000) {
        return -1;
    }
    security.nLength = sizeof(security);
    security.lpSecurityDescriptor = NULL;
    security.bInheritHandle = TRUE;
    file = CreateFileA(filename, GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return -1;
    }
    return (int32_t)(uintptr_t)file;
}

static int32_t GetFileSizeHandle(void *userData, int32_t fileHandle)
{
    const DWORD size = GetFileSize((HANDLE)(uintptr_t)(uint32_t)fileHandle,
        NULL);
    (void)userData;
    return size == INVALID_FILE_SIZE ? -1 : (int32_t)size;
}

static int32_t CloseFileSizeHandle(void *userData, int32_t fileHandle)
{
    (void)userData;
    return CloseHandle((HANDLE)(uintptr_t)(uint32_t)fileHandle) != 0;
}

_Static_assert(FILE_BEGIN == SEEK_SET && FILE_CURRENT == SEEK_CUR &&
    FILE_END == SEEK_END, "native seek origins must match Win32 file origins");

int32_t WindowsStartupHandleRead(int32_t handle,
    void *destination, uint32_t byteCount)
{
    DWORD bytesRead = 0;
    if (ReadFile((HANDLE)(uintptr_t)(uint32_t)handle, destination,
            byteCount, &bytesRead, NULL) == 0) return -1;
    return (int32_t)bytesRead;
}

int32_t WindowsStartupHandleSeek(int32_t handle,
    int32_t offset, int32_t origin)
{
    return (int32_t)SetFilePointer((HANDLE)(uintptr_t)(uint32_t)handle,
        offset, NULL, (DWORD)origin);
}

static int32_t OpenTextFile(void *userData,
    const char *filename, uint32_t flags)
{
    (void)userData;
    return _open(filename, (int)flags);
}

static uint32_t TextFileSize(void *userData, int32_t file)
{
    (void)userData;
    return (uint32_t)_filelength(file);
}

static int32_t ReadTextFile(void *userData, int32_t file,
    void *destination, uint32_t byteCount)
{
    (void)userData;
    return _read(file, destination, byteCount);
}

static void CloseTextFile(void *userData, int32_t file)
{
    (void)userData;
    (void)_close(file);
}

static void *AllocateBytes(void *userData, uint32_t byteCount)
{
    (void)userData;
    return malloc(byteCount);
}

static void ReleaseBytes(void *userData, void *allocation)
{
    (void)userData;
    free(allocation);
}

static void ReportIniError(void *userData, const char *message)
{
    const WindowsStartupFileStatus *const status =
        (const WindowsStartupFileStatus *)userData;
    StatusLogFormat(message, NULL, 0, status->state,
        status->operations);
}

static uint32_t HostDriveType(void *userData, const char *rootPath)
{
    (void)userData;
    return GetDriveTypeA(rootPath);
}

static int32_t VolumeInformation(void *userData, const char *rootPath,
    char *label, uint32_t labelCapacity, uint32_t *serial,
    uint32_t *maximumComponentLength, uint32_t *filesystemFlags,
    char *filesystemName, uint32_t filesystemNameCapacity)
{
    DWORD nativeSerial = 0;
    DWORD nativeMaximumLength = 0;
    DWORD nativeFlags = 0;
    (void)userData;
    const BOOL result = GetVolumeInformationA(rootPath, label,
        labelCapacity, &nativeSerial, &nativeMaximumLength,
        &nativeFlags, filesystemName, filesystemNameCapacity);
    if (result != 0) {
        *serial = nativeSerial;
        *maximumComponentLength = nativeMaximumLength;
        *filesystemFlags = nativeFlags;
    }
    return result != 0;
}

static int32_t DiskFreeSpace(void *userData, const char *rootPath,
    StartupMediaDiskSpace *space)
{
    DWORD sectors = 0;
    DWORD bytes = 0;
    DWORD freeClusters = 0;
    DWORD totalClusters = 0;
    (void)userData;
    const BOOL result = GetDiskFreeSpaceA(rootPath, &sectors, &bytes,
        &freeClusters, &totalClusters);
    if (result != 0) {
        space->sectorsPerCluster = sectors;
        space->bytesPerSector = bytes;
        space->freeClusters = freeClusters;
        space->totalClusters = totalClusters;
    }
    return result != 0;
}

static uintptr_t HostCreateFile(void *userData, const char *path,
    uint32_t access, uint32_t shareMode, void *securityAttributes,
    uint32_t disposition, uint32_t flags, uintptr_t templateFile)
{
    (void)userData;
    return (uintptr_t)CreateFileA(path, access, shareMode,
        (LPSECURITY_ATTRIBUTES)securityAttributes, disposition, flags,
        (HANDLE)templateFile);
}

static uint32_t HostFileSize(void *userData, uintptr_t handle)
{
    (void)userData;
    return GetFileSize((HANDLE)handle, NULL);
}

static int32_t HostCloseHandle(void *userData, uintptr_t handle)
{
    (void)userData;
    return CloseHandle((HANDLE)handle) != 0;
}

void WindowsStartupFileOperationsBind(
    FileReadOperations *files,
    FileSizeOperations *fileSizes,
    TextFileOperations *texts,
    SettingsIniOperations *ini,
    StartupMediaProbeOperations *media)
{
    memset(files, 0, sizeof(*files));
    files->open = OpenReadFile;
    files->size = ReadFileSize;
    files->read = ReadFileElements;
    files->seek = SeekReadFile;
    files->close = CloseReadFile;

    memset(fileSizes, 0, sizeof(*fileSizes));
    fileSizes->openFile = OpenFileSizeHandle;
    fileSizes->getFileSize = GetFileSizeHandle;
    fileSizes->closeFile = CloseFileSizeHandle;

    memset(texts, 0, sizeof(*texts));
    texts->open = OpenTextFile;
    texts->size = TextFileSize;
    texts->readText = ReadTextFile;
    texts->close = CloseTextFile;
    texts->allocate = AllocateBytes;
    texts->release = ReleaseBytes;

    memset(ini, 0, sizeof(*ini));
    ini->allocate = AllocateBytes;
    ini->release = ReleaseBytes;
    ini->showErrorStatus = ReportIniError;

    memset(media, 0, sizeof(*media));
    media->getDriveType = HostDriveType;
    media->getVolumeInformation = VolumeInformation;
    media->getDiskFreeSpace = DiskFreeSpace;
    media->createFile = HostCreateFile;
    media->getFileSize = HostFileSize;
    media->closeHandle = HostCloseHandle;
}
