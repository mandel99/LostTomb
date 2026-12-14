#pragma once

#include <stdint.h>

typedef struct EditorMapDialogContext {
    const uint32_t *buttonParameter;       /* 0x00D3B198 */
    uint8_t *windowRedrawRequested;       /* 0x00E38DCA */
    uint8_t *currentWindowId;             /* 0x00E38DDA */
    char *mapName;                         /* 0x00E37078 */
    void (*normalizeName)(void *userData, char *name);          /* 0x004CE3A0 */
    /* Applies the "map" extension to the dialog's file name field. */
    void (*setExtension)(void *userData, const char *extension,
        char *fileName, int32_t length);                          /* 0x004CBEA0 */
    const char *extension;                  /* 0x00576274 */
    char *fileName;                        /* 0x00E38AEC */
    void (*finalizeName)(void *userData, char *name);           /* 0x004CE3C0 */
    const char *pathPrefix;                /* 0x0057626C */
    const uint8_t *dialogType;             /* 0x00D3B1C0 */
    int32_t (*fileExists)(void *userData, const char *path);    /* 0x004CE3F0 */
    uint8_t *errorFrames;                  /* 0x00D3B1B3 */
    void (*loadScenario)(void *userData);                       /* 0x004DE600 */
    void (*loadMapMetadata)(void *userData, const char *path); /* 0x004D5520 */
    void *userData;
} EditorMapDialogContext;

void EditorMapDialogAction(EditorMapDialogContext *context);
