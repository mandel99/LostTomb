#pragma once

#include "ui/RichText.h"
#include <stdint.h>

typedef struct MenuMessageRecord {
    uint32_t first;
    uint32_t second;
    int16_t kind;
    int16_t message;
    union { uint8_t reserved0c[2]; int16_t sequence; };
    uint8_t read;
    uint8_t source;
    int16_t templateId;                 /* body phrase when phrases are enabled */
    union { uint8_t reserved12[30];
        struct { uint8_t native12[20]; uint16_t native26;
            uint8_t native28[8]; };
        /* Phrase ids and request terms the dialog 0x004C5E60 reads. */
        struct { int16_t titlePhrase, subtitlePhrase; uint8_t reserved16[2];
            int16_t requestAmount, requestResource, requestReward; }; };
} MenuMessageRecord;

typedef struct MenuMessageState {
    uint32_t buttonParameter;
    int32_t scrollIndex;
    int32_t scrollReset;
    int32_t visibleCount;
    int32_t messageCount;
    int32_t selectedMessage;
    int32_t selectedDetail;
    int32_t currentMessage;
    int32_t activeMessageId;
    uint32_t messageKind;
    uint32_t messageSource;
    uint32_t messageFirst;
    uint32_t messageSecond;
    uint32_t overlayGroup;
    uint32_t overlaySecondary;
    uint32_t currentOverlay;
    const uint32_t *overlayValues;
    uint8_t currentScreen;
    uint8_t redrawRequested;
    MenuMessageRecord *messages;
    uint16_t (*messageCategory)(void *userData, int32_t message);
    void (*closeMessagePanel)(void *userData);
    void (*showMessage)(void *userData, int32_t message, int32_t value,
        uint8_t templated);
    uint32_t (*groupTile)(void *userData, int32_t group);
    void (*goToTile)(void *userData, uint32_t tile);
    void (*prepareMessage)(void *userData, int32_t message);
    void (*sortMessages)(void *userData);
    void (*refreshOverlay)(void *userData);
    void *userData;
} MenuMessageState;

typedef struct MessageDialogCloseState {
    int32_t showVideo;
    uint8_t previousWindow;
    uint8_t currentWindow;
    int32_t messageCategory;
    uint8_t redrawRequested;
    void (*stopVideo)(void *userData);
    void *userData;
} MessageDialogCloseState;

typedef struct CityMessageMediaLayout {
    union { uint8_t reserved00[0x38];
        struct { int16_t native00,subtype; uint8_t reserved04[0x34]; }; };
    uint32_t native38, mediaOffset;
    uint8_t reserved40[0x10];
} CityMessageMediaLayout;

typedef struct MessageDialogOpenState {
    uint8_t *hasPhrases;         /* 0x00D3B184 */
    uint16_t *phraseCount;       /* 0x00D3B186 */
    uint32_t *dialogWordsA;     /* 0x00D3AE04, 200 dwords */
    uint32_t *dialogWordsB;     /* 0x00D3AAE4, 200 dwords */
    int32_t *messageId;          /* 0x00D3B124 */
    uint32_t *messageParameter;  /* 0x00D3B140 */
    uint32_t *dialogStateAae0;  /* 0x00D3AAE0 */
    uint32_t *dialogStateB130;  /* 0x00D3B130 */
    uint32_t *dialogStateB138;  /* 0x00D3B138 */
    uint32_t *dialogStateB12c;  /* 0x00D3B12C */
    uint32_t *dialogVisible;     /* 0x00D3B180 */
    uint32_t *previousWindowId; /* 0x00D3B17C */
    /* The dialog reads the shown message's phrase count and the media
       offset of its own layout row. */
    const CityMessageMediaLayout *layouts; /* 0x00E209B8, 0x50-byte rows */
    const MenuMessageRecord *messages;     /* 0x00E95228 */
    const int32_t *shownIndex;                   /* 0x00E951E4 */
    const uint32_t *event54Popup; /* 0x00E950DC */
    uint8_t *redrawRequested;     /* 0x00E38DCA */
    uint8_t *currentWindowId;    /* 0x00E38DDA */
    RichTextState *richText;
} MessageDialogOpenState;

typedef struct MessageInputRow {
    int32_t top;
    int32_t bottom;
    int32_t left;
    int32_t right;
    int32_t value;
} MessageInputRow;

void MenuMessageTen(MenuMessageState *state);
void MenuMessageGoTo(MenuMessageState *state);
void MenuMessageHelp(MenuMessageState *state);
void MenuMessageScroll(MenuMessageState *state);
void MenuMessageOpen(MenuMessageState *state);
void MenuMessageDelete(MenuMessageState *state);
void MenuMessageDeleteRead(MenuMessageState *state);
void MenuOverlaySelect(MenuMessageState *state);
void MessageDialogClose(MessageDialogCloseState *state);
/* Native entry 0x004C5BF0. */
void MessageDialogShow(MessageDialogOpenState *state,
    int32_t messageId, uint32_t parameter, uint8_t hasPhrases);
int32_t MessageCountEmptySlots(const int16_t slots[1000]);
int32_t MessageInputHitTest(uint8_t active,
    const MessageInputRow *rows, int32_t count,
    int32_t mouseX, int32_t mouseY);
