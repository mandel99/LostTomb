#ifndef PHARAOH_EDITOR_NUMERIC_DIALOG_H
#define PHARAOH_EDITOR_NUMERIC_DIALOG_H

#include <stdint.h>

enum PharaohEditorNumericWidth {
    PHARAOH_EDITOR_NUMERIC_INT8 = 1,
    PHARAOH_EDITOR_NUMERIC_INT16 = 2,
    PHARAOH_EDITOR_NUMERIC_INT32 = 4
};

enum PharaohEditorNumericMode {
    PHARAOH_EDITOR_NUMERIC_PLAIN = 0,
    PHARAOH_EDITOR_NUMERIC_EMPIRE_MAP = 1,
    PHARAOH_EDITOR_NUMERIC_EMPIRE_CITY = 2
};

typedef void (*PharaohEditorNumericCompletion)(void *user_data);

typedef struct PharaohEditorNumericMapInfo {
    int32_t map_id;                          /* 0x00BCA2B8 */
    int32_t camera_x;                        /* 0x00BCA2BC */
    int32_t camera_y;                        /* 0x00BCA2C0 */
} PharaohEditorNumericMapInfo;

/* Native dialog globals. The target pointers and the completion are the
   values stored at 0x00605964/60/5C and 0x00605A4C; the native stores the
   return window as a DWORD and reads its low BYTE. */
typedef struct PharaohEditorNumericDialog {
    int32_t x;                               /* 0x00605974 */
    int32_t y;                               /* 0x00605970 */
    int32_t width;                           /* 0x0060596C */
    int32_t mode;                            /* 0x00605968 */
    uint8_t *target8;
    int16_t *target16;
    int32_t *target32;
    int32_t value;                           /* 0x0060597C */
    int32_t digits;                          /* 0x00605978 */
    int32_t return_window;                   /* 0x00605980 */
    uint8_t current_window;                  /* 0x00E38DDA */
    uint8_t redraw_requested;                /* 0x00E38DCA */
    PharaohEditorNumericCompletion completion;
    void *completion_data;
    int32_t *empire_map;                     /* 0x00605A14 */
    int32_t *empire_city;                    /* 0x00605A10 */
    PharaohEditorNumericMapInfo *map_info;   /* 0x00BCA2B8 */
    void (*select_empire_map)(void *user_data, int32_t map_id); /* 0x004DE160 */
    void (*confirm_empire_city)(void *user_data, int32_t city_id); /* 0x00444270 */
    void *user_data;
} PharaohEditorNumericDialog;

void pharaoh_editor_numeric_digit(PharaohEditorNumericDialog *dialog,
    int32_t digit);
void pharaoh_editor_numeric_show(PharaohEditorNumericDialog *dialog,
    int32_t x, int32_t y, int32_t width, uint8_t *target8,
    int16_t *target16, int32_t *target32, int32_t mode);
void pharaoh_editor_numeric_show_int16(PharaohEditorNumericDialog *dialog,
    int32_t x, int32_t y, int16_t *target,
    PharaohEditorNumericCompletion completion, void *completion_data);
void pharaoh_editor_numeric_show_int32(PharaohEditorNumericDialog *dialog,
    int32_t x, int32_t y, int32_t *target,
    PharaohEditorNumericCompletion completion, void *completion_data); /* 0x00403800 */
void pharaoh_editor_numeric_show_int8(PharaohEditorNumericDialog *dialog,
    int32_t x, int32_t y, uint8_t *target,
    PharaohEditorNumericCompletion completion, void *completion_data); /* 0x004038E0 */
void pharaoh_editor_numeric_confirm(PharaohEditorNumericDialog *dialog);
void pharaoh_editor_numeric_cancel(PharaohEditorNumericDialog *dialog);

#endif
