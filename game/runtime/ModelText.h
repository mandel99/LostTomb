#pragma once

#include <stdint.h>

/* Native loader helper: checks up to 999 bytes for a digit or minus sign. */
uint32_t ModelTextSkipToNumber(const char *text);

/* The services the native model text loaders 0x00540C90, 0x00540ED0,
   0x00541160 and 0x00541310 share. */
typedef struct ModelTextOperations {
    void *userData;
    void (*log)(void *userData, const char *text); /* 0x004CE6E0 (text, 0, 0) */
    int32_t (*loadFile)(void *userData, const char *filename,
        uint8_t *destination, int32_t mode);         /* 0x004CEB60 */
    int32_t (*fileSize)(void *userData, const char *filename); /* 0x004CED50 */
    int32_t (*messageBox)(void *userData, void *window, const char *text,
        const char *caption, uint32_t type);         /* IAT 0x0056F1DC */
} ModelTextOperations;

typedef struct ModelTextLoad {
    uint8_t *const *spareScreen;          /* 0x00E92E1C */
    void *const *window;                   /* 0x00E39140 */
    const uint8_t *decimalTail;           /* 0x005E05AC */
    const char *promptFormat;             /* 0x005DA204 */
    const ModelTextOperations *operations;
} ModelTextLoad;

enum { ModelTextScratchBytes = 100000 };

/* The inlined steps of those loaders. open clears the spare screen and
   loads the file; 0 after logging noScreenText or noFileText. */
int32_t ModelTextOpen(const ModelTextLoad *t,
    const char *filename, const char *noScreenText, const char *noFileText);
/* The '{' rows from text, at most 299. */
int32_t ModelTextCountRows(const uint8_t *text, int32_t size);
/* On a row mismatch: formats (rows + 1, expected), asks Yes/No and returns
   0 after logging the message when the answer is No. */
int32_t ModelTextConfirmRows(const ModelTextLoad *t,
    int32_t rows, int32_t expected, const char *format, const char *caption);
/* Parses rows of columns decimals after each '{', separated by ','. */
const uint8_t *ModelTextParseRows(const ModelTextLoad *t,
    const uint8_t *text, int32_t size, int32_t *values, int32_t rows,
    int32_t columns);
