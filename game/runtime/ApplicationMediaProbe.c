#include "runtime/ApplicationMediaProbe.h"

#include <string.h>

enum {
    StartupMediaDriveFirst = 'A',
    StartupMediaDriveLast = 'Z',
    StartupMediaDiskFreeClustersZero = 0,
    StartupMediaDiskFreeClustersInitial = 4
};

#define StartupMediaCapacityUpperBound UINT32_C(0x29dfffff)
#define StartupMediaCapacityLowerBound UINT32_C(0x2ad00001)

static const char requiredFilesystemName[] = "CDFS";
static const char introMoviePath[] = "binks\\high\\Intro_big.bik";

static const struct StartupMediaFile {
    const char *path;
    uint32_t size;
} requiredMediaFiles[] = {
    { "audio\\wavs\\zoo_r.wav", UINT32_C(0x31962) },
    { "audio\\ambient\\hailstorm.mp3", UINT32_C(0x75680) },
    { "audio\\wavs\\bird_r.wav", UINT32_C(0x20c76) },
    { "binks\\high\\intro_big.bik", UINT32_C(0x2d163ec) },
    { "audio\\wavs\\antelop_r.wav", UINT32_C(0x7ff6) }
};

static int AsciiCaseEqual(const char *left, const char *right)
{
    while (*left != '\0' && *right != '\0') {
        unsigned char leftCharacter = (unsigned char)*left++;
        unsigned char rightCharacter = (unsigned char)*right++;

        if (leftCharacter >= (unsigned char)'A' &&
            leftCharacter <= (unsigned char)'Z') {
            leftCharacter = (unsigned char)(leftCharacter +
                ((unsigned char)'a' - (unsigned char)'A'));
        }
        if (rightCharacter >= (unsigned char)'A' &&
            rightCharacter <= (unsigned char)'Z') {
            rightCharacter = (unsigned char)(rightCharacter +
                ((unsigned char)'a' - (unsigned char)'A'));
        }
        if (leftCharacter != rightCharacter) {
            return 0;
        }
    }
    return *left == *right;
}

static void SetDriveRoot(char root[StartupMediaRootBytes],
                           char driveLetter)
{
    root[0] = driveLetter;
    root[1] = ':';
    root[2] = '\\';
    root[3] = '\0';
}

static void JoinMediaPath(char path[StartupMediaPathBytes],
                            const char *driveRoot,
                            const char *relativePath)
{
    const size_t rootBytes = strlen(driveRoot);

    memcpy(path, driveRoot, rootBytes);
    memcpy(path + rootBytes, relativePath, strlen(relativePath) + 1);
}

uint32_t StartupMediaCheckFile(
    const StartupMediaProbeOperations *operations,
    const char *driveRoot, const char *relativePath,
    uint32_t expectedFileSize)
{
    char volumeLabel[StartupMediaVolumeLabelBytes] = { 0 };
    char filesystemName[StartupMediaFilesystemNameBytes] = { 0 };
    uint32_t volumeSerialNumber = UINT32_MAX;
    uint32_t maximumComponentLength = UINT32_MAX;
    uint32_t filesystemFlags = UINT32_MAX;
    StartupMediaDiskSpace diskSpace = {
        UINT32_MAX,
        UINT32_MAX,
        StartupMediaDiskFreeClustersInitial,
        UINT32_MAX
    };
    char path[StartupMediaPathBytes] = { 0 };
    uintptr_t fileHandle;
    uint32_t fileSize;
    uint32_t totalCapacityBytes;
    uint32_t result;

    if (operations->getDriveType(operations->userData, driveRoot) !=
        StartupMediaDriveTypeCdrom) {
        return UINT32_MAX;
    }

    (void)operations->getVolumeInformation(operations->userData,
        driveRoot, volumeLabel, StartupMediaVolumeLabelBytes,
        &volumeSerialNumber, &maximumComponentLength, &filesystemFlags,
        filesystemName, StartupMediaFilesystemNameArgument);
    if (AsciiCaseEqual(requiredFilesystemName, filesystemName) == 0) {
        return 0;
    }

    (void)operations->getDiskFreeSpace(operations->userData, driveRoot,
        &diskSpace);
    if (diskSpace.freeClusters == StartupMediaDiskFreeClustersZero) {
        return 1;
    }

    JoinMediaPath(path, driveRoot, relativePath);
    fileHandle = operations->createFile(operations->userData, path,
        StartupMediaGenericRead,
        StartupMediaShareRead, NULL,
        StartupMediaOpenExisting,
        StartupMediaFileFlags, (uintptr_t)0);
    if (fileHandle == StartupMediaInvalidHandle) {
        (void)operations->closeHandle(operations->userData, fileHandle);
        return 4;
    }

    fileSize = operations->getFileSize(operations->userData, fileHandle);
    if (fileSize == StartupMediaFileSizeError) {
        (void)operations->closeHandle(operations->userData, fileHandle);
        return 5;
    }
    if (fileSize != expectedFileSize) {
        (void)operations->closeHandle(operations->userData, fileHandle);
        return 6;
    }
    (void)operations->closeHandle(operations->userData, fileHandle);

    totalCapacityBytes = diskSpace.totalClusters *
        diskSpace.bytesPerSector * diskSpace.sectorsPerCluster;
    if (totalCapacityBytes > StartupMediaCapacityUpperBound ||
        totalCapacityBytes < StartupMediaCapacityLowerBound) {
        result = 7;
    } else {
        result = 10;
    }
    return result;
}

void StartupMediaFindDrive(
    const StartupMediaDriveState *state,
    const StartupMediaProbeOperations *operations,
    char driveRoot[StartupMediaRootBytes])
{
    char candidateRoot[StartupMediaRootBytes];
    int driveLetter;

    memcpy(driveRoot, state->probeSeed,
        StartupMediaRootBytes);
    for (driveLetter = StartupMediaDriveFirst;
         driveLetter <= StartupMediaDriveLast; ++driveLetter) {
        SetDriveRoot(candidateRoot, (char)driveLetter);
        if (operations->getDriveType(operations->userData, candidateRoot) ==
                StartupMediaDriveTypeCdrom &&
            StartupMediaCheckFile(operations, candidateRoot,
                introMoviePath, UINT32_C(0x2d163ec)) == 7) {
            memcpy(driveRoot, candidateRoot,
                StartupMediaRootBytes);
            return;
        }
    }
}

uint32_t ApplicationProbeMediaDrive(
    const StartupMediaDriveState *state,
    const StartupMediaProbeOperations *operations,
    uint8_t *detectedDriveLetter)
{
    char driveRoot[StartupMediaRootBytes];
    uint32_t fileResults;
    uint32_t i;

    memset(driveRoot, 0, sizeof(driveRoot));
    StartupMediaFindDrive(state, operations, driveRoot);
    if (strcmp(driveRoot, state->probeSeed) == 0) {
        return 0;
    }

    fileResults = 7;
    for (i = 0; i < sizeof(requiredMediaFiles) /
            sizeof(requiredMediaFiles[0]); ++i) {
        const uint32_t fileResult = StartupMediaCheckFile(
            operations, driveRoot, requiredMediaFiles[i].path,
            requiredMediaFiles[i].size);
        fileResults &= fileResult;
    }
    if (fileResults != 7) {
        return 0;
    }

    *detectedDriveLetter = (uint8_t)driveRoot[0];
    return 1;
}
