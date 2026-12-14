#pragma once
#include "ui/HighScores.h"
#include "scenario/PlayerRecord.h"
typedef struct HighScoreStoreLiveState {
    HighScoreRecord *records; /* 0x00D38708, stride 4C */
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const char *family; /* 0x00E38E74 */
    const char *path; /* 0x005E02A8 */
    void (*save)(void *,HighScoreRecord *,const char *); /* 0x004C58D0, thiscall */
    void *saveContext; /* [scratch] receiver passed only to the stubbed save */
} HighScoreStoreLiveState;
void HighScoreStoreLive(const HighScoreStoreLiveState *,int32_t,int32_t,int32_t,int32_t); /* 004C5970 */
