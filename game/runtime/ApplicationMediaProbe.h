#pragma once

#include <stdint.h>

enum {
    StartupMediaRootBytes = 4,
    StartupMediaPathBytes = 256,
    StartupMediaVolumeLabelBytes = 200,
    StartupMediaFilesystemNameBytes = 52,
    StartupMediaFilesystemNameArgument = 50,
    StartupMediaDriveTypeCdrom = 5,
    StartupMediaOpenExisting = 3,
    StartupMediaShareRead = 1
};

#define StartupMediaGenericRead UINT32_C(0x80000000)
#define StartupMediaFileFlags UINT32_C(0x60000001)
#define StartupMediaInvalidHandle UINTPTR_MAX
#define StartupMediaFileSizeError UINT32_MAX

typedef struct StartupMediaDiskSpace {
    uint32_t sectorsPerCluster;
    uint32_t bytesPerSector;
    uint32_t freeClusters;
    uint32_t totalClusters;
} StartupMediaDiskSpace;

typedef struct StartupMediaDriveState {
    /* Original DAT_007027D4: the pre-scan string copied to detect whether
       0x00426810 replaced it. Its wider application meaning is unresolved. */
    char probeSeed[StartupMediaRootBytes];
} StartupMediaDriveState;

typedef struct StartupMediaProbeOperations {
    void *userData;
    /* GetDriveTypeA, IAT 0x0056F038 */
    uint32_t (*getDriveType)(void *userData, const char *rootPath);
    /* GetVolumeInformationA, IAT 0x0056F034 */
    int32_t (*getVolumeInformation)(
        void *userData, const char *rootPath, char *volumeLabel,
        uint32_t volumeLabelCapacity, uint32_t *volumeSerialNumber,
        uint32_t *maximumComponentLength, uint32_t *filesystemFlags,
        char *filesystemName, uint32_t filesystemNameCapacity);
    /* GetDiskFreeSpaceA, IAT 0x0056F048 */
    int32_t (*getDiskFreeSpace)(
        void *userData, const char *rootPath,
        StartupMediaDiskSpace *diskSpace);
    /* CreateFileA, IAT 0x0056F04C */
    uintptr_t (*createFile)(
        void *userData, const char *path, uint32_t desiredAccess,
        uint32_t shareMode, void *securityAttributes,
        uint32_t creationDisposition, uint32_t flagsAndAttributes,
        uintptr_t templateFile);
    /* GetFileSize, IAT 0x0056F054 */
    uint32_t (*getFileSize)(void *userData, uintptr_t fileHandle);
    /* CloseHandle, IAT 0x0056F050 */
    int32_t (*closeHandle)(void *userData, uintptr_t handle);
} StartupMediaProbeOperations;

/* Original 0x004265D0. Returns the native status code for one media file. */
uint32_t StartupMediaCheckFile(
    const StartupMediaProbeOperations *operations,
    const char *driveRoot, const char *relativePath,
    uint32_t expectedFileSize);

/* Original 0x00426810. Starts with the previously selected drive root and
   replaces it with the first CD drive containing the expected intro movie. */
void StartupMediaFindDrive(
    const StartupMediaDriveState *state,
    const StartupMediaProbeOperations *operations,
    char driveRoot[StartupMediaRootBytes]);

/* Original 0x004268C0. Detects the optional media drive. A missing CD or
   mismatched file leaves detectedDriveLetter unchanged and is not fatal. */
uint32_t ApplicationProbeMediaDrive(
    const StartupMediaDriveState *state,
    const StartupMediaProbeOperations *operations,
    uint8_t *detectedDriveLetter);
