#include "runtime/ModelText.h"

#include "core/MemoryFill.h"
#include "runtime/SettingsIni.h"
#include "ui/RichText.h"

#include <stdio.h>

enum { NativeNumberScanLimit = 999 };

uint32_t ModelTextSkipToNumber(const char *text)
{
    uint32_t offset;
    for (offset = 0; offset < NativeNumberScanLimit; ++offset) {
        const uint8_t value = (uint8_t)text[offset];
        if ((value >= (uint8_t)'0' && value <= (uint8_t)'9') ||
            value == (uint8_t)'-') {
            return offset;
        }
    }
    return NativeNumberScanLimit;
}

enum {
    ModelSearchLimit = 299,
    ModelErrorTextBytes = 0x6c,
    ModelPromptTextBytes = 0x5c,
    ModelMessageBoxYesNo = 4,
    ModelMessageBoxNo = 7
};

int32_t ModelTextOpen(const ModelTextLoad *t,
    const char *filename, const char *noScreenText, const char *noFileText)
{
    const ModelTextOperations *const o = t->operations;
    if (*t->spareScreen == NULL) {
        o->log(o->userData, noScreenText);
        return 0;
    }
    MemoryFillBytes((uint32_t *)(void *)*t->spareScreen,
        ModelTextScratchBytes, 0);
    if (o->loadFile(o->userData, filename, *t->spareScreen, 0) == 0) {
        o->log(o->userData, noFileText);
        return 0;
    }
    return 1;
}

int32_t ModelTextCountRows(const uint8_t *text, int32_t size)
{
    int32_t rows = 0;
    int32_t remaining = ModelSearchLimit;
    do {
        const int32_t span =
            IniFindByte((const char *)text, '{', size);
        if (span == 0) break;
        ++rows;
        text += span;
    } while (--remaining > 0);
    return rows;
}

int32_t ModelTextConfirmRows(const ModelTextLoad *t,
    int32_t rows, int32_t expected, const char *format, const char *caption)
{
    const ModelTextOperations *const o = t->operations;
    char errorText[ModelErrorTextBytes];
    char promptText[ModelPromptTextBytes];
    if (rows == expected) return 1;
    (void)snprintf(errorText, sizeof errorText, format, rows + 1, expected);
    (void)snprintf(promptText, sizeof promptText, t->promptFormat,
        errorText);
    if (o->messageBox(o->userData, *t->window, promptText, caption,
            ModelMessageBoxYesNo) == ModelMessageBoxNo) {
        o->log(o->userData, errorText);
        return 0;
    }
    return 1;
}

const uint8_t *ModelTextParseRows(const ModelTextLoad *t,
    const uint8_t *text, int32_t size, int32_t *values, int32_t rows,
    int32_t columns)
{
    int32_t remaining = ModelSearchLimit;
    for (int32_t row = 0; row < rows; ++row) {
        text += IniFindByte((const char *)text, '{', size);
        for (int32_t column = 0; column < columns; ++column) {
            text += ModelTextSkipToNumber((const char *)text);
            *values++ = ParseDecimalWithTail(text, t->decimalTail);
            text += IniFindByte((const char *)text, ',', size);
        }
        if (--remaining <= 0) break;
    }
    return text;
}
