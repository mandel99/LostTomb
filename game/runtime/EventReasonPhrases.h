#pragma once

#include <stdint.h>

enum {
    EventReasonPhraseRows = 54,
    EventReasonPhraseColumns = 36,
    EventReasonTextBufferBytes = 100000
};

typedef struct EventReasonPhraseTable {
    uint8_t value[EventReasonPhraseRows]
                 [EventReasonPhraseColumns];
} EventReasonPhraseTable;

typedef struct EventReasonPhraseOperations {
    void *userData;
    void (*log)(void *userData, const char *text); /* 0x004CE6E0 (text, 0, 0) */
    int32_t (*loadFile)(void *userData, const char *filename,
        uint8_t *destination, int32_t mode);         /* 0x004CEB60 */
    int32_t (*fileSize)(void *userData, const char *filename); /* 0x004CED50 */
    int32_t (*messageBox)(void *userData, void *window, const char *text,
        const char *caption, uint32_t type);         /* IAT 0x0056F1DC */
} EventReasonPhraseOperations;

typedef struct EventReasonPhraseContext {
    uint8_t *const *spareScreen;          /* 0x00E92E1C */
    void *const *window;                   /* 0x00E39140 */
    EventReasonPhraseTable *table;  /* 0x007854A8 */
    const uint8_t *decimalTail;           /* 0x005E05AC */
    const char *noScreenText;            /* 0x005DA298 */
    const char *filename;                  /* 0x005DA280 */
    const char *noFileText;              /* 0x005DA260 */
    const char *rowCountFormat;          /* 0x005DA22C */
    const char *promptFormat;             /* 0x005DA204 */
    const char *promptCaption;            /* 0x005DA1E8 */
    const char *loadedText;               /* 0x005DA1CC */
    const EventReasonPhraseOperations *operations;
} EventReasonPhraseContext;

/* Native entry 0x0044EFA0. Loads "auto reason phrases.txt" into the spare
   screen and fills the 54-by-36 byte reason table; 0 (AL) on failure. */
uint8_t EventReasonPhrasesLoad(
    const EventReasonPhraseContext *context);
