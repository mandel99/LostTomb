#pragma once
#include "scenario/PlayerRecord.h"
#include "ui/WindowDrawOperations.h"
#include "runtime/GameFileUpgrade.h"
typedef struct AdvisorFestivalLive {
    const WindowGlobals *window;
    const WindowDrawOperations *draw;
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *month;          /* 0x0078D7C0 */
    const int32_t *festivalImage; /* 0x00F55C5C */
    const char *spaceText;        /* 0x0057C048 " " */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CCC30 canonical binding */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 004D6160 canonical binding */
    void (*festivalTail)(void *); /* 005292B0 */
} AdvisorFestivalLive;
void AdvisorFestivalCostsLive(const AdvisorFestivalLive *); /* 0x00529530 */
void AdvisorFestivalStatusLive(const AdvisorFestivalLive *); /* 0x00528F10 */
/* 0x00529320 (after the 0x00520F40 frame): god portraits over godsEnabled (7848E2);
   a disabled selected god moves the selection (player+0x44F0) on. */
void AdvisorFestivalDialogLive(const AdvisorFestivalLive *,
    const int16_t *godsEnabled,CityRecord *player);
