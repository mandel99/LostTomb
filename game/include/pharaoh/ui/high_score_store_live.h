#ifndef PHARAOH_UI_HIGH_SCORE_STORE_LIVE_H
#define PHARAOH_UI_HIGH_SCORE_STORE_LIVE_H
#include "pharaoh/ui/high_scores.h"
typedef struct PharaohHighScoreStoreLive {
    PharaohHighScoreRecord *records; /* 0x00D38708, stride 4C */
    const uint8_t *players; /* 0x00EA1870, stride 49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const char *family; /* 0x00E38E74 */
    const char *path; /* 0x005E02A8 */
    void (*save)(void *,PharaohHighScoreRecord *,const char *); /* 0x004C58D0, thiscall */
    void *save_context; /* [scratch] receiver passed only to the stubbed save */
} PharaohHighScoreStoreLive;
void pharaoh_high_score_store_live(const PharaohHighScoreStoreLive *,int32_t,int32_t,int32_t,int32_t); /* 004C5970 */
#endif
