#pragma once
#include "rendering/ImageDraw.h"
#include "rendering/UpperSpriteDraw.h"
#include "runtime/CityView.h"
#include "assets/SpriteLibraries.h"
#include <stddef.h>

typedef struct TemplePreviewOffset { int32_t x,y; } TemplePreviewOffset;
typedef struct TemplePreviewPart {
    int32_t group, imageOffset[4];
} TemplePreviewPart;
typedef struct TemplePreviewImageGroup {
    int32_t firstImage; uint32_t reserved;
} TemplePreviewImageGroup;
typedef struct TemplePreviewPlayer {
    uint8_t reserved[0x4478];
    int16_t fixedRotation;
    uint8_t tail[0x49d8-0x447a];
} TemplePreviewPlayer;
_Static_assert(sizeof(TemplePreviewPart)==20,"native table stride");
_Static_assert(sizeof(TemplePreviewOffset)==8,"native offset stride");
_Static_assert(sizeof(TemplePreviewImageGroup)==8,"native group stride");
_Static_assert(sizeof(TemplePreviewPlayer)==0x49d8 && offsetof(TemplePreviewPlayer,fixedRotation)==0x4478,"native player layout");
typedef struct TempleComplexPreviewLiveState {
    const int32_t *cursorX,*cursorY; /* 0x00BCA304, 0x00BCA308 */
    const int32_t *viewOrientation,*gridOrigin; /* 0x00BCA2E0, 0x00BCA2D8 */
    int32_t *rotation; /* 0x00BC9714 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const TemplePreviewPlayer *players; /* 0x00EA1870 */
    const uint32_t *terrain; /* 0x00AF598C */
    const TemplePreviewOffset *anchors; /* 0x005E00CC, 16 rows */
    const TemplePreviewPart *parts; /* 0x005DF9B0, 91 rows */
    const TemplePreviewImageGroup *groups; /* 0x00F55BB4 */
    const TemplePreviewOffset *middleOffsets,*endOffsets; /* 0x005DF850, 0x005DF870 */
    const int32_t *middleAdjust,*endAdjust; /* 0x005DF890, 0x005DF8A0 */
    const int32_t *doubleWidth,*doubleHeight,*tileWidth,*tileHeight; /* 0x0070E458, 0x0070E448, 0x0070E45C, 0x0070E44C */
    const int32_t *ghostImage,*firstImage,*middleImage,*lastImage; /* 0x00F56BE4, 0x00F56D7C, 0x00F56D84, 0x00F56D8C */
    uint16_t *tint; /* 0x0070E120, aliases image draw tint */
    const char *const *libraryNames; /* 0x005E018C, five names */
    const CityViewContext *view;
    ImageDrawContext *images;
    const UpperSpriteDrawContext *upper;
    const SpriteLibraryLoadContext *library;
    int16_t (*asyncKeyState)(int32_t); /* IAT 0x0056F1E4 */
} TempleComplexPreviewLiveState;
/* Valid native inputs: temple type 60..69, orientation 0/2/4/6, rotation 0..3,
 * bordered terrain grid; all pointed contexts share native live state. */
void TempleComplexPreviewLive(const TempleComplexPreviewLiveState *,int32_t type); /* 004C0F30 */
