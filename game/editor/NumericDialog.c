#include "editor/NumericDialog.h"
#include "core/StaticObjects.h"

enum {
    ScreenEditorNumericInput = 14,
    RedrawAll = 1,
    EmpireMapMax = 33,
    EmpireMapCameraX = 109,
    EmpireMapCameraY = 218
};

static void EnterNumericWindow(EditorNumericDialog *dialog,
    uint8_t previousWindow, EditorNumericCompletion completion,
    void *completionData)
{
    dialog->completion = completion;
    dialog->completionData = completionData;
    dialog->returnWindow = previousWindow;
    dialog->value = 0;
    dialog->digits = 0;
    dialog->currentWindow = ScreenEditorNumericInput;
}

/* Complete C translation of Pharaoh.exe 0x004035A0. */
void EditorNumericDigit(EditorNumericDialog *dialog,
    int32_t digit)
{
    const int32_t digitLimit =
        dialog->width == EditorNumericInt8 ? 3 : 5;
    if (dialog->digits < digitLimit) {
        dialog->redrawRequested = RedrawAll;
        dialog->value = digit + dialog->value * 10;
        dialog->digits++;
        (void)NativeReturnZero0047d350();
    }
}

/* Complete C translation of Pharaoh.exe 0x00403790; native globals are
 * represented by dialog fields. */
void EditorNumericShow(EditorNumericDialog *dialog,
    int32_t x, int32_t y, int32_t width, uint8_t *target8,
    int16_t *target16, int32_t *target32, int32_t mode)
{
    const uint8_t previousWindow = dialog->currentWindow;
    dialog->x = x;
    dialog->y = y;
    dialog->mode = mode;
    dialog->target8 = target8;
    dialog->width = width;
    dialog->target32 = target32;
    dialog->target16 = target16;
    EnterNumericWindow(dialog, previousWindow, 0, 0);
}

void EditorNumericShowInt16(EditorNumericDialog *dialog,
    int32_t x, int32_t y, int16_t *target,
    EditorNumericCompletion completion, void *completionData)
{
    const uint8_t previousWindow = dialog->currentWindow;
    dialog->target16 = target;
    dialog->x = x;
    dialog->y = y;
    dialog->width = EditorNumericInt16;
    dialog->mode = EditorNumericPlain;
    dialog->target8 = 0;
    dialog->target32 = 0;
    EnterNumericWindow(dialog, previousWindow, completion, completionData);
}

/* Complete C translation of Pharaoh.exe 0x00403800. */
void EditorNumericShowInt32(EditorNumericDialog *dialog,
    int32_t x, int32_t y, int32_t *target,
    EditorNumericCompletion completion, void *completionData)
{
    const uint8_t previousWindow = dialog->currentWindow;
    dialog->target32 = target;
    dialog->x = x;
    dialog->y = y;
    dialog->width = EditorNumericInt32;
    dialog->mode = EditorNumericPlain;
    dialog->target8 = 0;
    dialog->target16 = 0;
    EnterNumericWindow(dialog, previousWindow, completion, completionData);
}

/* Complete C translation of Pharaoh.exe 0x004038E0. */
void EditorNumericShowInt8(EditorNumericDialog *dialog,
    int32_t x, int32_t y, uint8_t *target,
    EditorNumericCompletion completion, void *completionData)
{
    const uint8_t previousWindow = dialog->currentWindow;
    dialog->target8 = target;
    dialog->x = x;
    dialog->y = y;
    dialog->width = EditorNumericInt8;
    dialog->mode = EditorNumericPlain;
    dialog->target16 = 0;
    dialog->target32 = 0;
    EnterNumericWindow(dialog, previousWindow, completion, completionData);
}

void EditorNumericConfirm(EditorNumericDialog *dialog)
{
    int32_t sign = 1;
    if (dialog->width == EditorNumericInt16 &&
        *dialog->target16 < 0) {
        *dialog->target16 = (int16_t)dialog->value;
        sign = -1;
    } else if (dialog->width == EditorNumericInt32 &&
        *dialog->target32 < 0) {
        *dialog->target32 = dialog->value;
        sign = -1;
    } else if (dialog->width == EditorNumericInt8) {
        *dialog->target8 = (uint8_t)dialog->value;
    } else if (dialog->width == EditorNumericInt16) {
        *dialog->target16 = (int16_t)dialog->value;
    } else if (dialog->width == EditorNumericInt32) {
        *dialog->target32 = dialog->value;
    }

    if (dialog->width == EditorNumericInt16 &&
        ((*dialog->target16 < 0 && sign == 1) ||
         (*dialog->target16 > 0 && sign == -1))) {
        *dialog->target16 =
            (int16_t)(0u - (uint16_t)*dialog->target16);
    }
    if (dialog->width == EditorNumericInt32 &&
        ((*dialog->target32 < 0 && sign == 1) ||
         (*dialog->target32 > 0 && sign == -1))) {
        *dialog->target32 = (int32_t)(0u - (uint32_t)*dialog->target32);
    }

    if (dialog->mode == EditorNumericEmpireMap) {
        *dialog->empireMap =
            (int32_t)((uint32_t)*dialog->empireMap - 1u);
        if (*dialog->empireMap >= 0 &&
            *dialog->empireMap <= EmpireMapMax) {
            dialog->mapInfo->mapId = *dialog->empireMap;
            dialog->selectEmpireMap(dialog->userData, *dialog->empireMap);
            dialog->mapInfo->cameraX = EmpireMapCameraX;
            dialog->mapInfo->cameraY = EmpireMapCameraY;
        }
    } else if (dialog->mode == EditorNumericEmpireCity) {
        dialog->confirmEmpireCity(dialog->userData,
            (int32_t)((uint32_t)*dialog->empireCity - 1u));
    }

    if (dialog->completion != 0) {
        dialog->completion(dialog->completionData);
        dialog->completion = 0;
    }
    dialog->currentWindow = (uint8_t)dialog->returnWindow;
    dialog->redrawRequested = RedrawAll;
}

/* Complete C translation of Pharaoh.exe 0x00403770. */
void EditorNumericCancel(EditorNumericDialog *dialog)
{
    dialog->redrawRequested = RedrawAll;
    dialog->currentWindow = (uint8_t)dialog->returnWindow;
}
