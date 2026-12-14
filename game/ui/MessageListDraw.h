#pragma once

#include <stdint.h>

#include "rendering/ImageDraw.h"
#include "runtime/TextLoading.h"
#include "ui/BitmapFont.h"
#include "ui/ButtonBorder.h"
#include "ui/GenericButtonFocus.h"
#include "ui/TokenExpansion.h"

/* Bind these to the canonical drawing owners named in the comments. */
typedef struct MessageListOperations {
    void *userData;
    void (*city)(void *);                                              /* 0x004DDDC0 */
    void (*panel)(void *, int32_t x, int32_t y, int32_t widthBlocks,
        int32_t heightBlocks);                                        /* 0x00536820 */
    void (*innerPanel)(void *, int32_t x, int32_t y, int32_t widthBlocks,
        int32_t heightBlocks);                                        /* 0x00536A30 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t fontId, uint16_t color);               /* 0x004CCB30 */
    void (*text)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t fontId, uint16_t color);                              /* 0x004CCBB0 */
    void (*wrapped)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t fontId, uint16_t color);               /* 0x004CCFD0 */
} MessageListOperations;

/* Message list window layout globals 0x00E950F4..0x00E95110. */
typedef struct MessageListLayout {
    int32_t innerHeightBlocks;   /* 0x00E950F4 */
    int32_t innerWidthBlocks;    /* 0x00E950F8 */
    int32_t innerY;               /* 0x00E950FC */
    int32_t innerX;               /* 0x00E95100 */
    int32_t heightBlocks;         /* 0x00E95104 */
    int32_t widthBlocks;          /* 0x00E95108 */
    int32_t y;                     /* 0x00E9510C */
    int32_t x;                     /* 0x00E95110 */
} MessageListLayout;

typedef struct MessageListState {
    MessageListLayout *layout;                /* 0x00E950F4 */
    const int32_t *originX, *originY;              /* 0x00E38DA8/0x00E38DA4 */
    const int32_t *messageCount;                    /* 0x00E951EC */
    const int32_t *fontTitle, *fontNormal, *fontEmpty; /* 0x00F56FB4/F8C/F94 */
} MessageListState;

typedef struct MessageListRecord {
    int32_t parameter1, parameter2;
    int16_t year, type, sequence;
    uint8_t isRead, month;
    int16_t phrases[15];
    uint8_t reserved2e[2];
} MessageListRecord;

typedef struct MessageLanguageRecord {
    int16_t type, messageType;
    uint8_t reserved04[0x34];
    int32_t urgent, videoText, reserved40, titleText;
    int32_t subtitleText, contentText;
} MessageLanguageRecord;

typedef struct MessageListForegroundState {
    const MessageListLayout *layout;         /* 0x00E950F4 */
    MessageListRecord *messages;             /* 0x00E95228 */
    const MessageLanguageRecord *languageMessages; /* 0x00E209B8 */
    const uint8_t *languageMessageData;           /* value of 0x00E36C74 */
    int32_t *messageCount;                         /* 0x00E951EC */
    int32_t *scrollPosition;                       /* 0x00E9511C */
    int32_t *scroll;                                /* 0x00E95120 */
    int32_t *thumbDragged;                         /* 0x00E95118 */
    int32_t *thumbY;                               /* 0x00E95114 */
    int32_t *focusPrimary;                         /* 0x007056C8 */
    int32_t *focusSecondary;                       /* 0x007056C4 */
    int32_t *shownType;                            /* 0x00E951DC */
    int32_t *shownIndex;                           /* 0x00E951E4 */
    uint8_t *uiRedraw;                             /* 0x00E38DC9 */
    const int32_t *messageIconBase;               /* 0x00F566EC */
    const int32_t *panelButtonBase;               /* 0x00F56494 */
    const int32_t *fontRed;                        /* 0x00F56FA4 */
    const int32_t *fontWhite;                      /* 0x00F56F9C */
    ImageButtonRecord *helpButton;          /* 0x005C7E98 */
    ImageButtonRecord *closeButton;         /* 0x005C80F0 */
    ImageButtonRecord *scrollUpButton;     /* 0x005C8118 */
    ImageButtonRecord *scrollDownButton;   /* 0x005C8140 */
    ImageButtonDrawState *buttonDrawing;
    ImageDrawContext *imageDrawing;
    const ButtonBorderContext *buttonBorder;
    /* Glyphs of fontWhite and fontRed: the host keeps one glyph set per font id. */
    const BitmapFont *font, *focusedFont;
    BitmapTextDrawState *textDrawing;
    TextSelection *textSelection;
    char *numberScratch256;
    const TextPointerTable *eventTexts;
    const TokenExpansionEntry *eventTokens;
    const TokenExpansionOperations *eventOperations;
} MessageListForegroundState;

/* Complete typed C translation of Pharaoh.exe 0x004E1870. */
void MessageListDrawBackground(const MessageListState *s,
    const MessageListOperations *o);

/* Complete typed C translation of Pharaoh.exe 0x004E1A50. */
void MessageListDrawMessages(MessageListForegroundState *state);
