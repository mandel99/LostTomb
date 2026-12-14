#include "runtime/ChunkIo.h"

#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(void *) != 4 || sizeof(ChunkDescriptor) == 20,
    "native chunk descriptor layout changed");
_Static_assert(sizeof(void *) != 4 || sizeof(ChunkMigrationRecord) == 16,
    "native chunk migration layout changed");

static uint32_t WrappedProduct(int32_t left, int32_t right)
{
    return (uint32_t)left * (uint32_t)right;
}

static void ZeroBytes(void *destination, uint32_t byteCount)
{
    memset(destination, 0, byteCount);
}

static void ReadChunk(const ChunkIoContext *context, uint32_t codec,
    int32_t file, void *destination, uint32_t byteCount)
{
    ChunkRead read = codec == 0 ? context->readRaw :
        context->readCompressed;
    (void)read(context->userData, file, destination, byteCount);
}

static void MigrateRecords(const ChunkMigrationRecord *migration,
    uint8_t *records, int32_t count, int32_t stride, int32_t existed)
{
    while (count-- > 0) {
        migration->apply(records, existed);
        records += stride;
    }
}

/* Complete typed translation of Pharaoh.exe 0x004D0E10. It preserves the
 * native version-selection rule, unchecked read results, 32-bit products,
 * backward record reshaping and the two migration orderings. */
uint8_t ChunkReadMigrate(const ChunkIoContext *context,
    int32_t index, ChunkDescriptor *descriptors, int32_t file)
{
    ChunkDescriptor *current = &descriptors[index];
    const ChunkDescriptor *stored = &context->storedDescriptors[index];
    const ChunkMigrationRecord *migration = current->migrations;
    int32_t migrationIndex = 0;
    int32_t needsShapeChange = 0;

    if (context->storedSchemaPresent != 0 &&
        current->destination != context->storedDescriptorStorage &&
        (current->elementSize != stored->elementSize ||
         current->elementCount != stored->elementCount)) {
        needsShapeChange = 1;
    }

    if (migration != NULL) {
        while (migration[migrationIndex].version != 0 &&
               migration[migrationIndex].version < context->fileVersion)
            ++migrationIndex;
        if (migration[migrationIndex].version == 0 && !needsShapeChange)
            migration = NULL;
        else
            migration += migrationIndex;
    }

    if (migration == NULL && !needsShapeChange) {
        ReadChunk(context, current->codec, file, current->destination,
            WrappedProduct(current->elementCount, current->elementSize));
        goto versionCheck;
    }

    {
        const int32_t oldCount = stored->elementCount;
        const int32_t oldSize = stored->elementSize;
        const uint32_t oldBytes = WrappedProduct(oldCount, oldSize);
        const int32_t currentBytes = (int32_t)WrappedProduct(
            current->elementCount, current->elementSize);

        if (currentBytes < (int32_t)oldBytes) {
            uint8_t *temporary = context->allocate(context->userData,
                oldBytes);
            if (temporary == NULL) return 0;
            ZeroBytes(temporary, oldBytes);
            ReadChunk(context, stored->codec, file, temporary, oldBytes);

            if (migration != NULL && current->elementSize < oldSize) {
                MigrateRecords(migration, temporary, oldCount, oldSize, 1);
                if (oldCount < current->elementCount)
                    MigrateRecords(migration,
                        temporary + oldCount * oldSize,
                        current->elementCount - oldCount, oldSize, 0);
            }

            for (int32_t record = current->elementCount - 1;
                 record >= 0; --record) {
                uint8_t *destination = (uint8_t *)current->destination +
                    record * current->elementSize;
                context->move(destination, temporary + record * oldSize,
                    (uint32_t)oldSize);
                if (oldSize < current->elementSize)
                    ZeroBytes(destination + oldSize,
                        (uint32_t)(current->elementSize - oldSize));
            }

            if (migration != NULL && oldSize <= current->elementSize) {
                MigrateRecords(migration, temporary, oldCount, oldSize, 1);
                if (oldCount < current->elementCount)
                    MigrateRecords(migration,
                        temporary + oldCount * oldSize,
                        current->elementCount - oldCount, oldSize, 0);
            }
            if (migration == NULL && oldCount < current->elementCount) {
                ZeroBytes((uint8_t *)current->destination +
                    oldCount * current->elementSize,
                    WrappedProduct(current->elementCount - oldCount,
                        current->elementSize));
            }
            context->free(context->userData, temporary);
        } else {
            uint8_t *destination = current->destination;
            ZeroBytes(destination, oldBytes);
            ReadChunk(context, stored->codec, file, destination, oldBytes);

            for (int32_t record = oldCount - 1; record >= 0; --record) {
                uint8_t *expanded = destination +
                    record * current->elementSize;
                context->move(expanded, destination + record * oldSize,
                    (uint32_t)oldSize);
                if (oldSize < current->elementSize)
                    ZeroBytes(expanded + oldSize,
                        (uint32_t)(current->elementSize - oldSize));
            }

            if (migration == NULL) {
                if (oldCount < current->elementCount)
                    ZeroBytes(destination + oldCount * current->elementSize,
                        WrappedProduct(current->elementCount - oldCount,
                            current->elementSize));
            } else {
                MigrateRecords(migration, destination, oldCount,
                    current->elementSize, 1);
                if (oldCount < current->elementCount)
                    MigrateRecords(migration,
                        destination + oldCount * current->elementSize,
                        current->elementCount - oldCount,
                        current->elementSize, 0);
            }
        }
    }

versionCheck:
    if (context->fileVersion < 0x73) {
        context->setMessage(context->userData, 5, 0x18);
        context->setSecondaryMessage(context->userData, 5, 0x19);
        context->showError(context->userData, *context->messageTitle,
            *context->messageBody, 0);
        return 0;
    }
    return 1;
}
