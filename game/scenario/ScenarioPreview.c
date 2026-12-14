#include "scenario/ScenarioPreview.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

enum {
    DescriptorCapacity = 300,
    MapMetadataChunk = 14,
    MapEventsChunk = 16,
    SaveMetadataChunk = 75,
    SaveEventsChunk = 136
};

typedef struct StoredChunkDescriptor {
    uint32_t codec;
    uint32_t storedDestination;
    int32_t size;
    int32_t count;
    uint32_t storedMigration;
} StoredChunkDescriptor;

_Static_assert(sizeof(StoredChunkDescriptor) == 20,
    "native chunk descriptor size");

static int32_t ReadExact(FILE *file, void *destination, size_t bytes)
{
    return bytes == 0 || fread(destination, 1, bytes, file) == bytes;
}

static int32_t SkipBytes(FILE *file, int64_t bytes)
{
    if (bytes < 0 || bytes > LONG_MAX) return 0;
    return fseek(file, (long)bytes, SEEK_CUR) == 0;
}

static int32_t ChunkBytes(const StoredChunkDescriptor *descriptor,
    int64_t *bytes)
{
    if (descriptor->size < 0 || descriptor->count < 0) return 0;
    *bytes = (int64_t)descriptor->size * descriptor->count;
    return *bytes <= LONG_MAX;
}

static int32_t ReadOrSkipChunk(FILE *file,
    const StoredChunkDescriptor *descriptor, void *destination,
    size_t destinationBytes)
{
    int64_t expandedBytes;
    int32_t storedBytes;
    if (ChunkBytes(descriptor, &expandedBytes) == 0) return 0;

    if (descriptor->codec == 0) {
        if (destination != NULL) {
            return expandedBytes == (int64_t)destinationBytes &&
                ReadExact(file, destination, destinationBytes);
        }
        return SkipBytes(file, expandedBytes);
    }

    if (ReadExact(file, &storedBytes, sizeof(storedBytes)) == 0) return 0;
    if (storedBytes == INT_MIN) {
        if (destination != NULL) {
            return expandedBytes == (int64_t)destinationBytes &&
                ReadExact(file, destination, destinationBytes);
        }
        return SkipBytes(file, expandedBytes);
    }
    if (storedBytes == 0) {
        if (destination != NULL) memset(destination, 0, destinationBytes);
        return 1;
    }
    if (storedBytes < 0 || destination != NULL) return 0;
    return SkipBytes(file, storedBytes);
}

static int32_t ReadPreviewChunks(FILE *file,
    const StoredChunkDescriptor descriptors[DescriptorCapacity],
    int32_t firstChunk, int32_t metadataChunk, int32_t eventsChunk,
    ScenarioPreview *preview)
{
    for (int32_t index = firstChunk; index <= eventsChunk; ++index) {
        void *destination = NULL;
        size_t bytes = 0;
        if (index == metadataChunk) {
            destination = preview->metadata;
            bytes = sizeof(preview->metadata);
        } else if (index == eventsChunk) {
            destination = preview->events;
            bytes = sizeof(preview->events);
        }
        if (ReadOrSkipChunk(file, &descriptors[index], destination,
                bytes) == 0) return 0;
    }
    preview->valid = 1;
    return 1;
}

int32_t ScenarioPreviewLoadMap(
    ScenarioPreview *preview, const char *path)
{
    StoredChunkDescriptor descriptors[DescriptorCapacity];
    FILE *file = NULL;
    uint32_t magic;
    int32_t descriptorCount;
    int32_t success = 0;

    memset(preview, 0, sizeof(*preview));
    if (fopen_s(&file, path, "rb") != 0 || file == NULL) return 1;
    if (ReadExact(file, &magic, sizeof(magic)) != 0 &&
        ReadExact(file, &preview->version, sizeof(preview->version)) != 0 &&
        ReadExact(file, &descriptorCount, sizeof(descriptorCount)) != 0 &&
        magic == 0x5350414du && descriptorCount > MapEventsChunk &&
        descriptorCount <= DescriptorCapacity &&
        ReadExact(file, descriptors, sizeof(descriptors)) != 0) {
        success = ReadPreviewChunks(file, descriptors, 4,
            MapMetadataChunk, MapEventsChunk, preview);
    }
    (void)fclose(file);
    return success != 0 ? 0 : 1;
}

int32_t ScenarioPreviewLoadCampaignMission(
    ScenarioPreview *preview, const char *packagePath,
    int32_t missionId)
{
    StoredChunkDescriptor descriptors[DescriptorCapacity];
    FILE *file = NULL;
    int32_t missionOffset;
    int32_t descriptorCount;
    uint8_t saveFlags[4];
    int32_t success = 0;

    memset(preview, 0, sizeof(*preview));
    if (missionId < 0 || fopen_s(&file, packagePath, "rb") != 0 ||
        file == NULL) return 0;
    if (fseek(file, missionId * (long)sizeof(int32_t), SEEK_SET) == 0 &&
        ReadExact(file, &missionOffset, sizeof(missionOffset)) != 0 &&
        missionOffset > 0 && fseek(file, missionOffset, SEEK_SET) == 0 &&
        ReadExact(file, saveFlags, sizeof(saveFlags)) != 0 &&
        ReadExact(file, &preview->version, sizeof(preview->version)) != 0 &&
        ReadExact(file, &descriptorCount, sizeof(descriptorCount)) != 0 &&
        descriptorCount > SaveEventsChunk &&
        descriptorCount <= DescriptorCapacity &&
        ReadExact(file, descriptors, sizeof(descriptors)) != 0) {
        success = ReadPreviewChunks(file, descriptors, 7,
            SaveMetadataChunk, SaveEventsChunk, preview);
    }
    (void)fclose(file);
    return success;
}
