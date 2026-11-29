#ifndef PHARAOH_CORE_MEMORY_STRINGS_H
#define PHARAOH_CORE_MEMORY_STRINGS_H

#include <stddef.h>
#include <stdint.h>

typedef int (*PharaohMemoryCompare)(const void *left, const void *right);

typedef struct PharaohCrtNameStorage {
    uint32_t reserved_00;
    uint32_t reserved_04;
    char text[1];
} PharaohCrtNameStorage;

typedef struct PharaohCrtNameRecord {
    uint8_t flags;
    uint8_t reserved_01[3];
    const PharaohCrtNameStorage *name;
} PharaohCrtNameRecord;

void *pharaoh_memory_set(void *destination, int value, size_t count);
void pharaoh_memory_swap(void *left, void *right, size_t count);
void pharaoh_memory_selection_sort(void *begin, void *end,
    size_t element_size, PharaohMemoryCompare compare);
uint32_t pharaoh_copy14_tail_u32(const void *source);
char *pharaoh_string_copy_bounded(char *destination, const char *source,
    size_t count);
int pharaoh_string_compare(const char *left, const char *right); /* 0x005631B0 */
int32_t pharaoh_crt_name_record_matches(
    const PharaohCrtNameRecord *candidate,
    const PharaohCrtNameRecord *filter, uint32_t mask);
char *pharaoh_string_copy(char *destination, const char *source); /* 0x00566750 */
char *pharaoh_string_append(char *destination, const char *source); /* 0x00566760 */
size_t pharaoh_string_length(const char *text);
int32_t pharaoh_string_length_bounded(const char *text, int32_t maximum);
char *pharaoh_string_find_character(const char *text, int value);

/* Complete C translations of Pharaoh.exe 0x005632A0 and 0x00563400. */
char *pharaoh_string_find(const char *text, const char *pattern);
void *pharaoh_memory_move(void *destination, const void *source, size_t count);
void *pharaoh_memory_move_crt_00562880(
    void *destination, const void *source, size_t count);
void pharaoh_memory_copy_forward(
    const unsigned char *source, unsigned char *destination, int count);
void pharaoh_memory_copy_forward_words8(
    const void *source, void *destination, int count);
void pharaoh_memory_copy_forward_words64(
    const void *source, void *destination, int count);
void pharaoh_memory_copy_dwords_then_bytes(
    void *destination, const void *source, uint32_t length);
void pharaoh_text_truncate_at_pointer(
    unsigned char *begin, unsigned char *end);

#endif
