#pragma once

#include <stdint.h>

typedef void (*ChunkMigration)(void *record, int32_t existed);

typedef struct ChunkMigrationRecord {
    uint32_t reserved00;
    uint32_t reserved04;
    int32_t version;
    ChunkMigration apply;
} ChunkMigrationRecord;

typedef struct ChunkDescriptor {
    uint32_t codec;
    void *destination;
    int32_t elementSize;
    int32_t elementCount;
    const ChunkMigrationRecord *migrations;
} ChunkDescriptor;

typedef int32_t (*ChunkRead)(void *userData, int32_t file,
    void *destination, uint32_t byteCount);
typedef void *(*ChunkAllocate)(void *userData, uint32_t byteCount);
typedef void (*ChunkFree)(void *userData, void *allocation);
typedef void (*ChunkMove)(void *destination, const void *source,
    uint32_t byteCount);
typedef void (*ChunkSetMessage)(void *userData, int32_t group,
    int32_t id);
/* The native message box 0x00538CD0 receives the secondary (title) and the
   primary (body) text selected just before. */
typedef void (*ChunkShowError)(void *userData, const char *title,
    const char *body, int32_t argument);

typedef struct ChunkIoContext {
    int32_t fileVersion; /* 0x00E945C0 */
    int32_t storedSchemaPresent; /* 0x00E945C4 */
    const ChunkDescriptor *storedDescriptors; /* 0x00E92E50 */
    const void *storedDescriptorStorage; /* 0x00E92E50 */
    ChunkRead readRaw; /* 0x005660ED */
    ChunkRead readCompressed; /* 0x0055BCF0 */
    ChunkAllocate allocate; /* 0x00561A1D */
    ChunkFree free; /* 0x00561A2B */
    ChunkMove move; /* 0x00562880 */
    ChunkSetMessage setMessage; /* 0x004CC110 */
    ChunkSetMessage setSecondaryMessage; /* 0x004CC160 */
    ChunkShowError showError; /* 0x00538CD0 */
    void *userData;
    const char *const *messageBody; /* 0x00E20768 */
    const char *const *messageTitle; /* 0x00E20764 */
} ChunkIoContext;

uint8_t ChunkReadMigrate(const ChunkIoContext *context,
    int32_t index, ChunkDescriptor *descriptors, int32_t file);
