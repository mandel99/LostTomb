#pragma once
#include "ui/HighScores.h"
typedef struct HighScoreUpdateContext {
    const int32_t *disabled; /* 0x00E38EBC */
    const int32_t *year; /* 0x0078D7BC */
    const int32_t *month; /* 0x0078D7C0 */
    const int16_t *startYear; /* 0x007848D8 */
    uint8_t *oneShot; /* 0x00E38DD7 */
    const int8_t *mission; /* 0x00E38EA8 */
    int32_t *status; /* 0x00D38700 */
    const char *family; /* 0x00E38E74 */
    char *previousFamily; /* 0x00D386E0 */
    HighScoresState *scores;
    const HighScoreRecord *baseline; /* 0x007009DC */
    const HighScoresOperations *operations;
    void *user;
    int32_t (*score)(void *,int32_t); /* 0x0041C380 */
    int32_t (*count)(void *); /* 0x004192B0 */
    int32_t (*compare)(void *,const char *,const char *); /* 0x00562370 */
    void (*update)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004C5970 */
    void (*updateBaseline)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0041C600 */
} HighScoreUpdateContext;
void HighScoreUpdateLive(HighScoreUpdateContext *c);
