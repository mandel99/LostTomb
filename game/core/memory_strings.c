#include "pharaoh/core/memory_strings.h"

#include <stdint.h>
#include <string.h>

static uint32_t load_word(const void *source)
{
    uint32_t word;
    memcpy(&word, source, sizeof(word));
    return word;
}

static void store_word(void *destination, uint32_t word)
{
    memcpy(destination, &word, sizeof(word));
}

void *pharaoh_memory_set(void *destination, int value, size_t count)
{
    unsigned char *output = destination;
    const uint32_t byte = (unsigned char)value;
    const uint32_t word = byte * 0x01010101u;
    while (count != 0u && ((uintptr_t)output & 3u) != 0u) {
        *output++ = (unsigned char)byte;
        --count;
    }
    while (count >= 4u) {
        store_word(output, word);
        output += 4;
        count -= 4;
    }
    while (count != 0u) {
        *output++ = (unsigned char)byte;
        --count;
    }
    return destination;
}

/* Complete typed translation of Pharaoh.exe 0x0056220B. */
void pharaoh_memory_swap(void *left_value, void *right_value, size_t count)
{
    unsigned char *left = left_value;
    unsigned char *right = right_value;
    if (left == right) return;
    while (count-- != 0u) {
        const unsigned char temporary = *left;
        *left++ = *right;
        *right++ = temporary;
    }
}

/* Complete typed translation of Pharaoh.exe 0x005621BD. The end pointer is
 * inclusive, as in the native CRT helper. */
void pharaoh_memory_selection_sort(void *begin_value, void *end_value,
    size_t element_size, PharaohMemoryCompare compare)
{
    unsigned char *const begin = begin_value;
    unsigned char *end = end_value;
    while (begin < end) {
        unsigned char *selected = begin;
        for (unsigned char *candidate = begin + element_size;
             candidate <= end; candidate += element_size) {
            if (compare(candidate, selected) > 0) selected = candidate;
        }
        pharaoh_memory_swap(selected, end, element_size);
        end -= element_size;
    }
}

/* Complete typed translation of Pharaoh.exe 0x004CEDE0. */
uint32_t pharaoh_copy14_tail_u32(const void *source)
{
    unsigned char copy[14];
    uint32_t result;
    pharaoh_memory_copy_forward(source, copy, 14);
    memcpy(&result, copy + 10, sizeof(result));
    return result;
}

char *pharaoh_string_copy_bounded(char *destination, const char *source,
    size_t count)
{
    unsigned char *output = (unsigned char *)destination;
    const unsigned char *input = (const unsigned char *)source;
    unsigned char byte;
    while (count != 0u && ((uintptr_t)input & 3u) != 0u) {
        byte = *input++;
        *output++ = byte;
        --count;
        if (byte == 0u) goto pad;
    }
    while (count >= 4u) {
        const uint32_t word = load_word(input);
        unsigned int index;
        input += 4;
        for (index = 0; index < 4; ++index)
            if (((word >> (index * 8)) & 255u) == 0u) break;
        if (index < 4u) {
            const uint32_t mask = index != 0u ?
                (1u << (index * 8)) - 1u : 0u;
            store_word(output, word & mask);
            output += 4;
            count -= 4;
            goto pad;
        }
        store_word(output, word);
        output += 4;
        count -= 4;
    }
    while (count != 0u) {
        byte = *input++;
        *output++ = byte;
        --count;
        if (byte == 0u) break;
    }
pad:
    pharaoh_memory_set(output, 0, count);
    return destination;
}

/* Complete C translation of Pharaoh.exe 0x005631B0. The native routine
   aligns only the left input, then reads it as DWORDs while the right input
   remains byte-addressed. */
int pharaoh_string_compare(const char *left, const char *right)
{
    const unsigned char *a = (const unsigned char *)left;
    const unsigned char *b = (const unsigned char *)right;

    if (((uintptr_t)a & 3u) != 0u) {
        if (((uintptr_t)a & 1u) != 0u) {
            const unsigned char x = *a++;
            const unsigned char y = *b++;
            if (x != y) return x < y ? -1 : 1;
            if (x == 0u) return 0;
            if (((uintptr_t)a & 2u) == 0u) goto aligned;
        }
        {
            uint16_t pair;
            memcpy(&pair, a, sizeof(pair));
            a += 2;
            for (unsigned int index = 0; index < 2; ++index) {
                const unsigned char x =
                    (unsigned char)(pair >> (index * 8));
                const unsigned char y = b[index];
                if (x != y) return x < y ? -1 : 1;
                if (x == 0u) return 0;
            }
            b += 2;
        }
    }

aligned:
    for (;;) {
        const uint32_t word = load_word(a);
        for (unsigned int index = 0; index < 4; ++index) {
            const unsigned char x =
                (unsigned char)(word >> (index * 8));
            const unsigned char y = b[index];
            if (x != y) return x < y ? -1 : 1;
            if (x == 0u) return 0;
        }
        a += 4;
        b += 4;
    }
}

/* Complete typed translation of Pharaoh.exe 0x00563B84. */
int32_t pharaoh_crt_name_record_matches(
    const PharaohCrtNameRecord *candidate,
    const PharaohCrtNameRecord *filter, uint32_t mask)
{
    const PharaohCrtNameStorage *const candidate_name = candidate->name;
    if (candidate_name == NULL || candidate_name->text[0] == '\0') return 1;
    if (candidate_name != filter->name &&
        pharaoh_string_compare(candidate_name->text, filter->name->text) != 0)
        return 0;
    if ((filter->flags & UINT8_C(2)) != 0u &&
        (candidate->flags & UINT8_C(8)) == 0u) return 0;
    if ((mask & UINT32_C(1)) != 0u &&
        (candidate->flags & UINT8_C(1)) == 0u) return 0;
    if ((mask & UINT32_C(2)) != 0u &&
        (candidate->flags & UINT8_C(2)) == 0u) return 0;
    return 1;
}

/* Complete C translation of the optimized strcpy entry at 0x00566750 and
 * its shared native copy tail at 0x005667C1..0x0056683F. */
char *pharaoh_string_copy(char *destination, const char *source)
{
    unsigned char *output = (unsigned char *)destination;
    const unsigned char *input = (const unsigned char *)source;

    while (((uintptr_t)input & 3u) != 0u) {
        const unsigned char byte = *input++;
        if (byte == 0u) {
            *output = 0;
            return destination;
        }
        *output++ = byte;
    }

    for (;;) {
        const uint32_t word = load_word(input);
        input += 4;
        if ((((word ^ UINT32_MAX) ^ (word + UINT32_C(0x7EFEFEFF))) &
             UINT32_C(0x81010100)) != 0u) {
            if ((word & UINT32_C(0x000000FF)) == 0u) {
                *output = 0;
                return destination;
            }
            if ((word & UINT32_C(0x0000FF00)) == 0u) {
                uint16_t pair = (uint16_t)word;
                memcpy(output, &pair, sizeof(pair));
                return destination;
            }
            if ((word & UINT32_C(0x00FF0000)) == 0u) {
                uint16_t pair = (uint16_t)word;
                memcpy(output, &pair, sizeof(pair));
                output[2] = 0;
                return destination;
            }
            if ((word & UINT32_C(0xFF000000)) == 0u) {
                store_word(output, word);
                return destination;
            }
        }
        store_word(output, word);
        output += 4;
    }
}

/* Complete C translation of the optimized strcat entry at 0x00566760.
 * Native scans the destination by aligned DWORDs, then shares the strcpy
 * copy tail beginning at 0x005667C1. */
char *pharaoh_string_append(char *destination, const char *source)
{
    unsigned char *end = (unsigned char *)destination;

    while (((uintptr_t)end & 3u) != 0u) {
        if (*end == 0u) goto append;
        ++end;
    }
    for (;;) {
        const uint32_t word = load_word(end);
        if ((((word ^ UINT32_MAX) ^ (word + UINT32_C(0x7EFEFEFF))) &
             UINT32_C(0x81010100)) != 0u) {
            if ((word & UINT32_C(0x000000FF)) == 0u) break;
            if ((word & UINT32_C(0x0000FF00)) == 0u) {
                end += 1;
                break;
            }
            if ((word & UINT32_C(0x00FF0000)) == 0u) {
                end += 2;
                break;
            }
            if ((word & UINT32_C(0xFF000000)) == 0u) {
                end += 3;
                break;
            }
        }
        end += 4;
    }

append:
    (void)pharaoh_string_copy((char *)end, source);
    return destination;
}

/* Complete C behavior translation of Pharaoh.exe 0x00563380. */
size_t pharaoh_string_length(const char *text)
{
    const unsigned char *end = (const unsigned char *)text;
    const unsigned char *begin = end;
    while (*end != 0u) ++end;
    return (size_t)(end - begin);
}

/* Complete zero-callee C translation of Pharaoh.exe 0x0056AE93. */
int32_t pharaoh_string_length_bounded(const char *text, int32_t maximum)
{
    const char *current = text;
    uint32_t remaining = (uint32_t)maximum;

    while (remaining != 0u && *current != '\0') {
        --remaining;
        ++current;
    }
    if (*current != '\0')
        return maximum;
    return (int32_t)(current - text);
}

/* Complete zero-callee C translation of Pharaoh.exe 0x005685E0. */
char *pharaoh_string_find_character(const char *text, int value)
{
    const unsigned char *current = (const unsigned char *)text;
    const unsigned char target = (unsigned char)value;

    for (;;) {
        const unsigned char byte = *current;
        if (byte == target)
            return (char *)current;
        if (byte == 0u)
            return NULL;
        ++current;
    }
}

char *pharaoh_string_find(const char *text, const char *pattern)
{
    const unsigned char *start = (const unsigned char *)text;
    const unsigned char *needle = (const unsigned char *)pattern;

    if (*needle == 0u)
        return (char *)text;
    while (*start != 0u) {
        const unsigned char *candidate = start;
        const unsigned char *match = needle;
        while (*match != 0u && *candidate == *match) {
            ++candidate;
            ++match;
        }
        if (*match == 0u)
            return (char *)start;
        ++start;
    }
    return NULL;
}

void *pharaoh_memory_move(void *destination, const void *source, size_t count)
{
    unsigned char *output = (unsigned char *)destination;
    const unsigned char *input = (const unsigned char *)source;

    if ((uintptr_t)output > (uintptr_t)input &&
        (uintptr_t)output - (uintptr_t)input < count) {
        while (count != 0u) {
            --count;
            output[count] = input[count];
        }
    } else {
        size_t index;
        for (index = 0; index < count; ++index)
            output[index] = input[index];
    }
    return destination;
}

/* Complete C owner of the second native memmove copy at 0x00562880. */
void *pharaoh_memory_move_crt_00562880(
    void *destination, const void *source, size_t count)
{
    unsigned char *output = (unsigned char *)destination;
    const unsigned char *input = (const unsigned char *)source;

    if ((uintptr_t)output > (uintptr_t)input &&
        (uintptr_t)output - (uintptr_t)input < count) {
        while (count != 0u) {
            --count;
            output[count] = input[count];
        }
    } else {
        size_t index;
        for (index = 0; index < count; ++index)
            output[index] = input[index];
    }
    return destination;
}

/* Complete C translation of Pharaoh.exe 0x004CBEA0. */
void pharaoh_memory_copy_forward(
    const unsigned char *source, unsigned char *destination, int count)
{
    while (count > 0) {
        *destination++ = *source++;
        --count;
    }
}

/* Complete C translation of Pharaoh.exe 0x0040F820. */
void pharaoh_memory_copy_forward_words8(
    const void *source, void *destination, int count)
{
    const unsigned char *input = (const unsigned char *)source;
    unsigned char *output = (unsigned char *)destination;
    while (count > 7) {
        uint32_t first, second;
        memcpy(&first, input, 4);
        memcpy(&second, input + 4, 4);
        memcpy(output, &first, 4);
        memcpy(output + 4, &second, 4);
        input += 8;
        output += 8;
        count -= 8;
    }
    while (count > 0) {
        *output++ = *input++;
        --count;
    }
}

/* Complete C translation of Pharaoh.exe 0x0040F860. */
void pharaoh_memory_copy_forward_words64(
    const void *source, void *destination, int count)
{
    const unsigned char *input = (const unsigned char *)source;
    unsigned char *output = (unsigned char *)destination;
    while (count > 63) {
        int index;
        for (index = 0; index < 16; ++index) {
            uint32_t word;
            memcpy(&word, input + index * 4, 4);
            memcpy(output + index * 4, &word, 4);
        }
        input += 64;
        output += 64;
        count -= 64;
    }
    while (count > 0) {
        *output++ = *input++;
        --count;
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x0055D250. */
void pharaoh_memory_copy_dwords_then_bytes(
    void *destination, const void *source, uint32_t length)
{
    uint8_t *output = (uint8_t *)destination;
    const uint8_t *input = (const uint8_t *)source;
    uint32_t dwords = length >> 2;
    while (dwords-- != 0u) {
        uint32_t value;
        memcpy(&value, input, sizeof(value));
        memcpy(output, &value, sizeof(value));
        input += 4;
        output += 4;
    }
    for (length &= 3u; length != 0u; --length)
        *output++ = *input++;
}

/* Complete C translation of Pharaoh.exe 0x004CBEE0. */
void pharaoh_text_truncate_at_pointer(
    unsigned char *begin, unsigned char *end)
{
    if (begin < end) {
        unsigned char *source = begin + 1;
        unsigned char *destination = begin;
        int count = (int)(end - begin);
        while (count-- != 0) *destination++ = *source++;
        begin[end - begin] = 0;
    } else {
        *begin = 0;
    }
}
