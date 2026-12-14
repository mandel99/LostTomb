#pragma once

#include "editor/NumericDialog.h"
#include "editor/PopupActions.h"

#include <stdint.h>

typedef struct EditorOptionState {
    uint16_t checkbox; /* 0x00784B60 */
    uint8_t byteValue; /* 0x00784CBE */
    int32_t dwordValue; /* 0x00784C34 */
    int32_t selectionValue; /* 0x00784C38 */
    uint8_t *toggleFlags; /* 0x00784C3C */
    int32_t *indexedValues; /* 0x00784C24 */
    int32_t buttonParameter; /* 0x00D3B198 */
    int32_t exclusiveFirst; /* 0x00784C48 */
    int32_t exclusiveFirstValue; /* 0x00784C4C */
    int32_t exclusiveSecond; /* 0x00784C50 */
    int32_t exclusiveSecondValue; /* 0x00784C54 */
    int32_t enabled; /* 0x00784C58 */
    int32_t enabledValue; /* 0x00784C5C */
    uint8_t redrawRequested; /* 0x00E38DCA */
    EditorNumericDialog *numericDialog;
    void (*openSelection)(void *userData,
        SelectionPopupRequest request); /* 0x00403C00 */
    void *userData;
} EditorOptionState;

void EditorOptionToggleCheckbox(EditorOptionState *state);
void EditorOptionEditByte(EditorOptionState *state);
void EditorOptionEditDword(EditorOptionState *state);
void EditorOptionChooseValue(EditorOptionState *state);
void EditorOptionToggleIndexed(EditorOptionState *state);
void EditorOptionEditIndexed(EditorOptionState *state);
void EditorOptionToggleFirst(EditorOptionState *state);
void EditorOptionEditFirst(EditorOptionState *state);
void EditorOptionToggleSecond(EditorOptionState *state);
void EditorOptionEditSecond(EditorOptionState *state);
void EditorOptionToggleEnabled(EditorOptionState *state);
void EditorOptionEditEnabled(EditorOptionState *state);
