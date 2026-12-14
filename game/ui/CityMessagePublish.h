#pragma once
#include "ui/CityMessageQueue.h"
#include "ui/CityMessagePolicy.h"
#include "runtime/SoundEffectRequest.h"

typedef struct CityMessagePublishContext {
    const CityMessageQueueContext *ui;
    const CityMessagePolicyContext *policy;
    SoundEffectRequestState *sound;
    const SoundEffectRequestOperations *soundOperations;
    const int32_t *currentYear;           /* 0x0078D7BC, WORD read */
    const uint32_t *currentMonth;         /* 0x0078D7C0, BYTE read */
    uint32_t *messagesUsed;               /* 0x00E951EC */
    uint32_t *nextSequence;               /* 0x00E951F0 */
    uint32_t *postedOnce;                 /* 0x00E950E0 */
    int32_t *newestIndex;                 /* 0x00E951E8 */
    uint8_t *windowId;                    /* 0x00E38DDA, same slot as ui->windowId */
    uint8_t *messageButtonAlert;         /* 0x005C755F */
    uint32_t *specialMessagePresent;     /* 0x00E951D8 */
    uint8_t *specialMessageFlag;         /* 0x00E38DCA */
} CityMessagePublishContext;

/* Complete004E0CF0. UI, dialog, policy and media contexts borrow actual
   shared state; ui->popup aliases dialog->event54Popup. No snapshots. */
void CityMessagePost(const CityMessagePublishContext *,
    int32_t message,uint32_t argument0,uint32_t argument1,
    const int16_t *parameters,uint8_t forcePopup);
