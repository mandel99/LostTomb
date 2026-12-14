#include "scenario/CampaignProfileLoad.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum {
    ProfileBytes = 0x4a9c,
    ProfileShortBytes = 0x4a6c,
    ProfilePathOffset = 0x2c90,
    ProfileRecordsOffset = 0x2cd4,
    ProfileRecordSize = 0x4c,
    ProfileUsedOffset = 0x48,
    ProfileSuffixOffset = 0x4a84
};

typedef struct FakeFile {
    const uint8_t *bytes;
    size_t size;
    size_t position;
} FakeFile;

static FakeFile fakeFile;

static ReadOnlyFile *OpenFile(void *userData, const char *path)
{
    (void)userData;
    return strcmp(path, "save\\Alice.dat") == 0 ?
        (ReadOnlyFile *)&fakeFile : NULL;
}

static size_t ReadFile(void *userData, void *destination, size_t elementSize,
    size_t elementCount, ReadOnlyFile *file)
{
    FakeFile *const input = (FakeFile *)file;
    const size_t requested = elementSize * elementCount;
    size_t available = input->size - input->position;
    size_t copied = requested < available ? requested : available;
    (void)userData;
    memcpy(destination, input->bytes + input->position, copied);
    input->position += copied;
    return copied == requested ? elementCount : 0;
}

static int32_t SeekFile(void *userData, ReadOnlyFile *file,
    int32_t offset, int32_t origin)
{
    FakeFile *const input = (FakeFile *)file;
    (void)userData;
    if (origin != 0 || offset != 0) return -1;
    input->position = 0;
    return 0;
}

static void CloseFile(void *userData, ReadOnlyFile *file)
{
    (void)userData;
    (void)file;
}

static void PrepareProfile(uint8_t bytes[ProfileBytes])
{
    memset(bytes, 0, ProfileBytes);
    memcpy(bytes + ProfilePathOffset, "save\\Alice", 11);
    bytes[ProfileRecordsOffset + ProfileUsedOffset] = 1;
    bytes[ProfileRecordsOffset + ProfileRecordSize + ProfileUsedOffset] = 2;
    memset(bytes + ProfileSuffixOffset, 0x5a,
        ProfileBytes - ProfileSuffixOffset);
}

int main(void)
{
    static const FileReadOperations fileOperations = {
        OpenFile, NULL, ReadFile, SeekFile, CloseFile
    };
    const FileReadContext files = { &fileOperations, NULL };
    uint8_t bytes[ProfileBytes];
    uint16_t suffix[CampaignProfileSuffixWords];
    Campaign campaign = { 0 };

    PrepareProfile(bytes);
    CampaignInitialize(&campaign);
    campaign.missionNameCount = 2;
    fakeFile = (FakeFile){ bytes, sizeof(bytes), 0 };
    assert(CampaignProfileLoad(&files, &campaign, suffix,
        "save\\Alice.dat") == 1);
    assert(strcmp(campaign.savedGamePath, "save\\Alice") == 0);
    assert(campaign.index.records[0].link.played == 1);
    assert(campaign.index.records[1].link.played == 1);
    assert(suffix[0] == UINT16_C(0x5a5a));

    memset(suffix, 0xff, sizeof(suffix));
    CampaignInitialize(&campaign);
    campaign.missionNameCount = 2;
    fakeFile = (FakeFile){ bytes, ProfileShortBytes, 0 };
    assert(CampaignProfileLoad(&files, &campaign, suffix,
        "save\\Alice.dat") == 1);
    assert(campaign.index.records[0].link.played == 1);
    assert(campaign.index.records[1].link.played == 1);
    assert(suffix[0] == 0);

    {
        static const char outputPath[] = "campaign-profile-save-test.dat";
        FILE *output = NULL;
        uint8_t written[ProfileBytes];
        memset(suffix, 0x3c, sizeof(suffix));
        memcpy(campaign.savedGamePath, "save\\Written", 13);
        assert(CampaignProfileSave(&campaign, suffix,
            outputPath) == 1);
#if defined(_MSC_VER)
        assert(fopen_s(&output, outputPath, "rb") == 0 && output != NULL);
#else
        output = fopen(outputPath, "rb");
        assert(output != NULL);
#endif
        assert(fread(written, sizeof(written), 1, output) == 1);
        assert(fclose(output) == 0);
        assert(memcmp(written + ProfilePathOffset, "save\\Written", 13) == 0);
        assert(written[ProfileSuffixOffset] == 0x3c);
        assert(remove(outputPath) == 0);
    }
    return 0;
}
