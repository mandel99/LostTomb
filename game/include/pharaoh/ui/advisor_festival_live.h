#ifndef PHARAOH_ADVISOR_FESTIVAL_LIVE_H
#define PHARAOH_ADVISOR_FESTIVAL_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/runtime/game_file_upgrade.h"
typedef struct PharaohAdvisorFestivalLive {
    const PharaohWindowGlobals *window;
    const PharaohWindowDrawOperations *draw;
    const PharaohUpgradePlayerRecord *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *month;          /* 0x0078D7C0 */
    const int32_t *festival_image; /* 0x00F55C5C */
    const char *space_text;        /* 0x0057C048 " " */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CCC30 canonical binding */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 004D6160 canonical binding */
    void (*festival_tail)(void *); /* 005292B0 */
} PharaohAdvisorFestivalLive;
void pharaoh_advisor_festival_costs_live(const PharaohAdvisorFestivalLive *); /* 0x00529530 */
void pharaoh_advisor_festival_status_live(const PharaohAdvisorFestivalLive *); /* 0x00528F10 */
/* 0x00529320 (after the 0x00520F40 frame): god portraits over gods_enabled (7848E2);
   a disabled selected god moves the selection (player+0x44F0) on. */
void pharaoh_advisor_festival_dialog_live(const PharaohAdvisorFestivalLive *,
    const int16_t *gods_enabled,uint8_t *player);
#endif
