#include "runtime/ApplicationStartup.h"

#include <stdio.h>
#include <string.h>

typedef struct DirectoryFixture {
    const char *path;
    uint32_t returnedLength;
    uint32_t observedCapacity;
} DirectoryFixture;

static uint32_t GetCurrentDirectory(void *userData,
                                      uint32_t bufferCapacity,
                                      char *buffer)
{
    DirectoryFixture *fixture = (DirectoryFixture *)userData;
    fixture->observedCapacity = bufferCapacity;
    if (fixture->returnedLength != 0 && fixture->path != NULL &&
        fixture->returnedLength < bufferCapacity) {
        memcpy(buffer, fixture->path,
            (size_t)fixture->returnedLength + 1);
    }
    return fixture->returnedLength;
}

static int CheckCase(const char *path, uint32_t returnedLength,
                      const char *expectedPath, uint32_t expectedErrno)
{
    DirectoryFixture fixture = { path, returnedLength, 0 };
    ApplicationDirectoryOperations operations = {
        &fixture, GetCurrentDirectory
    };
    ApplicationDirectoryState state;
    char previousPath[ApplicationDirectoryBytes];
    memset(&state, 0xa5, sizeof(state));
    memset(previousPath, 0xa5, sizeof(previousPath));
    state.runtimeErrno = UINT32_C(0x12345678);

    ApplicationCaptureCurrentDirectory(&state, &operations);
    if (fixture.observedCapacity !=
            ApplicationDirectoryQueryBytes ||
        state.runtimeErrno != expectedErrno) {
        return 0;
    }
    if (expectedPath != NULL) {
        return strcmp(state.path, expectedPath) == 0;
    }
    return memcmp(state.path, previousPath, sizeof(previousPath)) == 0;
}

int main(void)
{
    char maximumFittingPath[ApplicationDirectoryBytes];
    char tooLongPath[ApplicationDirectoryBytes + 1];
    memset(maximumFittingPath, 'x', sizeof(maximumFittingPath) - 1);
    maximumFittingPath[sizeof(maximumFittingPath) - 1] = '\0';
    memset(tooLongPath, 'x', sizeof(tooLongPath) - 1);
    tooLongPath[sizeof(tooLongPath) - 1] = '\0';

    if (!CheckCase("C:\\Pharaoh", 10, "C:\\Pharaoh", 0x12345678) ||
        !CheckCase(maximumFittingPath, 99, maximumFittingPath,
            0x12345678) ||
        !CheckCase(tooLongPath, 100, NULL,
            ApplicationDirectoryRangeError) ||
        !CheckCase(NULL, 0, NULL, 0x12345678) ||
        !CheckCase(NULL, ApplicationDirectoryQueryBytes, NULL,
            0x12345678)) {
        fputs("application directory behavior mismatch\n", stderr);
        return 1;
    }
    return 0;
}
