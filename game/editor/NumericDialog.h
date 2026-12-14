#pragma once

#include <stdint.h>

enum EditorNumericWidth {
    EditorNumericInt8 = 1,
    EditorNumericInt16 = 2,
    EditorNumericInt32 = 4
};

enum EditorNumericMode {
    EditorNumericPlain = 0,
    EditorNumericEmpireMap = 1,
    EditorNumericEmpireCity = 2
};

typedef void (*EditorNumericCompletion)(void *userData);

typedef struct EditorNumericMapInfo {
    int32_t mapId;                          /* 0x00BCA2B8 */
    int32_t cameraX;                        /* 0x00BCA2BC */
    int32_t cameraY;                        /* 0x00BCA2C0 */
} EditorNumericMapInfo;

/* Native dialog globals. The target pointers and the completion are the
   values stored at 0x00605964/60/5C and 0x00605A4C; the native stores the
   return window as a DWORD and reads its low BYTE. */
typedef struct EditorNumericDialog {
    int32_t x;                               /* 0x00605974 */
    int32_t y;                               /* 0x00605970 */
    int32_t width;                           /* 0x0060596C */
    int32_t mode;                            /* 0x00605968 */
    uint8_t *target8;
    int16_t *target16;
    int32_t *target32;
    int32_t value;                           /* 0x0060597C */
    int32_t digits;                          /* 0x00605978 */
    int32_t returnWindow;                   /* 0x00605980 */
    uint8_t currentWindow;                  /* 0x00E38DDA */
    uint8_t redrawRequested;                /* 0x00E38DCA */
    EditorNumericCompletion completion;
    void *completionData;
    int32_t *empireMap;                     /* 0x00605A14 */
    int32_t *empireCity;                    /* 0x00605A10 */
    EditorNumericMapInfo *mapInfo;   /* 0x00BCA2B8 */
    void (*selectEmpireMap)(void *userData, int32_t mapId); /* 0x004DE160 */
    void (*confirmEmpireCity)(void *userData, int32_t cityId); /* 0x00444270 */
    void *userData;
} EditorNumericDialog;

void EditorNumericDigit(EditorNumericDialog *dialog,
    int32_t digit);
void EditorNumericShow(EditorNumericDialog *dialog,
    int32_t x, int32_t y, int32_t width, uint8_t *target8,
    int16_t *target16, int32_t *target32, int32_t mode);
void EditorNumericShowInt16(EditorNumericDialog *dialog,
    int32_t x, int32_t y, int16_t *target,
    EditorNumericCompletion completion, void *completionData);
void EditorNumericShowInt32(EditorNumericDialog *dialog,
    int32_t x, int32_t y, int32_t *target,
    EditorNumericCompletion completion, void *completionData); /* 0x00403800 */
void EditorNumericShowInt8(EditorNumericDialog *dialog,
    int32_t x, int32_t y, uint8_t *target,
    EditorNumericCompletion completion, void *completionData); /* 0x004038E0 */
void EditorNumericConfirm(EditorNumericDialog *dialog);
void EditorNumericCancel(EditorNumericDialog *dialog);
