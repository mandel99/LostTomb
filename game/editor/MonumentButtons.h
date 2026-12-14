#pragma once

#include "monuments/Definitions.h"

#include <stdint.h>

enum EditorListTargetWidth {
    EditorTargetInt8 = 1,
    EditorTargetInt16 = 2
};

/* The native 16-byte monument definition rows at 0x005D19C8. */
typedef MonumentDefinition EditorMonumentDefinition;

typedef struct EditorMonumentState {
    int32_t displayMode;                              /* 0x00E38E68 */
    int32_t buttonParameter;                          /* 0x00D3B198 */
    int16_t *monumentDefinitionIds;                  /* 0x00784DE0 */
    uint8_t *animationSet;                            /* 0x00784CBC */
    int32_t definitionCount;                          /* 38 from 0x00426B30 */
    const EditorMonumentDefinition *definitions; /* 0x005D19C8 */
    int32_t *provisionsNeeded;                        /* 0x00784DE8 */
    int32_t *selectItems;                             /* 0x006057F4 */
    uint8_t *currentScreen;                           /* 0x00E38DDA */
    uint8_t *redrawRequested;                         /* 0x00E38DCA */
} EditorMonumentState;

typedef struct EditorMonumentOperations {
    void *userData;
    /* 0x0040C8B0 */
    int32_t (*goodsAvailable)(void *userData, int32_t definitionId);
    /* 0x0040CB40, which takes the definition row by value */
    int32_t (*definitionAllowed)(void *userData, int32_t era,
        const EditorMonumentDefinition *definition);
    /* 0x00403C00 */
    void (*openList)(void *userData, int32_t x, int32_t y,
        int32_t count, int32_t languageGroup, void *target,
        enum EditorListTargetWidth targetWidth,
        int32_t itemsPrepared, int32_t inEditor, int32_t rows);
    /* 0x00442870 */
    int32_t (*resourceAvailable)(void *userData, int32_t resource);
    /* 0x0040CC40 */
    int32_t (*provisionKindCount)(void *userData, int32_t monument);
    /* 0x004264D0 */
    void (*showPopup)(void *userData, int32_t message);
    /* 0x00403790 */
    void (*openNumericInput)(void *userData, int32_t x, int32_t y,
        int32_t digits, int32_t *target);
} EditorMonumentOperations;

/* Complete typed translations of native callback entries 0x0040C8A0,
   0x0040C920 and 0x0040CBE0. Their old typed LostTomb owner was recovered
   from the retired instruction-level callback cohort. */
void EditorOpenMonuments(EditorMonumentState *state);
void EditorSelectMonument(EditorMonumentState *state,
    const EditorMonumentOperations *operations);
void EditorSetMonumentEra(EditorMonumentState *state,
    const EditorMonumentOperations *operations);

/* Complete typed translation of native callback entry 0x0040CC80. */
void EditorEditBurialProvision(
    EditorMonumentState *state,
    const EditorMonumentOperations *operations);
