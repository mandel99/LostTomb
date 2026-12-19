#include "platform/WindowsNativeCells.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "scenario/SavedGameSchema.h"
#include "scenario/SavedSceneNative.h"

enum { CellCapacity = 256 };

typedef struct NativeCell {
    uint32_t address, bytes;
    uint8_t *pointer;
    const char *name;
} NativeCell;

static NativeCell cells[CellCapacity];
static uint32_t cellCount;
static const SavedSceneStorage *boundStorage;

void WindowsNativeCellRegister(uint32_t address, void *pointer,
    uint32_t bytes, const char *name)
{
    if (pointer == NULL || bytes == 0 || name == NULL) return;
    /* A binding that runs again keeps one entry per name and address. */
    for (uint32_t i = 0; i < cellCount; ++i) {
        if (cells[i].address == address && strcmp(cells[i].name, name) == 0) {
            cells[i].pointer = pointer;
            cells[i].bytes = bytes;
            return;
        }
    }
    if (cellCount >= CellCapacity) return;
    cells[cellCount++] = (NativeCell){address, bytes, pointer, name};
}

void WindowsNativeCellsBindStorage(const SavedSceneStorage *storage)
{
    boundStorage = storage;
}

void WindowsNativeCellsUnbindStorage(const SavedSceneStorage *storage)
{
    if (boundStorage == storage) boundStorage = NULL;
}

static void *Chunk(uint32_t address, uint32_t bytes)
{
    return boundStorage != NULL ?
        SavedSceneNativeAddress(boundStorage, address, bytes) : NULL;
}

void *WindowsNativeCellResolveChunk(uint32_t address, uint32_t bytes)
{
    return Chunk(address, bytes);
}

void WindowsNativeCellsForget(const char *prefix)
{
    const size_t length = strlen(prefix);
    uint32_t kept = 0;
    for (uint32_t i = 0; i < cellCount; ++i)
        if (strncmp(cells[i].name, prefix, length) != 0) cells[kept++] = cells[i];
    cellCount = kept;
}

int32_t WindowsNativeCellsLoad(const char *inPath)
{
    FILE *in = NULL;
    uint32_t header[3];
    int32_t records = 0;
    if (fopen_s(&in, inPath, "rb") != 0 || in == NULL) return -1;
    while (fread(header, sizeof header, 1, in) == 1) {
        const uint32_t address = header[0], bytes = header[1];
        if (bytes == 0 || bytes > 0x400000u) break;
        uint8_t *const target = header[2] != 0 ?
            WindowsNativeCellResolve(address, bytes) : NULL;
        if (target != NULL) {
            if (fread(target, 1, bytes, in) != bytes) break;
            ++records;
        } else if (fseek(in, (long)bytes, SEEK_CUR) != 0) {
            break;
        }
    }
    fclose(in);
    return records;
}

void *WindowsNativeCellResolve(uint32_t address, uint32_t bytes)
{
    void *const saved = Chunk(address, bytes);
    if (saved != NULL) return saved;
    for (uint32_t i = 0; i < cellCount; ++i) {
        const NativeCell *const c = &cells[i];
        if (address >= c->address && bytes <= c->bytes &&
            address - c->address <= c->bytes - bytes)
            return c->pointer + (address - c->address);
    }
    return NULL;
}

int32_t WindowsNativeCellsDump(const char *listPath, const char *outPath)
{
    FILE *in = NULL, *out = NULL;
    char line[128];
    int32_t records = 0;
    if (fopen_s(&in, listPath, "rb") != 0 || in == NULL) return -1;
    if (fopen_s(&out, outPath, "wb") != 0 || out == NULL) {
        fclose(in);
        return -1;
    }
    while (fgets(line, sizeof line, in) != NULL) {
        char *next = line;
        const uint32_t address = (uint32_t)strtoul(next, &next, 0);
        const uint32_t bytes = (uint32_t)strtoul(next, NULL, 0);
        if (address == 0 || bytes == 0 || bytes > 0x400000u) continue;
        const uint8_t *const data = WindowsNativeCellResolve(address, bytes);
        const uint32_t header[3] = {address, bytes, data != NULL};
        fwrite(header, sizeof header, 1, out);
        if (data != NULL) fwrite(data, 1, bytes, out);
        else for (uint32_t i = 0; i < bytes; ++i) fputc(0, out);
        ++records;
    }
    fclose(in);
    fclose(out);
    return records;
}

/* FNV-1a, also computed by the original's agent (pharaoh_runtime_agent.js). */
static uint32_t Fnv(const uint8_t *data, uint32_t bytes)
{
    uint32_t hash = 2166136261u;
    for (uint32_t i = 0; i < bytes; ++i) hash = (hash ^ data[i]) * 16777619u;
    return hash;
}

int32_t WindowsNativeCellsHash(const char *listPath, const char *outPath)
{
    FILE *in = NULL, *out = NULL;
    char line[128];
    int32_t records = 0;
    if (fopen_s(&in, listPath, "rb") != 0 || in == NULL) return -1;
    if (fopen_s(&out, outPath, "wb") != 0 || out == NULL) {
        fclose(in);
        return -1;
    }
    while (fgets(line, sizeof line, in) != NULL) {
        char *next = line;
        const uint32_t address = (uint32_t)strtoul(next, &next, 0);
        const uint32_t bytes = (uint32_t)strtoul(next, NULL, 0);
        if (address == 0 || bytes == 0 || bytes > 0x400000u) continue;
        const uint8_t *const data = WindowsNativeCellResolve(address, bytes);
        const uint32_t record[4] = {address, bytes, data != NULL,
            data != NULL ? Fnv(data, bytes) : 0u};
        fwrite(record, sizeof record, 1, out);
        ++records;
    }
    fclose(in);
    fclose(out);
    return records;
}

int32_t WindowsNativeCellsList(const char *outPath)
{
    FILE *out = NULL;
    int32_t lines = 0;
    if (fopen_s(&out, outPath, "wb") != 0 || out == NULL) return -1;
    if (boundStorage != NULL) {
        ChunkDescriptor shape[SavedSceneChunks];
        SavedGameSchemaBind(shape, boundStorage->destinations, NULL, NULL);
        for (uint32_t i = 0; i < SavedSceneChunks; ++i) {
            const uint32_t bytes =
                (uint32_t)shape[i].elementSize * (uint32_t)shape[i].elementCount;
            if (boundStorage->destinations[i] == NULL || bytes == 0) continue;
            fprintf(out, "0x%08X %u chunk%u %u\n", (unsigned)savedSceneNativeAddresses[i],
                (unsigned)bytes, (unsigned)i, (unsigned)shape[i].elementSize);
            ++lines;
        }
    }
    for (uint32_t i = 0; i < cellCount; ++i) {
        fprintf(out, "0x%08X %u %s %u\n", (unsigned)cells[i].address,
            (unsigned)cells[i].bytes, cells[i].name, (unsigned)cells[i].bytes);
        ++lines;
    }
    fclose(out);
    return lines;
}

int32_t WindowsNativeCellsCheck(const char *outPath)
{
    FILE *out = NULL;
    int32_t conflicts = 0;
    if (fopen_s(&out, outPath, "wb") != 0 || out == NULL) return -1;
    for (uint32_t i = 0; i < cellCount; ++i) {
        const NativeCell *const a = &cells[i];
        fprintf(out, "cell 0x%08X %u %s\n", (unsigned)a->address,
            (unsigned)a->bytes, a->name);
        /* A registered cell inside a saved chunk must be the chunk storage. */
        const uint8_t *const saved = Chunk(a->address, a->bytes);
        if (saved != NULL && saved != a->pointer) {
            fprintf(out, "conflict chunk 0x%08X %s is a private copy of the saved cell\n",
                (unsigned)a->address, a->name);
            ++conflicts;
        }
        for (uint32_t j = i + 1; j < cellCount; ++j) {
            const NativeCell *const b = &cells[j];
            const uint32_t aEnd = a->address + a->bytes, bEnd = b->address + b->bytes;
            if (b->address >= aEnd || a->address >= bEnd) continue;
            /* Overlapping native ranges: the host pointers must keep the
               same distance as the native addresses. */
            const intptr_t native = (intptr_t)b->address - (intptr_t)a->address;
            if (b->pointer - a->pointer != native) {
                fprintf(out, "conflict alias 0x%08X %s / 0x%08X %s use different storage\n",
                    (unsigned)a->address, a->name, (unsigned)b->address, b->name);
                ++conflicts;
            }
        }
    }
    fprintf(out, "conflicts %d\n", (int)conflicts);
    fclose(out);
    return conflicts;
}
