#pragma once

#include <stdint.h>

#include "ui/BuildingInfoDrawLive.h"

/* Bind these to the canonical drawing owners named in the comments. */
typedef struct OptionsWindowOperations {
    void *userData;
    void (*panel)(void *, int32_t x, int32_t y, int32_t widthBlocks,
        int32_t heightBlocks);                                        /* 0x00536820 */
    void (*label)(void *, int32_t id, int32_t x, int32_t y, int32_t widthBlocks,
        int32_t force, int32_t type, int32_t originX, int32_t originY); /* 0x004D6480 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t fontId, uint16_t color, int32_t originX,
        int32_t originY);                                             /* 0x004D6250 */
    void (*text)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t fontId, uint16_t color, int32_t originX, int32_t originY); /* 0x004D62F0 */
    void (*number)(void *, int32_t value, char prefix, const char *suffix, int32_t x,
        int32_t y, int32_t fontId, uint16_t color, int32_t originX,
        int32_t originY);                                             /* 0x004D6860 */
    void (*squareButtons)(void *, int32_t x, int32_t y,
        SquareButtonRecord *buttons, int32_t count);            /* 0x004256A0 */
    void (*resetClip)(void *);                                        /* 0x005370D0 */
} OptionsWindowOperations;

typedef struct OptionsWindowState {
    const int32_t *originX, *originY;          /* 0x00E38DA8/0x00E38DA4 */
    const int32_t *focus;                        /* 0x007056C8 */
    const int32_t *fontTitle, *fontNormal, *fontHighlight; /* 0x00F56FB4/F8C/FA4 */
    const int32_t *fullscreen;                   /* 0x00E38E5C */
    const uint32_t *gameOptionFlags;           /* 0x006DE510 */
    const int32_t *gameSpeed, *scrollSpeed;    /* 0x00E38E6C/0x00E38E70 */
    const uint8_t *musicOn, *speechOn;         /* 0x00E38E64/0x00E38E65 */
    const uint8_t *effectsOn, *citySoundsOn;  /* 0x00E38E63/0x00E38EC0 */
    const int32_t *musicVolume, *speechVolume; /* 0x00E38EC8/0x00E38ECC */
    const int32_t *effectsVolume, *cityVolume; /* 0x00E38EC4/0x00E38ED0 */
    const int32_t *difficulty;                   /* 0x00E39080 */
    const char *percentSuffix;                  /* 0x005E03FC */
    SquareButtonRecord *difficultyArrows; /* 0x005C8EE8, 2 records */
    int32_t *displayRedraw, *gameRedraw;       /* 0x00F53F18/0x00F53F4C */
    int32_t *speedRedraw, *soundRedraw;        /* 0x00F53F20/0x00F53F1C */
} OptionsWindowState;

/* Complete typed C translations of the option-window draw entries. */
void DisplayOptionsDraw(const OptionsWindowState *s,
    const OptionsWindowOperations *o);                          /* 0x00531190 */
void GameOptionsDraw(const OptionsWindowState *s,
    const OptionsWindowOperations *o);                          /* 0x00531480 */
void DifficultyOptionsDraw(const OptionsWindowState *s,
    const OptionsWindowOperations *o);                          /* 0x00531BE0 */
void SpeedOptionsDraw(const OptionsWindowState *s,
    const OptionsWindowOperations *o);                          /* 0x00531CC0 */
void SoundOptionsDraw(const OptionsWindowState *s,
    const OptionsWindowOperations *o);                          /* 0x00531EF0 */
