/* File list from disk or from the built-in entry count. */
#include "runtime/FileListIndex.h"

int32_t FileListLoadOrIndex(const FileListIndexContext *c,
    FileList *list, const char *pattern, int32_t append)
{
    int32_t *entries = ((IndexedFileList *)(void *)list)->builtinEntries;
    int32_t i = 0;

    if (*c->useBuiltin == 0) {
        return FileListLoad(list, pattern, (uint8_t)append);
    }
    list->count = 0;
    for (; i < *c->builtinCount; ++i) {
        entries[list->count] = i;
        ++list->count;
    }
    return (int32_t)(((uint32_t)i & 0xffffff00u) | 1u);
}
