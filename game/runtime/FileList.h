#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct FileList {
    uint32_t vtable;
    int32_t *offsets;
    int32_t count;
    int32_t capacity;
    char *strings;
    int32_t stringCapacity;
    int32_t used;
} FileList;

typedef int32_t (*FileNameCompare)(
    const char *left, const char *right);

_Static_assert(sizeof(FileList) == 28,
    "native file-list record size");
_Static_assert(offsetof(FileList, offsets) == 4 &&
    offsetof(FileList, strings) == 16 &&
    offsetof(FileList, used) == 24,
    "native file-list field offsets");

/* Complete typed translations of native 0x0041C6D0, 0x0041E0A0 and
   0x0041C710 respectively. */
void FileListInitialize(FileList *list);
void MissionFileListInitialize(FileList *list);
void FileListConstruct(FileList *list);
void FamilyFileListConstruct(FileList *familyFiles);
void MissionFileListConstruct(FileList *list);
void FileListDestroy(FileList *list);

/* Complete typed cohort for native 0x0041C740/0x0041C8F0,
   0x0041CA10 and comparator 0x0041CA50. */
/* 0x0041C740 tests append and returns its result in AL only. */
uint8_t FileListLoad(FileList *list, const char *pattern,
    uint8_t append);
uint8_t FileListScan(FileList *list, const char *pattern,
    int32_t *totalBytes, int32_t *totalCount);
void FileListSort(FileList *list);
void FileListSortWithCompare(
    FileList *list, FileNameCompare compare);
/* The case-insensitive name order; the native passes CRT _stricmp
   0x00562370 to 0x0041CA10. */
int32_t FileListCompareCaseInsensitive(
    const char *left, const char *right);
const char *FileListName(const FileList *list,
    int32_t index);

/* Copies an ordered, fixed-width name table into the mission-list layout. */
int32_t MissionFileListCopyNames(FileList *list,
    const char *names, int32_t count, int32_t nameStride);
