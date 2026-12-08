#ifndef PHARAOH_RUNTIME_CHUNK_IO_H
#define PHARAOH_RUNTIME_CHUNK_IO_H

#include <stdint.h>

typedef void (*PharaohChunkMigration)(void *record, int32_t existed);

typedef struct PharaohChunkMigrationRecord {
    uint32_t reserved_00;
    uint32_t reserved_04;
    int32_t version;
    PharaohChunkMigration apply;
} PharaohChunkMigrationRecord;

typedef struct PharaohChunkDescriptor {
    uint32_t codec;
    void *destination;
    int32_t element_size;
    int32_t element_count;
    const PharaohChunkMigrationRecord *migrations;
} PharaohChunkDescriptor;

typedef int32_t (*PharaohChunkRead)(void *user_data, int32_t file,
    void *destination, uint32_t byte_count);
typedef void *(*PharaohChunkAllocate)(void *user_data, uint32_t byte_count);
typedef void (*PharaohChunkFree)(void *user_data, void *allocation);
typedef void (*PharaohChunkMove)(void *destination, const void *source,
    uint32_t byte_count);
typedef void (*PharaohChunkSetMessage)(void *user_data, int32_t group,
    int32_t id);
/* The native message box 0x00538CD0 receives the secondary (title) and the
   primary (body) text selected just before. */
typedef void (*PharaohChunkShowError)(void *user_data, const char *title,
    const char *body, int32_t argument);

typedef struct PharaohChunkIoContext {
    int32_t file_version; /* 0x00E945C0 */
    int32_t stored_schema_present; /* 0x00E945C4 */
    const PharaohChunkDescriptor *stored_descriptors; /* 0x00E92E50 */
    const void *stored_descriptor_storage; /* 0x00E92E50 */
    PharaohChunkRead read_raw; /* 0x005660ED */
    PharaohChunkRead read_compressed; /* 0x0055BCF0 */
    PharaohChunkAllocate allocate; /* 0x00561A1D */
    PharaohChunkFree free; /* 0x00561A2B */
    PharaohChunkMove move; /* 0x00562880 */
    PharaohChunkSetMessage set_message; /* 0x004CC110 */
    PharaohChunkSetMessage set_secondary_message; /* 0x004CC160 */
    PharaohChunkShowError show_error; /* 0x00538CD0 */
    void *user_data;
    const char *const *message_body; /* 0x00E20768 */
    const char *const *message_title; /* 0x00E20764 */
} PharaohChunkIoContext;

uint8_t pharaoh_chunk_read_migrate(const PharaohChunkIoContext *context,
    int32_t index, PharaohChunkDescriptor *descriptors, int32_t file);

#endif
