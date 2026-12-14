#pragma once
#include "ui/UiTextLayout.h"
#include <stdint.h>
/* Drawing bridges bind current native font selection and canonical draw state. */
typedef struct FileMenuDrawContext {
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    const int32_t *screenHeight; /* 0x00E38DAC */
    const int32_t *editorTool; /* 0x00775928 */
    uint8_t *redraw; /* 0x00E38DC9 */
    uint8_t *noticeTicks; /* 0x00D3B1B3 */
    const uint8_t *fileMode; /* 0x00D3B1C0 */
    const int32_t *fileCount; /* 0x006057D0 */
    const int32_t *scroll; /* 0x006059F4 */
    const int32_t *const *fileOffsets; /* 0x006057CC */
    const char *const *fileNames; /* 0x006057D8 */
    const int32_t *highlight; /* 0x007056C8 */
    const int32_t *normalFont; /* 0x00F56F8C */
    const int32_t *titleFont; /* 0x00F56FB4 */
    const int32_t *selectedFont; /* 0x00F56F9C */
    const int32_t *listFont; /* 0x00F56F94 */
    void *userData;
    void (*panel)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x00536820 */
    void (*innerPanel)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D65B0 */
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6250 */
    void (*language)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D62F0 */
    void (*text)(void *,const char *,int32_t,int32_t,int32_t,uint16_t); /* 0x004CC770: font ID, color */
    void (*buttons)(void *,int32_t,int32_t,void *,int32_t); /* 0x00425730 */
    void (*cursorReset)(void *); /* 0x004CC540 */
    void (*cursorDraw)(void *,int32_t,int32_t,uint16_t); /* 0x00537140 */
    void (*finish)(void *); /* 0x00532830 */
    void *buttonsA; /* 0x005C79F0 */
    void *buttonsB; /* 0x005C7A80 */
    const char *inputA; /* 0x00E37100 */
    const char *inputB; /* 0x00E37078 */
} FileMenuDrawContext;
void UiEditorToolLabelsLive(const FileMenuDrawContext *); /* 0052E6F0 */
void UiFileListDrawLive(const FileMenuDrawContext *); /* 00532340 */
void UiFileListWithoutExtensionDrawLive(const FileMenuDrawContext *); /* 005325F0 */
typedef struct KeypadDrawContext {
    const int32_t *active; /* 0x00605978 */
    const int32_t *value; /* 0x0060597C */
    const int32_t *highlight; /* 0x007056C8 */
    const int32_t *font; /* 0x00F56FB4 */
    const int32_t *normalFont; /* 0x00F56F8C */
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    /* Native label strings, descending by four bytes. */
    const char *labels[10]; /* 0x005F8A00 0x005F89FC 0x005F89F8 0x005F89F4 0x005F89F0 0x005F89EC 0x005F89E8 0x005F89E4 0x005F89E0 0x005F89DC */
    const char *suffix; /* 0x0057C048 */
    void *userData;
    void (*panel)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x00536820 */
    void (*fill)(void *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CD9D0 */
    void (*rect)(void *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CD680 */
    void (*number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCE90 */
    void (*text)(void *,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CC720 */
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6250 */
} KeypadDrawContext;
void UiKeypadDrawLive(const KeypadDrawContext *,int32_t x,int32_t y); /* 005309B0 */
typedef struct EditorStatusDrawContext {
    const int32_t *panelX; /* 0x00F53F64 */
    const int32_t *tool; /* 0x00605A30 */
    const int32_t *brush; /* 0x00605A34 */
    const int32_t *font; /* 0x00F56F84 */
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    const uint16_t *scenarioMode; /* 0x00784B94 */
    const uint8_t *scenarioKind; /* 0x00784CB0 */
    const int16_t *eventPoints; /* six words from 0x00784C60 */
    const int16_t *herdX; /* 16 words, 0x00784BC0 */
    const int16_t *herdY; /* 16 words, 0x00784BE0 */
    const int16_t *entryExitPoints; /* four words from 0x00784C8C */
    int32_t *textWidth; /* 0x00E20778 */
    const char *suffix; /* 0x0057C048 */
    void *userData;
    void (*fill)(void *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CD9D0 */
    void (*language)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D62F0 */
    void (*number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6860 */
    int32_t (*earthquakeCount)(void *); /* 0x0044BD00 */
    void (*noop)(void *); /* 0x0051F780, called twice */
} EditorStatusDrawContext;
void UiEditorStatusDrawLive(const EditorStatusDrawContext *); /* 00533E70 */
/* Typed views of the original 0x49D8-stride player records. Each field
 * is a separate array view bound by the caller; no duplicate record layout. */
typedef struct GiftPlayerView {
    const int32_t *savings; /* 0x00EA5CC0, player 0 +0x4450 */
    const int32_t *costs; /* 0x00EA5DE4, three gifts */
    const int32_t *variants; /* 0x00EA5DD8, three gifts */
    const int32_t *selected; /* 0x00EA5DC8 */
} GiftPlayerView;
typedef struct GiftDrawContext {
    const int32_t *playerId; /* 0x00EAAC28 */
    const int32_t *panelX; /* 0x00F53F0C */
    const int32_t *panelY; /* 0x00F53F08 */
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    const int32_t *highlight; /* 0x007056C8 */
    const int32_t *normalFont; /* 0x00F56F9C */
    const int32_t *selectedFont; /* 0x00F56FA4 */
    const int32_t *buttonFont; /* 0x00F56F8C */
    int32_t *textWidth; /* 0x00E20778 */
    const GiftPlayerView *playerViews;
    const char *suffix; /* 0x005F89CC */
    void *userData;
    void (*language)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D62F0 */
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6250 */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6160 */
    void (*number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6860 */
    void (*border)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D63D0 */
} GiftDrawContext;
void UiGiftDrawLive(const GiftDrawContext *); /* 00525720 */
