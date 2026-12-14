#include "scenario/CampaignFile.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    CampaignObjectNativeAddress = 0x6fdd08,
    CampaignFixtureCapacity = 65536,
    CampaignErrorCapacity = 1024,
    CampaignNativeShareFlags = 0x40
};

static Campaign campaign;
static uint8_t fixture[CampaignFixtureCapacity];
static size_t fixtureLength;
static size_t fixturePosition;
static uint32_t openCount;
static uint32_t closeCount;
static uint32_t errorHashes[CampaignErrorCapacity];
static uint32_t errorCount;
static uint32_t fixtureAvailable;
static uint32_t protocolError;

static const uint8_t fixtureStreamIdentity;

static uint32_t HashMessage(const char *message)
{
    uint32_t hash = UINT32_C(2166136261);
    while (*message != '\0') {
        hash = (hash ^ (uint8_t)*message++) * UINT32_C(16777619);
    }
    return hash;
}

static void *OpenFixture(void *userData, const char *filename,
                          const char *mode, uint32_t shareFlags)
{
    (void)userData;
    ++openCount;
    if (strcmp(filename, "fixture.txt") != 0 || strcmp(mode, "rb") != 0 ||
        shareFlags != CampaignNativeShareFlags) {
        protocolError = 1;
    }
    return fixtureAvailable != 0 ? (void *)&fixtureStreamIdentity : NULL;
}

static char *ReadFixtureLine(void *userData, char *buffer,
                               int32_t bufferCapacity, void *stream)
{
    (void)userData;
    if (stream != (void *)&fixtureStreamIdentity || bufferCapacity != 200) {
        protocolError = 1;
        return NULL;
    }
    if (fixturePosition == fixtureLength) {
        return NULL;
    }

    size_t copied = 0;
    while (copied + 1 < (size_t)bufferCapacity &&
           fixturePosition < fixtureLength) {
        const uint8_t value = fixture[fixturePosition++];
        buffer[copied++] = (char)value;
        if (value == '\n') {
            break;
        }
    }
    buffer[copied] = '\0';
    return buffer;
}

static int32_t CloseFixture(void *userData, void *stream)
{
    (void)userData;
    if (stream != (void *)&fixtureStreamIdentity) {
        protocolError = 1;
    }
    ++closeCount;
    return 0;
}

static void RecordMessage(void *userData, const char *message,
                           int32_t firstArgument, int32_t secondArgument)
{
    (void)userData;
    if (firstArgument != 0 || secondArgument != 0 ||
        errorCount >= CampaignErrorCapacity) {
        protocolError = 1;
        return;
    }
    errorHashes[errorCount++] = HashMessage(message);
}

static const CampaignFileOperations fileOperations = {
    NULL,
    OpenFixture,
    ReadFixtureLine,
    CloseFixture,
    RecordMessage
};

static void PrintHex(const void *data, size_t length)
{
    const uint8_t *bytes = (const uint8_t *)data;
    putchar('"');
    for (size_t i = 0; i < length; ++i) {
        printf("%02x", bytes[i]);
    }
    putchar('"');
}

static int ParseFixtureRequest(void)
{
    unsigned int seed;
    unsigned int available;
    unsigned int byteCount;
    static char encoded[CampaignFixtureCapacity * 2 + 1];

    while (scanf("%u %u %u", &seed, &available, &byteCount) == 3) {
        if (byteCount > sizeof(fixture) ||
            (byteCount != 0 &&
             scanf("%131072s", encoded) != 1)) {
            return 1;
        }
        if (byteCount != 0 && strlen(encoded) != (size_t)byteCount * 2) {
            return 1;
        }
        for (unsigned int i = 0; i < byteCount; ++i) {
            unsigned int value;
            if (sscanf(encoded + i * 2, "%2x", &value) != 1) {
                return 1;
            }
            fixture[i] = (uint8_t)value;
        }

        fixtureLength = byteCount;
        fixturePosition = 0;
        fixtureAvailable = available;
        openCount = 0;
        closeCount = 0;
        errorCount = 0;
        protocolError = 0;
        memset(&campaign, (uint8_t)seed, sizeof(campaign));
        const int32_t result = CampaignLoad(&campaign, "fixture.txt",
            &fileOperations);
        if (protocolError != 0) {
            return 1;
        }

        printf("{\"result\":%d,\"position\":%u,\"opens\":%u,"
               "\"closes\":%u,\"object\":",
            result, (unsigned int)fixturePosition, openCount, closeCount);
        PrintHex(&campaign, sizeof(campaign));
        printf(",\"errors\":[");
        for (uint32_t i = 0; i < errorCount; ++i) {
            printf("%s%u", i == 0 ? "" : ",", errorHashes[i]);
        }
        puts("]}");
        fflush(stdout);
    }
    return 0;
}

static int RunConstructorCases(void)
{
    unsigned int seed;
    puts("{\"object\":7331080,\"bytes\":19076}");
    fflush(stdout);
    while (scanf("%u", &seed) == 1) {
        memset(&campaign, (uint8_t)seed, sizeof(campaign));
        const int result =
            CampaignInitialize(&campaign) == &campaign;
        printf("{\"result\":%d,\"object\":", result);
        PrintHex(&campaign, sizeof(campaign));
        puts("}");
        fflush(stdout);
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--constructor-batch") == 0) {
        return RunConstructorCases();
    }
    if (argc == 2 && strcmp(argv[1], "--oracle-batch") == 0) {
        puts("{\"object\":7331080,\"bytes\":19076}");
        fflush(stdout);
        return ParseFixtureRequest();
    }
    return 2;
}
