#pragma once

#include <stdint.h>

enum { MessageBoxMaxButtons = 3 };

typedef struct MessageBoxButton {
    int16_t left, top, right, bottom;
    int32_t label;
    int32_t result;
} MessageBoxButton;

typedef struct MessageBoxState {
    int32_t screenWidth, screenHeight;
    int32_t originX, originY;
    int32_t titleFont, bodyFont, titleDrawFont;
    int32_t buttonCount;
    int32_t focusedButton;
    uint8_t activated; /* 0x00F535C0 */
    int32_t selectedIndex;
    MessageBoxButton buttons[MessageBoxMaxButtons];
} MessageBoxState;

typedef struct MessageBoxOperations {
    void *userData;
    int32_t (*measureText)(void *userData, const char *text, int32_t font);
    void (*drawPanel)(void *userData, int32_t x, int32_t y,
        int32_t widthBlocks, int32_t heightBlocks);
    void (*drawInnerPanel)(void *userData, int32_t x, int32_t y,
        int32_t widthBlocks, int32_t heightBlocks);
    void (*drawCenteredText)(void *userData, const char *text,
        int32_t x, int32_t y, int32_t width, int32_t font);
    void (*drawButtonLabel)(void *userData, int32_t group,
        int32_t entry, int32_t x, int32_t y, int32_t width, int32_t font);
    void (*drawButton)(void *userData, int32_t x, int32_t y,
        int32_t width, int32_t height, uint32_t color);
} MessageBoxOperations;

typedef struct MessageBoxModalState {
    MessageBoxState *box;
    uint8_t *currentWindowId; /* 0x00E38DDA */
    uint8_t *redrawRequest; /* 0x00E38DCA */
    uint8_t *postCloseRequested; /* 0x00D3B43D */
    uint32_t *displayUnavailable; /* 0x00E39128 */
    uint32_t *displayReady; /* 0x00E3912C */
} MessageBoxModalState;

typedef struct MessageBoxModalOperations {
    void *userData;
    int32_t (*hasMessage)(void *userData); /* PeekMessageA, IAT 0x0056F184 */
    int32_t (*getTranslateDispatch)(void *userData); /* GetMessageA IAT 0x0056F190, then TranslateMessage and DispatchMessageA */
    void (*waitMessage)(void *userData); /* WaitMessage, IAT 0x0056F198 */
    int32_t (*runFrame)(void *userData, const char *title,
        const char *body, uint32_t type); /* 0x00538C80 */
    void (*postClose)(void *userData); /* PostMessageA(window, WM_CLOSE), IAT 0x0056F174 */
} MessageBoxModalOperations;

/* Native 0x00538920 and 0x00538940. */
void MessageBoxSelect(MessageBoxState *state,
    int32_t selectedIndex);
int32_t MessageBoxDraw(MessageBoxState *state,
    const MessageBoxOperations *operations,
    const char *title, const char *body, uint32_t type);

/* Native modal loop 0x00538CD0. */
int32_t MessageBoxShow(MessageBoxModalState *state,
    const MessageBoxModalOperations *operations,
    const char *title, const char *body, uint32_t type);
