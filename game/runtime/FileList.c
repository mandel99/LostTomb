#include "runtime/FileList.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdlib.h>
#include <string.h>

enum {
    FileListVtable = 0x0056f548,
    MissionFileListVtable = 0x0056f54c
};

static void ReplaceStringStorage(FileList *list, int32_t capacity)
{
    char *replacement = malloc((size_t)capacity);
    if (replacement == NULL) return;
    if (list->strings != NULL && list->used > 0) {
        memcpy(replacement, list->strings, (size_t)list->used);
    }
    free(list->strings);
    list->strings = replacement;
    list->stringCapacity = capacity;
}

static void ReplaceOffsetStorage(FileList *list, int32_t capacity)
{
    int32_t *replacement = malloc((size_t)capacity * sizeof(*replacement));
    if (replacement == NULL) return;
    if (list->offsets != NULL && list->count > 0) {
        memcpy(replacement, list->offsets,
            (size_t)list->count * sizeof(*replacement));
    }
    free(list->offsets);
    list->offsets = replacement;
    list->capacity = capacity;
}

void FileListInitialize(FileList *list)
{
    memset(list, 0, sizeof(*list));
    list->vtable = FileListVtable;
}

void MissionFileListInitialize(FileList *list)
{
    FileListInitialize(list);
    list->vtable = MissionFileListVtable;
}

/* Complete typed parent translations of Pharaoh.exe 0x00402370 and
 * 0x0041E060. The native entries only forward their global list object to
 * the already translated constructors. */
void FileListConstruct(FileList *list)
{
    FileListInitialize(list);
}

/* Complete typed translation of the global-object thunk at 0x00516580. */
void FamilyFileListConstruct(FileList *familyFiles)
{
    FileListInitialize(familyFiles);
}

void MissionFileListConstruct(FileList *list)
{
    MissionFileListInitialize(list);
}

void FileListDestroy(FileList *list)
{
    /* The native leaves the fields as they are after freeing both blocks. */
    list->vtable = FileListVtable;
    if (list->strings != NULL) free(list->strings);
    if (list->offsets != NULL) free(list->offsets);
}

/* Complete logical-byte translation of Pharaoh.exe 0x0041C8F0. */
uint8_t FileListScan(FileList *list, const char *pattern,
    int32_t *totalBytes, int32_t *totalCount)
{
    WIN32_FIND_DATAA entry;
    HANDLE search;
    uint8_t complete = 1;

    *totalBytes = 0;
    *totalCount = 0;
    search = FindFirstFileA(pattern, &entry);
    if (search == INVALID_HANDLE_VALUE) return 0;
    do {
        const uint32_t length = (uint32_t)strlen(entry.cFileName) + 1u;
        ++*totalCount;
        *totalBytes = (int32_t)((uint32_t)*totalBytes + length);
        if (list->count < list->capacity &&
            (int32_t)((uint32_t)list->used + length) <
                list->stringCapacity) {
            list->offsets[list->count] = list->used;
            memcpy(list->strings + list->used, entry.cFileName, length);
            ++list->count;
            list->used = (int32_t)((uint32_t)list->used + length);
        } else {
            complete = 0;
        }
    } while (FindNextFileA(search, &entry) != 0);
    (void)FindClose(search);
    return complete;
}

uint8_t FileListLoad(FileList *list, const char *pattern,
    uint8_t append)
{
    const int32_t initialCount = append == 0 ? 0 : list->count;
    const int32_t initialUsed = append == 0 ? 0 : list->used;

    if (append == 0) {
        list->count = 0;
        list->used = 0;
    }

    for (;;) {
        int32_t scanCount = 0;
        int32_t scanBytes = 0;

        list->count = initialCount;
        list->used = initialUsed;
        if (FileListScan(list, pattern,
            &scanBytes, &scanCount) != 0u) return 1;
        list->count = initialCount;
        list->used = initialUsed;
        if (scanBytes <= list->stringCapacity &&
            scanCount <= list->capacity) return 0;

        if (list->stringCapacity <
            (int32_t)((uint32_t)scanBytes + (uint32_t)initialUsed)) {
            int32_t capacity = (int32_t)((uint32_t)scanBytes + 1000u +
                (uint32_t)list->stringCapacity);
            if (append == 0) {
                free(list->strings);
                list->strings = NULL;
                list->stringCapacity = 0;
                capacity = (int32_t)((uint32_t)scanBytes + 1000u);
            }
            if (capacity < 1) return 0;
            ReplaceStringStorage(list, capacity);
            if (list->stringCapacity < capacity) return 0;
        }

        if (list->capacity <
            (int32_t)((uint32_t)initialCount + (uint32_t)scanCount)) {
            int32_t capacity = (int32_t)((uint32_t)scanCount + 100u +
                (uint32_t)list->capacity);
            if (append == 0) {
                /* The native keeps the freed pointer (0x0041C859) and frees it
                   again after the copy (0x0041C8AA); the C clears it so the
                   block is released once. */
                free(list->offsets);
                list->offsets = NULL;
                list->capacity = 0;
                capacity = (int32_t)((uint32_t)scanCount + 100u);
            }
            ReplaceOffsetStorage(list, capacity);
            if (list->capacity < capacity) return 0;
        }
    }
}

static const char *sortStrings;
static FileNameCompare sortCompare;

static int CompareNames(const void *left, const void *right)
{
    const int32_t leftOffset = *(const int32_t *)left;
    const int32_t rightOffset = *(const int32_t *)right;
    const char *const leftName = sortStrings + leftOffset;
    const char *const rightName = sortStrings + rightOffset;
    return sortCompare(leftName, rightName);
}

/* Complete typed translation of Pharaoh.exe 0x0041CA10. */
void FileListSortWithCompare(
    FileList *list, FileNameCompare compare)
{
    if (list->offsets != NULL && list->strings != NULL && list->count > 1) {
        sortCompare = compare;
        sortStrings = list->strings;
        qsort(list->offsets, (size_t)list->count, sizeof(*list->offsets),
            CompareNames);
    }
}

int32_t FileListCompareCaseInsensitive(
    const char *left, const char *right)
{
    return _stricmp(left, right);
}

void FileListSort(FileList *list)
{
    FileListSortWithCompare(list,
        FileListCompareCaseInsensitive);
}

const char *FileListName(const FileList *list, int32_t index)
{
    if (index < 0 || index >= list->count) return NULL;
    return list->strings + list->offsets[index];
}

int32_t MissionFileListCopyNames(FileList *list,
    const char *names, int32_t count, int32_t nameStride)
{
    int32_t totalBytes = 0;
    int32_t *offsets = NULL;
    char *strings = NULL;

    if (list == NULL || count < 0 || nameStride < 1 ||
        (size_t)count > SIZE_MAX / (size_t)nameStride ||
        (size_t)count > SIZE_MAX / sizeof(*offsets) ||
        (count > 0 && names == NULL)) {
        return 0;
    }
    for (int32_t index = 0; index < count; ++index) {
        const char *const name = names + (size_t)index * (size_t)nameStride;
        const char *const end = memchr(name, '\0', (size_t)nameStride);
        const size_t length = end != NULL ? (size_t)(end - name) + 1u : 0u;
        if (length == 0 || length > (size_t)(INT32_MAX - totalBytes)) {
            return 0;
        }
        totalBytes += (int32_t)length;
    }
    if (count > 0) {
        offsets = malloc((size_t)count * sizeof(*offsets));
        strings = malloc((size_t)totalBytes);
        if (offsets == NULL || strings == NULL) {
            free(offsets);
            free(strings);
            return 0;
        }
        int32_t used = 0;
        for (int32_t index = 0; index < count; ++index) {
            const char *const name = names + (size_t)index * (size_t)nameStride;
            const size_t length = strlen(name) + 1u;
            offsets[index] = used;
            memcpy(strings + used, name, length);
            used += (int32_t)length;
        }
    }

    free(list->offsets);
    free(list->strings);
    list->vtable = MissionFileListVtable;
    list->offsets = offsets;
    list->count = count;
    list->capacity = count;
    list->strings = strings;
    list->stringCapacity = totalBytes;
    list->used = totalBytes;
    return 1;
}
