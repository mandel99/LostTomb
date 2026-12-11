#ifndef PHARAOH_RUNTIME_FILE_LIST_INDEX_H
#define PHARAOH_RUNTIME_FILE_LIST_INDEX_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/runtime/file_list.h"

/* The list object 0x00704C00 keeps its built-in entry indexes inline after
   the file-list header, up to the flag 0x00704DB0. */
typedef struct PharaohIndexedFileList {
    PharaohFileList list;
    int32_t builtin_entries[(0x00704DB0 - 0x00704C1C) / 4];
} PharaohIndexedFileList;
_Static_assert(offsetof(PharaohIndexedFileList, builtin_entries) == 0x1c,
    "inline built-in entries");

typedef struct PharaohFileListIndexContext {
    const int32_t *use_builtin;       /* 0x00704DB0 */
    const int32_t *builtin_count;     /* 0x00700994 */
} PharaohFileListIndexContext;

/* Complete typed C translation of Pharaoh.exe 0x0041DF70 (thiscall, ret 8):
   with built-in entries the list holds 0..count-1 in its inline DWORD array
   at +0x1C (EAX = count with AL = 1), otherwise it loads the pattern
   (0x0041C740). */
int32_t pharaoh_file_list_load_or_index(const PharaohFileListIndexContext *c,
    PharaohFileList *list, const char *pattern, int32_t append);

#endif
