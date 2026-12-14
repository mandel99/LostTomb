#pragma once
#include "ui/WarningScrollLive.h"
#include "ui/GenericButtonFocus.h"
typedef struct WarningInputLive {
    const WarningScrollLive *scroll;
    const int32_t *outerX; /* 0x00E95110 */
    const int32_t *outerY; /* 0x00E9510C */
    const int32_t *outerWidth; /* 0x00E95108 */
    const int32_t *outerHeight; /* 0x00E95104 */
    ImageButtonRecord *imageButtons[4]; /* 0x005C7E98, 0x005C80F0, 0x005C8118, 0x005C8140 */
    GenericButton *listButtons; /* 0x005C4830 */
    GenericButton *closeButton; /* 0x005C4810 */
    int32_t *listFocus; /* 0x007056C8 */
    int32_t *closeFocus; /* 0x007056C4 */
    const uint8_t *escapePressed; /* 0x00E38DF8 */
    uint8_t *window; /* 0x00E38DDA */
    uint8_t *redraw; /* 0x00E38DCA */
    void *user;
    void (*tooltip)(void *,int32_t,int32_t,const ImageButtonRecord *,int32_t,int32_t); /* 0x00425BC0 */
    int32_t (*imageMouse)(void *,int32_t,int32_t,ImageButtonRecord *,int32_t); /* 0x00425990 */
    int32_t (*focus)(void *,int32_t,int32_t,GenericButton *,int32_t); /* 0x00426450 */
    int32_t (*genericMouse)(void *,int32_t,int32_t,GenericButton *,int32_t); /* 0x004261D0 */
} WarningInputLive;
void WarningWindowInputLive(const WarningInputLive *); /* 0x004E1E10 */
