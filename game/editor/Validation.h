#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct EditorTerrainKindContext {
    const uint32_t *modeAllowed;      /* 0x005E4C24, 12 DWORDs per row */
    const uint32_t *defaultAllowed;   /* 0x005E4CB4, 12 DWORDs per row */
    const uint8_t *scene;              /* 0x00784CB0, low byte of the DWORD */
    const int16_t *alternateIndex;    /* 0x00784B94 */
    const uint32_t *ruleMode;         /* 0x00605A3C */
} EditorTerrainKindContext;

bool EditorTerrainAllowed(uint32_t terrain); /* 0x00409620 */
uint32_t EditorTerrainKindResult(
    const EditorTerrainKindContext *context,
    uint32_t terrain, int8_t mode);
typedef struct EditorValidationOperations {
    void *userData;
    void (*selectText)(void *, int32_t group, int32_t entry);            /* 0x004CC110 */
    void (*selectTextSecondary)(void *, int32_t group, int32_t entry);  /* 0x004CC160 */
    int32_t (*messageBox)(void *, const char *title, const char *body, uint32_t type); /* 0x00538CD0 */
    bool (*foodKindsValid)(void *);                                     /* 0x00409820 */
    void (*initializeFileSelector)(void *, uint8_t maps);               /* 0x004CDFF0 on 0x00576260 */
} EditorValidationOperations;

/* The scenario's fixed map points: each list keeps its x values before its
   y values, except the two pairs, which are (x, y) words. */
typedef struct EditorValidationMap {
    const uint32_t *terrain;          /* 0x00AF598C */
    const int32_t *gridBase;         /* 0x00BCA2D8 */
    const int16_t *kindPoints;       /* 0x00784B64: 4 x, 4 y */
    const int32_t *kindPoints32;     /* 0x00784CC0: 4 x, 4 y */
    const int16_t *roadPoints;       /* 0x00784B74: 8 x, 8 y */
    const int16_t *allowedPair;      /* 0x00784C64 */
    const int16_t *roadPair;         /* 0x00784C8C */
    const int16_t *points;            /* 0x00784BC0: 8 allowed x, 8 road x, 8 allowed y, 8 road y */
    const EditorTerrainKindContext *kinds;
    const char **currentText;        /* 0x00E20768 */
    const char **secondaryText;      /* 0x00E20764 */
    uint32_t *inputPending;          /* 0x00E20998 */
    uint8_t *currentWindow;          /* 0x00E38DDA */
    uint8_t *dialogMode;             /* 0x00D3B1C0 */
    uint32_t *finalState;            /* 0x00F53F2C */
    uint8_t *redraw;                  /* 0x00E38DCA */
    const EditorValidationOperations *operations;
} EditorValidationMap;

bool EditorValidateTerrainKinds(
    const EditorValidationMap *map); /* 0x004EC360 */
bool EditorValidateRoadPoints(
    const EditorValidationMap *map); /* 0x004095C0 */
bool EditorValidateAllowedPair(
    const EditorValidationMap *map); /* 0x00409650 */
bool EditorValidateRoadPair(
    const EditorValidationMap *map); /* 0x004096E0 */
bool EditorValidateAllowedPoints(
    const EditorValidationMap *map); /* 0x00409760 */
bool EditorValidateSecondRoadPoints(
    const EditorValidationMap *map); /* 0x004097C0 */
void EditorValidateAndCommit(
    const EditorValidationMap *map); /* 0x00409830 */
