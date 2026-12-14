#pragma once

#include <stdint.h>

/* Player record fields read by the festival window (0x00EA1870, stride 0x49D8). */
typedef struct FestivalPlayer {
    uint8_t reserved0000[0x0c];
    int32_t treasury;
    uint8_t reserved0010[0x44f0 - 0x10];
    int32_t selectedGod;
    int32_t festivalSize;
    uint8_t reserved44f8[0x0c];
    int32_t smallCost, largeCost, grandCost;
    int32_t grandExtraAmount;
    int32_t grandUnavailable;
    uint8_t reserved4518[0x49d8 - 0x4518];
} FestivalPlayer;

/* Bind these to the canonical drawing owners named in the comments. The text
   draws update *textWidth (0x00E20778) as the native ones do. */
typedef struct FestivalWindowOperations {
    void *userData;
    void (*panel)(void *, int32_t x, int32_t y, int32_t widthBlocks,
        int32_t heightBlocks);                                        /* 0x00536820 */
    void (*image)(void *, int32_t image, int32_t x, int32_t y);         /* 0x0053E590 */
    void (*greyRect)(void *, int32_t x, int32_t y, int32_t width, int32_t height,
        uint32_t shift);                                               /* 0x004CF090 */
    void (*border)(void *, int32_t style, int32_t x, int32_t y, int32_t width,
        int32_t height, int32_t flags, int32_t originX, int32_t originY); /* 0x004D63D0 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t fontId, uint16_t color, int32_t originX,
        int32_t originY);                                             /* 0x004D6250 */
    void (*text)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t fontId, uint16_t color, int32_t originX, int32_t originY); /* 0x004D62F0 */
    void (*amount)(void *, int32_t group, int32_t entry, int32_t value, int32_t x,
        int32_t y, int32_t fontId, uint16_t color);                   /* 0x004CCC30 */
} FestivalWindowOperations;

typedef struct FestivalWindowState {
    FestivalPlayer *players;
    const uint32_t *currentPlayer;          /* 0x00EAAC28 */
    const int16_t *godsEnabled;             /* 0x007848E2, 5 WORDs */
    const int32_t *godImageBase;           /* 0x00F55C5C */
    const int32_t *coinImageBase;          /* 0x00F571FC */
    const int32_t *originX, *originY;      /* 0x00EADD90/0x00EADD8C */
    const int32_t *focus;                    /* 0x007056C8 */
    const int32_t *fontTitle, *fontNormal; /* 0x00F56FB4/0x00F56F8C */
    int32_t *textWidth;                     /* 0x00E20778 */
} FestivalWindowState;

/* Complete typed C translations of Pharaoh.exe entries. */
void FestivalWindowDrawBackground(const FestivalWindowState *s,
    const FestivalWindowOperations *o);                         /* 0x00516080 */
void FestivalWindowDrawForeground(const FestivalWindowState *s,
    const FestivalWindowOperations *o);                         /* 0x00516210 */
