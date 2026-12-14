#pragma once

#include "ui/CityMessageText.h"
#include "runtime/FileExistsMediaFallback.h"
#include "ui/CityMessageRecord.h"

typedef struct CityMessageQueueContext {
    const uint8_t *windowId;              /* 0x00E38DDA */
    int32_t *delay;                        /* 0x00EA0DA8 */
    int32_t *queue;                        /* 0x00E95080, twenty DWORD slots */
    CityMessageRecord *messages;    /* 0x00E95228, one thousand records */
    uint32_t *category;                    /* 0x00D3A6E8 */
    uint32_t *first;                       /* 0x00D3B170 */
    uint32_t *second;                      /* 0x00D3B16C */
    uint32_t *month;                       /* 0x00D3B174 */
    int32_t *year;                         /* 0x00D3B178 */
    int32_t *currentMessage;              /* 0x00E951DC */
    int32_t *shownIndex;                  /* 0x00E951E4 */
    uint8_t *modalReset;                  /* 0x00E3908C */
    uint8_t *redraw;                       /* 0x00E38DC9 */
    uint32_t *popup;                       /* 0x00E950DC */
    uint32_t *showVideo;                  /* 0x00F54118 */
    const int32_t *currentTick;           /* 0x00E92E0C */
    int32_t *tooltipId;                   /* 0x00D3A6E4 */
    int32_t *tooltipTick;                 /* 0x00D3A6C8 */
    const CityMessageMediaLayout *layouts; /* 0x00E209B8, 0x50-byte rows */
    const char *const *strings;            /* 0x00E36C74 */
    const FileExistsMediaFallbackContext *files;
    MessageDialogOpenState *dialog;
} CityMessageQueueContext;

/* Native004E1320. All UI slots alias the corresponding live dialog state.
 * In particular popup aliases dialog->event54Popup; no snapshots/defaults. */
void CityMessageQueueProcess(const CityMessageQueueContext *context);

/* Bind catalogue DWORD60 and selected record WORD38 for actual004C5BF0. */
void CityMessageDialogShow(const CityMessageQueueContext *,
    int32_t message,uint8_t templated);
