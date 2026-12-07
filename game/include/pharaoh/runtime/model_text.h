#ifndef PHARAOH_RUNTIME_MODEL_TEXT_H
#define PHARAOH_RUNTIME_MODEL_TEXT_H

#include <stdint.h>

/* Native loader helper: checks up to 999 bytes for a digit or minus sign. */
uint32_t pharaoh_model_text_skip_to_number(const char *text);

/* The services the native model text loaders 0x00540C90, 0x00540ED0,
   0x00541160 and 0x00541310 share. */
typedef struct PharaohModelTextOperations {
    void *user_data;
    void (*log)(void *user_data, const char *text); /* 0x004CE6E0 (text, 0, 0) */
    int32_t (*load_file)(void *user_data, const char *filename,
        uint8_t *destination, int32_t mode);         /* 0x004CEB60 */
    int32_t (*file_size)(void *user_data, const char *filename); /* 0x004CED50 */
    int32_t (*message_box)(void *user_data, void *window, const char *text,
        const char *caption, uint32_t type);         /* IAT 0x0056F1DC */
} PharaohModelTextOperations;

typedef struct PharaohModelTextLoad {
    uint8_t *const *spare_screen;          /* 0x00E92E1C */
    void *const *window;                   /* 0x00E39140 */
    const uint8_t *decimal_tail;           /* 0x005E05AC */
    const char *prompt_format;             /* 0x005DA204 */
    const PharaohModelTextOperations *operations;
} PharaohModelTextLoad;

enum { PHARAOH_MODEL_TEXT_SCRATCH_BYTES = 100000 };

/* The inlined steps of those loaders. open clears the spare screen and
   loads the file; 0 after logging no_screen_text or no_file_text. */
int32_t pharaoh_model_text_open(const PharaohModelTextLoad *t,
    const char *filename, const char *no_screen_text, const char *no_file_text);
/* The '{' rows from text, at most 299. */
int32_t pharaoh_model_text_count_rows(const uint8_t *text, int32_t size);
/* On a row mismatch: formats (rows + 1, expected), asks Yes/No and returns
   0 after logging the message when the answer is No. */
int32_t pharaoh_model_text_confirm_rows(const PharaohModelTextLoad *t,
    int32_t rows, int32_t expected, const char *format, const char *caption);
/* Parses rows of columns decimals after each '{', separated by ','. */
const uint8_t *pharaoh_model_text_parse_rows(const PharaohModelTextLoad *t,
    const uint8_t *text, int32_t size, int32_t *values, int32_t rows,
    int32_t columns);

#endif
