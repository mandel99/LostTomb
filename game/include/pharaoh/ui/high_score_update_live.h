#ifndef PHARAOH_HIGH_SCORE_UPDATE_LIVE_H
#define PHARAOH_HIGH_SCORE_UPDATE_LIVE_H
#include "pharaoh/ui/high_scores.h"
typedef struct PharaohHighScoreUpdateContext {
    const int32_t *disabled; /* 0x00E38EBC */
    const int32_t *year; /* 0x0078D7BC */
    const int32_t *month; /* 0x0078D7C0 */
    const int16_t *start_year; /* 0x007848D8 */
    uint8_t *one_shot; /* 0x00E38DD7 */
    const int8_t *mission; /* 0x00E38EA8 */
    int32_t *status; /* 0x00D38700 */
    const char *family; /* 0x00E38E74 */
    char *previous_family; /* 0x00D386E0 */
    PharaohHighScoresState *scores;
    const PharaohHighScoreRecord *baseline; /* 0x007009DC */
    const PharaohHighScoresOperations *operations;
    void *user;
    int32_t (*score)(void *,int32_t); /* 0x0041C380 */
    int32_t (*count)(void *); /* 0x004192B0 */
    int32_t (*compare)(void *,const char *,const char *); /* 0x00562370 */
    void (*update)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004C5970 */
    void (*update_baseline)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0041C600 */
} PharaohHighScoreUpdateContext;
void pharaoh_high_score_update_live(PharaohHighScoreUpdateContext *c);
#endif
