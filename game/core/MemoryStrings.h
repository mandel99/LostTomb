#pragma once

#include <stddef.h>
#include <stdint.h>

typedef int (*MemoryCompare)(const void *left, const void *right);

typedef struct CrtNameStorage {
    uint32_t reserved00;
    uint32_t reserved04;
    char text[1];
} CrtNameStorage;

typedef struct CrtNameRecord {
    uint8_t flags;
    uint8_t reserved01[3];
    const CrtNameStorage *name;
} CrtNameRecord;

void *MemorySet(void *destination, int value, size_t count);
void MemorySwap(void *left, void *right, size_t count);
void MemorySelectionSort(void *begin, void *end,
    size_t elementSize, MemoryCompare compare);
uint32_t Copy14TailU32(const void *source);
char *StringCopyBounded(char *destination, const char *source,
    size_t count);
int StringCompare(const char *left, const char *right); /* 0x005631B0 */
int32_t CrtNameRecordMatches(
    const CrtNameRecord *candidate,
    const CrtNameRecord *filter, uint32_t mask);
char *StringCopy(char *destination, const char *source); /* 0x00566750 */
char *StringAppend(char *destination, const char *source); /* 0x00566760 */
size_t StringLength(const char *text);
int32_t StringLengthBounded(const char *text, int32_t maximum);
char *StringFindCharacter(const char *text, int value);

/* Complete C translations of Pharaoh.exe 0x005632A0 and 0x00563400. */
char *StringFind(const char *text, const char *pattern);
void *MemoryMove(void *destination, const void *source, size_t count);
void *MemoryMoveCrt00562880(
    void *destination, const void *source, size_t count);
void MemoryCopyForward(
    const unsigned char *source, unsigned char *destination, int count);
void MemoryCopyForwardWords8(
    const void *source, void *destination, int count);
void MemoryCopyForwardWords64(
    const void *source, void *destination, int count);
void MemoryCopyDwordsThenBytes(
    void *destination, const void *source, uint32_t length);
void TextTruncateAtPointer(
    unsigned char *begin, unsigned char *end);
