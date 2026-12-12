#include "pharaoh/runtime/file_list.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdlib.h>
#include <string.h>

enum {
    FILE_LIST_VTABLE = 0x0056f548,
    MISSION_FILE_LIST_VTABLE = 0x0056f54c
};

static void replace_string_storage(PharaohFileList *list, int32_t capacity)
{
    char *replacement = malloc((size_t)capacity);
    if (replacement == NULL) return;
    if (list->strings != NULL && list->used > 0) {
        memcpy(replacement, list->strings, (size_t)list->used);
    }
    free(list->strings);
    list->strings = replacement;
    list->string_capacity = capacity;
}

static void replace_offset_storage(PharaohFileList *list, int32_t capacity)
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

void pharaoh_file_list_initialize(PharaohFileList *list)
{
    memset(list, 0, sizeof(*list));
    list->vtable = FILE_LIST_VTABLE;
}

void pharaoh_mission_file_list_initialize(PharaohFileList *list)
{
    pharaoh_file_list_initialize(list);
    list->vtable = MISSION_FILE_LIST_VTABLE;
}

/* Complete typed parent translations of Pharaoh.exe 0x00402370 and
 * 0x0041E060. The native entries only forward their global list object to
 * the already translated constructors. */
void pharaoh_file_list_construct(PharaohFileList *list)
{
    pharaoh_file_list_initialize(list);
}

/* Complete typed translation of the global-object thunk at 0x00516580. */
void pharaoh_family_file_list_construct(PharaohFileList *family_files)
{
    pharaoh_file_list_initialize(family_files);
}

void pharaoh_mission_file_list_construct(PharaohFileList *list)
{
    pharaoh_mission_file_list_initialize(list);
}

void pharaoh_file_list_destroy(PharaohFileList *list)
{
    /* The native leaves the fields as they are after freeing both blocks. */
    list->vtable = FILE_LIST_VTABLE;
    if (list->strings != NULL) free(list->strings);
    if (list->offsets != NULL) free(list->offsets);
}

/* Complete logical-byte translation of Pharaoh.exe 0x0041C8F0. */
uint8_t pharaoh_file_list_scan(PharaohFileList *list, const char *pattern,
    int32_t *total_bytes, int32_t *total_count)
{
    WIN32_FIND_DATAA entry;
    HANDLE search;
    uint8_t complete = 1;

    *total_bytes = 0;
    *total_count = 0;
    search = FindFirstFileA(pattern, &entry);
    if (search == INVALID_HANDLE_VALUE) return 0;
    do {
        const uint32_t length = (uint32_t)strlen(entry.cFileName) + 1u;
        ++*total_count;
        *total_bytes = (int32_t)((uint32_t)*total_bytes + length);
        if (list->count < list->capacity &&
            (int32_t)((uint32_t)list->used + length) <
                list->string_capacity) {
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

uint8_t pharaoh_file_list_load(PharaohFileList *list, const char *pattern,
    uint8_t append)
{
    const int32_t initial_count = append == 0 ? 0 : list->count;
    const int32_t initial_used = append == 0 ? 0 : list->used;

    if (append == 0) {
        list->count = 0;
        list->used = 0;
    }

    for (;;) {
        int32_t scan_count = 0;
        int32_t scan_bytes = 0;

        list->count = initial_count;
        list->used = initial_used;
        if (pharaoh_file_list_scan(list, pattern,
            &scan_bytes, &scan_count) != 0u) return 1;
        list->count = initial_count;
        list->used = initial_used;
        if (scan_bytes <= list->string_capacity &&
            scan_count <= list->capacity) return 0;

        if (list->string_capacity <
            (int32_t)((uint32_t)scan_bytes + (uint32_t)initial_used)) {
            int32_t capacity = (int32_t)((uint32_t)scan_bytes + 1000u +
                (uint32_t)list->string_capacity);
            if (append == 0) {
                free(list->strings);
                list->strings = NULL;
                list->string_capacity = 0;
                capacity = (int32_t)((uint32_t)scan_bytes + 1000u);
            }
            if (capacity < 1) return 0;
            replace_string_storage(list, capacity);
            if (list->string_capacity < capacity) return 0;
        }

        if (list->capacity <
            (int32_t)((uint32_t)initial_count + (uint32_t)scan_count)) {
            int32_t capacity = (int32_t)((uint32_t)scan_count + 100u +
                (uint32_t)list->capacity);
            if (append == 0) {
                /* The native keeps the freed pointer (0x0041C859) and frees it
                   again after the copy (0x0041C8AA); the C clears it so the
                   block is released once. */
                free(list->offsets);
                list->offsets = NULL;
                list->capacity = 0;
                capacity = (int32_t)((uint32_t)scan_count + 100u);
            }
            replace_offset_storage(list, capacity);
            if (list->capacity < capacity) return 0;
        }
    }
}

static const char *sort_strings;
static PharaohFileNameCompare sort_compare;

static int compare_names(const void *left, const void *right)
{
    const int32_t left_offset = *(const int32_t *)left;
    const int32_t right_offset = *(const int32_t *)right;
    const char *const left_name = sort_strings + left_offset;
    const char *const right_name = sort_strings + right_offset;
    return sort_compare(left_name, right_name);
}

/* Complete typed translation of Pharaoh.exe 0x0041CA10. */
void pharaoh_file_list_sort_with_compare(
    PharaohFileList *list, PharaohFileNameCompare compare)
{
    if (list->offsets != NULL && list->strings != NULL && list->count > 1) {
        sort_compare = compare;
        sort_strings = list->strings;
        qsort(list->offsets, (size_t)list->count, sizeof(*list->offsets),
            compare_names);
    }
}

int32_t pharaoh_file_list_compare_case_insensitive(
    const char *left, const char *right)
{
    return _stricmp(left, right);
}

void pharaoh_file_list_sort(PharaohFileList *list)
{
    pharaoh_file_list_sort_with_compare(list,
        pharaoh_file_list_compare_case_insensitive);
}

const char *pharaoh_file_list_name(const PharaohFileList *list, int32_t index)
{
    if (index < 0 || index >= list->count) return NULL;
    return list->strings + list->offsets[index];
}

int32_t pharaoh_mission_file_list_copy_names(PharaohFileList *list,
    const char *names, int32_t count, int32_t name_stride)
{
    int32_t total_bytes = 0;
    int32_t *offsets = NULL;
    char *strings = NULL;

    if (list == NULL || count < 0 || name_stride < 1 ||
        (size_t)count > SIZE_MAX / (size_t)name_stride ||
        (size_t)count > SIZE_MAX / sizeof(*offsets) ||
        (count > 0 && names == NULL)) {
        return 0;
    }
    for (int32_t index = 0; index < count; ++index) {
        const char *const name = names + (size_t)index * (size_t)name_stride;
        const char *const end = memchr(name, '\0', (size_t)name_stride);
        const size_t length = end != NULL ? (size_t)(end - name) + 1u : 0u;
        if (length == 0 || length > (size_t)(INT32_MAX - total_bytes)) {
            return 0;
        }
        total_bytes += (int32_t)length;
    }
    if (count > 0) {
        offsets = malloc((size_t)count * sizeof(*offsets));
        strings = malloc((size_t)total_bytes);
        if (offsets == NULL || strings == NULL) {
            free(offsets);
            free(strings);
            return 0;
        }
        int32_t used = 0;
        for (int32_t index = 0; index < count; ++index) {
            const char *const name = names + (size_t)index * (size_t)name_stride;
            const size_t length = strlen(name) + 1u;
            offsets[index] = used;
            memcpy(strings + used, name, length);
            used += (int32_t)length;
        }
    }

    free(list->offsets);
    free(list->strings);
    list->vtable = MISSION_FILE_LIST_VTABLE;
    list->offsets = offsets;
    list->count = count;
    list->capacity = count;
    list->strings = strings;
    list->string_capacity = total_bytes;
    list->used = total_bytes;
    return 1;
}
