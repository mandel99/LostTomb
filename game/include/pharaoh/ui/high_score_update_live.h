#ifndef PHARAOH_HIGH_SCORE_UPDATE_LIVE_H
#define PHARAOH_HIGH_SCORE_UPDATE_LIVE_H
#include "pharaoh/ui/high_scores.h"
typedef struct PharaohHighScoreUpdateContext {
    const int32_t *disabled,*year,*month;
    const int16_t *start_year;
    uint8_t *one_shot;
    const int8_t *mission;
    int32_t *status;
    const char *family;
    char *previous_family;
    PharaohHighScoresState *scores;
    const PharaohHighScoreRecord *baseline;
    const PharaohHighScoresOperations *operations;
    void *user;
    int32_t (*score)(void *,int32_t);
    int32_t (*count)(void *);
    int32_t (*compare)(void *,const char *,const char *);
    void (*update)(void *,int32_t,int32_t,int32_t,int32_t);
    void (*update_baseline)(void *,int32_t,int32_t,int32_t,int32_t);
} PharaohHighScoreUpdateContext;
void pharaoh_high_score_update_live(PharaohHighScoreUpdateContext *c);
#endif
