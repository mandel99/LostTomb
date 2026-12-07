#ifndef PHARAOH_RUNTIME_EVENT_REASON_PHRASES_H
#define PHARAOH_RUNTIME_EVENT_REASON_PHRASES_H

#include <stdint.h>

enum {
    PHARAOH_EVENT_REASON_PHRASE_ROWS = 54,
    PHARAOH_EVENT_REASON_PHRASE_COLUMNS = 36,
    PHARAOH_EVENT_REASON_TEXT_BUFFER_BYTES = 100000
};

typedef struct PharaohEventReasonPhraseTable {
    uint8_t value[PHARAOH_EVENT_REASON_PHRASE_ROWS]
                 [PHARAOH_EVENT_REASON_PHRASE_COLUMNS];
} PharaohEventReasonPhraseTable;

typedef struct PharaohEventReasonPhraseOperations {
    void *user_data;
    void (*log)(void *user_data, const char *text); /* 0x004CE6E0 (text, 0, 0) */
    int32_t (*load_file)(void *user_data, const char *filename,
        uint8_t *destination, int32_t mode);         /* 0x004CEB60 */
    int32_t (*file_size)(void *user_data, const char *filename); /* 0x004CED50 */
    int32_t (*message_box)(void *user_data, void *window, const char *text,
        const char *caption, uint32_t type);         /* IAT 0x0056F1DC */
} PharaohEventReasonPhraseOperations;

typedef struct PharaohEventReasonPhraseContext {
    uint8_t *const *spare_screen;          /* 0x00E92E1C */
    void *const *window;                   /* 0x00E39140 */
    PharaohEventReasonPhraseTable *table;  /* 0x007854A8 */
    const uint8_t *decimal_tail;           /* 0x005E05AC */
    const char *no_screen_text;            /* 0x005DA298 */
    const char *filename;                  /* 0x005DA280 */
    const char *no_file_text;              /* 0x005DA260 */
    const char *row_count_format;          /* 0x005DA22C */
    const char *prompt_format;             /* 0x005DA204 */
    const char *prompt_caption;            /* 0x005DA1E8 */
    const char *loaded_text;               /* 0x005DA1CC */
    const PharaohEventReasonPhraseOperations *operations;
} PharaohEventReasonPhraseContext;

/* Native entry 0x0044EFA0. Loads "auto reason phrases.txt" into the spare
   screen and fills the 54-by-36 byte reason table; 0 (AL) on failure. */
uint8_t pharaoh_event_reason_phrases_load(
    const PharaohEventReasonPhraseContext *context);

#endif
