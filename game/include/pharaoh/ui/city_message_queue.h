#ifndef PHARAOH_UI_CITY_MESSAGE_QUEUE_H
#define PHARAOH_UI_CITY_MESSAGE_QUEUE_H

#include "pharaoh/ui/city_message_text.h"
#include "pharaoh/runtime/file_exists_media_fallback.h"

typedef struct PharaohCityMessageMediaLayout {
    union { uint8_t reserved_00[0x38];
        struct { int16_t native_00,subtype; uint8_t reserved_04[0x34]; }; };
    uint32_t native_38, media_offset;
    uint8_t reserved_40[0x10];
} PharaohCityMessageMediaLayout;

typedef struct PharaohCityMessageQueueContext {
    const uint8_t *window_id;              /* 0x00E38DDA */
    int32_t *delay;                        /* 0x00EA0DA8 */
    int32_t *queue;                        /* 0x00E95080, twenty DWORD slots */
    PharaohMenuMessageRecord *messages;    /* 0x00E95228, one thousand records */
    uint32_t *category;                    /* 0x00D3A6E8 */
    uint32_t *first;                       /* 0x00D3B170 */
    uint32_t *second;                      /* 0x00D3B16C */
    uint32_t *month;                       /* 0x00D3B174 */
    int32_t *year;                         /* 0x00D3B178 */
    int32_t *current_message;              /* 0x00E951DC */
    int32_t *shown_index;                  /* 0x00E951E4 */
    uint8_t *modal_reset;                  /* 0x00E3908C */
    uint8_t *redraw;                       /* 0x00E38DC9 */
    uint32_t *popup;                       /* 0x00E950DC */
    uint32_t *show_video;                  /* 0x00F54118 */
    const int32_t *current_tick;           /* 0x00E92E0C */
    int32_t *tooltip_id;                   /* 0x00D3A6E4 */
    int32_t *tooltip_tick;                 /* 0x00D3A6C8 */
    const PharaohCityMessageMediaLayout *layouts; /* 0x00E209B8, 0x50-byte rows */
    const char *const *strings;            /* 0x00E36C74 */
    const PharaohFileExistsMediaFallbackContext *files;
    PharaohMessageDialogOpenState *dialog;
} PharaohCityMessageQueueContext;

/* Native004E1320. All UI slots alias the corresponding live dialog state.
 * In particular popup aliases dialog->event54_popup; no snapshots/defaults. */
void pharaoh_city_message_queue_process(const PharaohCityMessageQueueContext *context);

/* Bind catalogue DWORD60 and selected record WORD38 for actual004C5BF0. */
void pharaoh_city_message_dialog_show(const PharaohCityMessageQueueContext *,
    int32_t message,uint8_t templated);

#endif
