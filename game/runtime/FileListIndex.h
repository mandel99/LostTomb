#pragma once

#include <stddef.h>
#include <stdint.h>

#include "runtime/FileList.h"

/* The list object 0x00704C00 keeps its built-in entry indexes inline after
   the file-list header, up to the flag 0x00704DB0. */
typedef struct IndexedFileList {
    FileList list;
    int32_t builtinEntries[(0x00704DB0 - 0x00704C1C) / 4];
} IndexedFileList;
_Static_assert(offsetof(IndexedFileList, builtinEntries) == 0x1c,
    "inline built-in entries");

typedef struct FileListIndexContext {
    const int32_t *useBuiltin;       /* 0x00704DB0 */
    const int32_t *builtinCount;     /* 0x00700994 */
} FileListIndexContext;

/* Complete typed C translation of Pharaoh.exe 0x0041DF70 (thiscall, ret 8):
   with built-in entries the list holds 0..count-1 in its inline DWORD array
   at +0x1C (EAX = count with AL = 1), otherwise it loads the pattern
   (0x0041C740). */
int32_t FileListLoadOrIndex(const FileListIndexContext *c,
    FileList *list, const char *pattern, int32_t append);
