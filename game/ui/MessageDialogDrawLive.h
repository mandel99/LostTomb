#pragma once
#include <stdint.h>
#include <stddef.h>
#include "ui/MessageActions.h"
#include "events/EventQueries.h"
#include "commerce/EmpireQueries.h"
#include "scenario/PlayerRecord.h"
#include "ui/CityMessageRecord.h"

typedef struct DialogLayoutRecord {
    int16_t type, subtype, reserved, x, y, width, height;
    int16_t image, imageX, imageY, secondImage, secondImageX, secondImageY;
    int16_t titleX, titleY, subtitleX, subtitleY;
    uint8_t reserved2[4];
    int16_t videoX, videoY;
    uint8_t reserved3[26];
    uint32_t titleOffset, subtitleOffset, bodyOffset;
} DialogLayoutRecord;
_Static_assert(sizeof(DialogLayoutRecord)==0x50,"dialog stride");
_Static_assert(offsetof(DialogLayoutRecord,titleOffset)==0x44,"title offset");
_Static_assert(offsetof(DialogLayoutRecord,videoX)==0x26,"video offset");

typedef struct MessageDialogDrawOperations {
    void *user;
    void (*format)(void *,int32_t,char *,int32_t); /* 00448330 */
    void (*city)(void *); /* 004DDDC0 */
    void (*sidebar)(void *); /* 0051E990 */
    void (*panel)(void *,int32_t,int32_t,int32_t,int32_t); /* 00536820 */
    void (*centered)(void *,const uint8_t *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CC720 */
    void (*raw)(void *,const uint8_t *,int32_t,int32_t,int32_t,uint16_t); /* 004CC770 */
    void (*image)(void *,int32_t,int32_t,int32_t); /* 0053E590 */
    void (*pattern)(void *,int32_t,int32_t,int32_t,int32_t); /* 00536990 */
    void (*wrapped)(void *,const uint8_t *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CD010 */
    void (*rich)(void *,const uint8_t *,int32_t,int32_t,int32_t,int32_t,int32_t); /* 004C8070 */
    void (*inner)(void *,int32_t,int32_t,int32_t,int32_t); /* 00536A30 */
    void (*fill)(void *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CD9D0 */
    void (*resetLinks)(void *); /* 004C8040 */
    void (*text)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CCBB0 */
    void (*year)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CCCB0 */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CCC30 */
    const uint8_t *(*playerName)(void *); /* 00447840 */
    void (*number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,uint16_t); /* 004CCE00 */
    void (*requestButtons)(void *); /* 004C5CE0 */
    void (*finish)(void *); /* 004C72B0 */
} MessageDialogDrawOperations;

typedef struct MessageDialogDrawLiveState {
    DialogLayoutRecord *layouts; /* 0x00E209B8 */
    const uint8_t *languageData; /* pointer stored at 0x00E36C74 */
    const CityMessageRecord *messages; /* 0x00E95228 */
    const int32_t *selectedMessage; /* 0x00E951E4 */
    const int32_t *layoutId; /* 0x00D3B124 */
    const uint8_t *hasPhrases; /* 0x00D3B184 */
    const int32_t *originX,*originY,*screenWidth,*screenHeight; /* 0x00E38DA8 0x00E38DA4 0x00E38DB0 0x00E38DAC */
    const int32_t *fontA,*fontB,*fontTitle,*fontSubtitle; /* 0x00F56FAC 0x00F56F9C 0x00F56FB4 0x00F56F8C */
    int32_t *activeFontA,*activeFontB; /* 0x00D3B164 0x00D3B168 */
    const int32_t *suppressBackground; /* 0x00D3B140 */
    uint8_t *redraw; /* 0x00E38DCA */
    int32_t *x,*y,*padding,*bodyX,*bodyY,*subtitleWidth; /* 0x00D3B160 0x00D3B15C 0x00D3B144 0x00D3B154 0x00D3B150 0x00D3B158 */
    const int32_t *specialImageMode; /* 0x00978D7C */
    const int32_t *specialImage,*specialImageAlt,*imageBase,*imageBaseAlt,*resourceBase; /* 0x00F55C7C 0x00F5690C 0x00F55C04 0x00F5731C 0x00F571FC */
    const int16_t *lastImageHeight; /* 0x00D3B5BC */
    int32_t *textHeight,*textWidth; /* 0x00E20774 0x00E20778 */
    int32_t *lineCount,*visibleLines,*bodyHeight,*bodyWidth,*scroll; /* 0x00D3B138 0x00D3B13C 0x00D3B148 0x00D3B14C 0x00D3B134 */
    uint8_t *scrollUpVisible,*scrollDownVisible; /* 0x005C7E10 0x005C7E38 */
    const int32_t *showVideo; /* 0x00D3B180 */
    int32_t *clipLeft,*clipRight,*clipTop,*clipBottom; /* 0x00D3B55C 0x00D3B558 0x00D3B554 0x00D3B550 */
    const int32_t *month,*year,*parameter,*resource; /* 0x00D3B174 0x00D3B178 0x00D3B170 0x00D3B16C */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const CityRecord *players; /* 0x00EA1870 */
    const uint8_t *alternateNames; /* 0x00E39088 */
    const EmpireCityRecord *cities; /* 0x0077DE00 */
    const int32_t *eventCount; /* 0x00785D70 */
    const ScenarioEvent *events; /* 0x00785D74 */
    const char *suffixGeneral,*suffixQuantity; /* 0x0057C048 0x005E03EC */
    const MessageDialogDrawOperations *ops;
} MessageDialogDrawLiveState;
void MessageDialogDrawLive(const MessageDialogDrawLiveState *c); /* 004C5E60 */
