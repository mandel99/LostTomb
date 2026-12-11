#ifndef PHARAOH_UI_MISSION_SPEECH_SCREEN_H
#define PHARAOH_UI_MISSION_SPEECH_SCREEN_H

#include <stdint.h>

/* Native speech file names are 0x28-byte rows indexed by the mission id. */
typedef char PharaohSpeechFileName[0x28];

enum { PHARAOH_MISSION_SPEECH_FILE_COUNT = 60 };

/* The four 60-row name tables the draw indexes (mission_speech_files.c). */
extern const PharaohSpeechFileName
    pharaoh_mission_intro_speech_files[PHARAOH_MISSION_SPEECH_FILE_COUNT];          /* 0x00579804 */
extern const PharaohSpeechFileName
    pharaoh_mission_intro_classic_speech_files[PHARAOH_MISSION_SPEECH_FILE_COUNT];  /* 0x0057A164 */
extern const PharaohSpeechFileName
    pharaoh_mission_victory_speech_files[PHARAOH_MISSION_SPEECH_FILE_COUNT];        /* 0x0057AAC4 */
extern const PharaohSpeechFileName
    pharaoh_mission_victory_classic_speech_files[PHARAOH_MISSION_SPEECH_FILE_COUNT];/* 0x0057B424 */

typedef struct PharaohMissionSpeechScreenOperations {
    void *user_data;
    void (*draw_image)(void *, int32_t image, int32_t x, int32_t y);   /* 0x0053E590 on 0x00F55BB0 */
    void (*play_speech)(void *, const char *file);                       /* 0x00539B20 */
} PharaohMissionSpeechScreenOperations;

typedef struct PharaohMissionSpeechScreenContext {
    const int32_t *screen_width;            /* 0x00E38DB0 */
    const int32_t *screen_height;           /* 0x00E38DAC */
    int32_t *view_width;                    /* 0x00D3B574 */
    int32_t *view_height;                   /* 0x00D3B570 */
    int32_t *view_x;                        /* 0x00D3B56C */
    int32_t *view_y;                        /* 0x00D3B568 */
    const int32_t *screen_kind;             /* 0x006FDCB0: 0 intro, 1 still, 2 victory */
    const int32_t *speech_disabled;         /* 0x00E38EBC */
    const int8_t *mission_id;               /* 0x00E38EA8, 0x7F none */
    const uint8_t *classic_campaign;        /* 0x00E39088 */
    const int32_t *background_image;        /* 0x00F55C44 */
    int32_t *speech_started;                /* 0x00F55B8C */
    int32_t *speech_pending;                /* 0x00F55B94 */
    uint8_t *redraw;                        /* 0x00E38DCA */
    const PharaohSpeechFileName *intro_files;           /* 0x00579804 */
    const PharaohSpeechFileName *intro_classic_files;   /* 0x0057A164 */
    const PharaohSpeechFileName *victory_files;         /* 0x0057AAC4 */
    const PharaohSpeechFileName *victory_classic_files; /* 0x0057B424 */
} PharaohMissionSpeechScreenContext;

/* Complete typed C translation of Pharaoh.exe 0x0041A850: centres the
   1024x768 mission briefing/victory backdrop, draws it and starts the
   mission speech (intro uses image +1). The two native calls to the empty
   0x0051F780 have no effect and are omitted. */
void pharaoh_mission_speech_screen_draw(const PharaohMissionSpeechScreenContext *c,
    const PharaohMissionSpeechScreenOperations *o);

#endif
