#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct ReadOnlyFile ReadOnlyFile;

typedef struct FileReadOperations {
    ReadOnlyFile *(*open)(void *userData, const char *filename);
    size_t (*size)(void *userData, ReadOnlyFile *file);
    size_t (*read)(void *userData, void *destination, size_t elementSize,
                   size_t elementCount, ReadOnlyFile *file);
    int32_t (*seek)(void *userData, ReadOnlyFile *file,
                    int32_t offset, int32_t origin);
    void (*close)(void *userData, ReadOnlyFile *file);
} FileReadOperations;

typedef struct FileReadContext {
    const FileReadOperations *operations;
    void *userData;
} FileReadContext;

int LoadRawFile(const FileReadContext *context,
                          const char *filename, void *destination);
