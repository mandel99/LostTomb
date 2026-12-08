#ifndef PHARAOH_CORE_PK_EXPLODE_H
#define PHARAOH_CORE_PK_EXPLODE_H

#include <stddef.h>
#include <stdint.h>

typedef uint32_t (*PharaohPkExplodeRead)(uint8_t *buffer,
    const uint32_t *requested_size, void *user_data);
typedef void (*PharaohPkExplodeWrite)(const uint8_t *buffer,
    const uint32_t *size, void *user_data);

/* The native work area of 0x0055CBD0 (0x3134 bytes); every offset is the
   one the native explode functions address. */
typedef struct PharaohPkExplodeContext {
    uint32_t reserved;                     /* +0x0000, not used by explode */
    uint32_t literal_mode;                 /* +0x0004, first header byte */
    uint32_t output_position;              /* +0x0008 */
    uint32_t distance_bit_count;           /* +0x000C, second header byte */
    uint32_t distance_mask;                /* +0x0010 */
    uint32_t bit_buffer;                   /* +0x0014 */
    uint32_t bits_remaining;               /* +0x0018 */
    uint32_t input_index;                  /* +0x001C */
    uint32_t input_size;                   /* +0x0020 */
    void *read_user_data;                  /* +0x0024 */
    PharaohPkExplodeRead read;             /* +0x0028 */
    PharaohPkExplodeWrite write;           /* +0x002C */
    uint8_t output_buffer[0x2204];         /* +0x0030 */
    uint8_t input_buffer[0x800];           /* +0x2234 */
    uint8_t distance_code[0x100];          /* +0x2A34 */
    uint8_t literal_code[0x100];           /* +0x2B34 */
    uint8_t length_code[0x100];            /* +0x2C34 */
    uint8_t length_code_4[0x100];          /* +0x2D34 */
    uint8_t length_code_6[0x80];           /* +0x2E34 */
    uint8_t literal_code_direct[0x100];    /* +0x2EB4 */
    uint8_t length_bit_count[0x100];       /* +0x2FB4 */
    uint8_t distance_extra_bit_count[0x40]; /* +0x30B4 */
    uint8_t literal_bit_count[0x10];       /* +0x30F4 */
    uint8_t literal_extra_bit_count[0x10]; /* +0x3104 */
    uint16_t literal_base[0x10];           /* +0x3114 */
} PharaohPkExplodeContext;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(offsetof(PharaohPkExplodeContext, bit_buffer) == 0x14,
    "PK explode bit buffer");
_Static_assert(offsetof(PharaohPkExplodeContext, write) == 0x2c,
    "PK explode write callback");
_Static_assert(offsetof(PharaohPkExplodeContext, distance_code) == 0x2a34,
    "PK explode distance codes");
_Static_assert(offsetof(PharaohPkExplodeContext, literal_base) == 0x3114,
    "PK explode literal bases");
_Static_assert(sizeof(PharaohPkExplodeContext) == 0x3134,
    "PK explode work area");
#endif

typedef struct PharaohPkExplodeTables {
    const uint8_t *distance_extra_bit_count; /* 0x00604018 */
    const uint8_t *distance_code_start;      /* 0x00604058 */
    const uint8_t *literal_extra_bit_count;  /* 0x00604098 */
    const uint16_t *literal_base;            /* 0x006040A8 */
    const uint8_t *literal_bit_count;        /* 0x006040C8 */
    const uint8_t *literal_code_start;       /* 0x006040D8 */
    const uint8_t *length_bit_count;         /* 0x006040E8 */
    const uint16_t *length_code;
} PharaohPkExplodeTables;

typedef void (*PharaohPkExplodeError)(void *user_data,
    const char *message);

uint32_t pharaoh_pk_explode_decode_next_token(
    PharaohPkExplodeContext *context);
uint32_t pharaoh_pk_explode_data(PharaohPkExplodeContext *context);
void pharaoh_pk_explode_build_length_tables(PharaohPkExplodeContext *context,
    const uint16_t code_table[256]); /* 0x0055D150 */
uint32_t pharaoh_pk_explode_get_copy_offset(
    PharaohPkExplodeContext *context, uint32_t length);
int32_t pharaoh_pk_explode_consume_bits(
    PharaohPkExplodeContext *context, uint32_t bit_count);
uint8_t pharaoh_pk_explode(PharaohPkExplodeRead read,
    PharaohPkExplodeWrite write, PharaohPkExplodeContext *context,
    void *user_data, const PharaohPkExplodeTables *tables);
uint32_t pharaoh_pk_decompress(uint32_t *checksum, const void *input,
    uint32_t input_size, void *output, uint32_t output_capacity,
    const PharaohPkExplodeTables *tables, const uint32_t crc_table[256],
    PharaohPkExplodeError report_error, void *error_user_data);

#endif
