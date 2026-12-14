#include "runtime/ApplicationMediaProbe.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void FailCheck(const char *expression, int line)
{
    (void)fprintf(stderr, "check failed on line %d: %s\n", line, expression);
    exit(1);
}

#define CHECK(expression) \
    do { \
        if (!(expression)) { \
            FailCheck(#expression, __LINE__); \
        } \
    } while (0)

typedef struct FakeMediaApi {
    char cdRoot[StartupMediaRootBytes];
    uint32_t createFileCount;
    uint32_t closeCount;
    uint32_t lastExpectedSize;
    uint32_t mismatchExpectedSize;
    uint32_t mismatchActualSize;
    int32_t failCreateFile;
    uintptr_t lastClosedHandle;
} FakeMediaApi;

static uint32_t FakeGetDriveType(void *userData, const char *rootPath)
{
    const FakeMediaApi *fake = (const FakeMediaApi *)userData;
    return strcmp(rootPath, fake->cdRoot) == 0 ?
        StartupMediaDriveTypeCdrom : 3;
}

static int32_t FakeGetVolumeInformation(
    void *userData, const char *rootPath, char *volumeLabel,
    uint32_t volumeLabelCapacity, uint32_t *volumeSerialNumber,
    uint32_t *maximumComponentLength, uint32_t *filesystemFlags,
    char *filesystemName, uint32_t filesystemNameCapacity)
{
    (void)userData;
    (void)rootPath;
    CHECK(volumeLabelCapacity == StartupMediaVolumeLabelBytes);
    CHECK(filesystemNameCapacity ==
        StartupMediaFilesystemNameArgument);
    (void)memcpy(volumeLabel, "Pharaoh", sizeof("Pharaoh"));
    *volumeSerialNumber = 1;
    *maximumComponentLength = 255;
    *filesystemFlags = 0;
    (void)memcpy(filesystemName, "CDFS", sizeof("CDFS"));
    return 1;
}

static int32_t FakeGetDiskFreeSpace(
    void *userData, const char *rootPath,
    StartupMediaDiskSpace *diskSpace)
{
    (void)userData;
    (void)rootPath;
    diskSpace->sectorsPerCluster = 4;
    diskSpace->bytesPerSector = 512;
    diskSpace->freeClusters = 100;
    diskSpace->totalClusters = 1000;
    return 1;
}

static uint32_t SizeForPath(const char *path)
{
    static const struct {
        const char *suffix;
        uint32_t size;
    } files[] = {
        { "binks\\high\\Intro_big.bik", UINT32_C(0x2d163ec) },
        { "audio\\wavs\\zoo_r.wav", UINT32_C(0x31962) },
        { "audio\\ambient\\hailstorm.mp3", UINT32_C(0x75680) },
        { "audio\\wavs\\bird_r.wav", UINT32_C(0x20c76) },
        { "binks\\high\\intro_big.bik", UINT32_C(0x2d163ec) },
        { "audio\\wavs\\antelop_r.wav", UINT32_C(0x7ff6) }
    };
    uint32_t i;

    for (i = 0; i < sizeof(files) / sizeof(files[0]); ++i) {
        const size_t pathLength = strlen(path);
        const size_t suffixLength = strlen(files[i].suffix);
        if (pathLength >= suffixLength &&
            strcmp(path + pathLength - suffixLength, files[i].suffix) == 0) {
            return files[i].size;
        }
    }
    return 0;
}

static uintptr_t FakeCreateFile(
    void *userData, const char *path, uint32_t desiredAccess,
    uint32_t shareMode, void *securityAttributes,
    uint32_t creationDisposition, uint32_t flagsAndAttributes,
    uintptr_t templateFile)
{
    FakeMediaApi *fake = (FakeMediaApi *)userData;
    CHECK(desiredAccess == StartupMediaGenericRead);
    CHECK(shareMode == StartupMediaShareRead);
    CHECK(securityAttributes == NULL);
    CHECK(creationDisposition == StartupMediaOpenExisting);
    CHECK(flagsAndAttributes == StartupMediaFileFlags);
    CHECK(templateFile == 0);
    ++fake->createFileCount;
    fake->lastExpectedSize = SizeForPath(path);
    return fake->failCreateFile != 0 ?
        StartupMediaInvalidHandle : (uintptr_t)123;
}

static uint32_t FakeGetFileSize(void *userData, uintptr_t fileHandle)
{
    FakeMediaApi *fake = (FakeMediaApi *)userData;
    CHECK(fileHandle == (uintptr_t)123);
    if (fake->lastExpectedSize == fake->mismatchExpectedSize) {
        return fake->mismatchActualSize;
    }
    return fake->lastExpectedSize;
}

static int32_t FakeCloseHandle(void *userData, uintptr_t handle)
{
    FakeMediaApi *fake = (FakeMediaApi *)userData;
    ++fake->closeCount;
    fake->lastClosedHandle = handle;
    return handle != StartupMediaInvalidHandle;
}

static const StartupMediaProbeOperations fakeOperations = {
    NULL,
    FakeGetDriveType,
    FakeGetVolumeInformation,
    FakeGetDiskFreeSpace,
    FakeCreateFile,
    FakeGetFileSize,
    FakeCloseHandle
};

static void BindFake(FakeMediaApi *fake,
                      StartupMediaProbeOperations *operations)
{
    *operations = fakeOperations;
    operations->userData = fake;
}

static void TestOptionalCdProbe(void)
{
    FakeMediaApi fake = { "G:\\", 0, 0, 0, UINT32_MAX, 0, 0, 0 };
    StartupMediaProbeOperations operations;
    StartupMediaDriveState state = { { 'C', ':', '\\', '\0' } };
    uint8_t driveLetter = UINT8_C(0x5a);

    BindFake(&fake, &operations);
    CHECK(ApplicationProbeMediaDrive(&state, &operations,
        &driveLetter) == 1);
    CHECK(driveLetter == (uint8_t)'G');
    CHECK(fake.createFileCount == 6);
    CHECK(fake.closeCount == 6);
}

static void TestSameDriveAndNoCdAreNonfatal(void)
{
    FakeMediaApi fake = { "G:\\", 0, 0, 0, UINT32_MAX, 0, 0, 0 };
    StartupMediaProbeOperations operations;
    StartupMediaDriveState state = { { 'G', ':', '\\', '\0' } };
    uint8_t driveLetter = UINT8_C(0x5a);

    BindFake(&fake, &operations);
    CHECK(ApplicationProbeMediaDrive(&state, &operations,
        &driveLetter) == 0);
    CHECK(driveLetter == UINT8_C(0x5a));
    CHECK(fake.createFileCount == 1);

    fake.cdRoot[0] = '\0';
    fake.createFileCount = 0;
    CHECK(ApplicationProbeMediaDrive(&state, &operations,
        &driveLetter) == 0);
    CHECK(driveLetter == UINT8_C(0x5a));
    CHECK(fake.createFileCount == 0);
}

static void TestMismatchedFileSizeFailsDetection(void)
{
    FakeMediaApi fake = {
        "G:\\", 0, 0, 0, UINT32_C(0x31962), UINT32_C(0x31961), 0, 0
    };
    StartupMediaProbeOperations operations;
    StartupMediaDriveState state = { { 'C', ':', '\\', '\0' } };
    uint8_t driveLetter = UINT8_C(0x5a);

    BindFake(&fake, &operations);
    CHECK(ApplicationProbeMediaDrive(&state, &operations,
        &driveLetter) == 0);
    CHECK(driveLetter == UINT8_C(0x5a));
    CHECK(fake.createFileCount == 6);
}

static void TestFileOpenFailureClosesInvalidHandle(void)
{
    FakeMediaApi fake = { "G:\\", 0, 0, 0, 0, 0, 1, 0 };
    StartupMediaProbeOperations operations;

    BindFake(&fake, &operations);
    CHECK(StartupMediaCheckFile(&operations, "G:\\",
        "binks\\high\\Intro_big.bik", UINT32_C(0x2d163ec)) == 4);
    CHECK(fake.createFileCount == 1);
    CHECK(fake.closeCount == 1);
    CHECK(fake.lastClosedHandle == StartupMediaInvalidHandle);
}

int main(void)
{
    TestOptionalCdProbe();
    TestSameDriveAndNoCdAreNonfatal();
    TestMismatchedFileSizeFailsDetection();
    TestFileOpenFailureClosesInvalidHandle();
    return 0;
}
