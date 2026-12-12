/* File list from disk or from the built-in entry count. */
#include "pharaoh/runtime/file_list_index.h"

int32_t pharaoh_file_list_load_or_index(const PharaohFileListIndexContext *c,
    PharaohFileList *list, const char *pattern, int32_t append)
{
    int32_t *entries = ((PharaohIndexedFileList *)(void *)list)->builtin_entries;
    int32_t i = 0;

    if (*c->use_builtin == 0) {
        return pharaoh_file_list_load(list, pattern, (uint8_t)append);
    }
    list->count = 0;
    for (; i < *c->builtin_count; ++i) {
        entries[list->count] = i;
        ++list->count;
    }
    return (int32_t)(((uint32_t)i & 0xffffff00u) | 1u);
}
