#pragma once

#include <stdint.h>

/* Native speech file names are 0x28-byte rows indexed by the mission id. */
typedef char SpeechFileName[0x28];

enum { MissionSpeechFileCount = 60 };

/* The four 60-row name tables the draw indexes (MissionSpeechFiles.c). */
extern const SpeechFileName
    missionIntroSpeechFiles[MissionSpeechFileCount];          /* 0x00579804 */
extern const SpeechFileName
    missionIntroClassicSpeechFiles[MissionSpeechFileCount];  /* 0x0057A164 */
extern const SpeechFileName
    missionVictorySpeechFiles[MissionSpeechFileCount];        /* 0x0057AAC4 */
extern const SpeechFileName
    missionVictoryClassicSpeechFiles[MissionSpeechFileCount];/* 0x0057B424 */

typedef struct MissionSpeechScreenOperations {
    void *userData;
    void (*drawImage)(void *, int32_t image, int32_t x, int32_t y);   /* 0x0053E590 on 0x00F55BB0 */
    void (*playSpeech)(void *, const char *file);                       /* 0x00539B20 */
} MissionSpeechScreenOperations;

typedef struct MissionSpeechScreenContext {
    const int32_t *screenWidth;            /* 0x00E38DB0 */
    const int32_t *screenHeight;           /* 0x00E38DAC */
    int32_t *viewWidth;                    /* 0x00D3B574 */
    int32_t *viewHeight;                   /* 0x00D3B570 */
    int32_t *viewX;                        /* 0x00D3B56C */
    int32_t *viewY;                        /* 0x00D3B568 */
    const int32_t *screenKind;             /* 0x006FDCB0: 0 intro, 1 still, 2 victory */
    const int32_t *speechDisabled;         /* 0x00E38EBC */
    const int8_t *missionId;               /* 0x00E38EA8, 0x7F none */
    const uint8_t *classicCampaign;        /* 0x00E39088 */
    const int32_t *backgroundImage;        /* 0x00F55C44 */
    int32_t *speechStarted;                /* 0x00F55B8C */
    int32_t *speechPending;                /* 0x00F55B94 */
    uint8_t *redraw;                        /* 0x00E38DCA */
    const SpeechFileName *introFiles;           /* 0x00579804 */
    const SpeechFileName *introClassicFiles;   /* 0x0057A164 */
    const SpeechFileName *victoryFiles;         /* 0x0057AAC4 */
    const SpeechFileName *victoryClassicFiles; /* 0x0057B424 */
} MissionSpeechScreenContext;

/* Complete typed C translation of Pharaoh.exe 0x0041A850: centres the
   1024x768 mission briefing/victory backdrop, draws it and starts the
   mission speech (intro uses image +1). The two native calls to the empty
   0x0051F780 have no effect and are omitted. */
void MissionSpeechScreenDraw(const MissionSpeechScreenContext *c,
    const MissionSpeechScreenOperations *o);
