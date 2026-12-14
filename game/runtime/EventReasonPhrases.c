#include "runtime/EventReasonPhrases.h"

#include "core/MemoryFill.h"
#include "runtime/ModelText.h"
#include "runtime/SettingsIni.h"
#include "ui/RichText.h"

#include <stdio.h>

enum {
    ReasonErrorTextBytes = 0x6c,
    ReasonPromptTextBytes = 0x5c,
    ReasonMessageBoxYesNo = 4,
    ReasonMessageBoxNo = 7
};

/* Complete C translation of Pharaoh.exe 0x0044EFA0. */
uint8_t EventReasonPhrasesLoad(
    const EventReasonPhraseContext *c)
{
    const EventReasonPhraseOperations *const o = c->operations;
    const uint8_t *text;
    int32_t size;
    int32_t span;
    int32_t rows = 0;

    if (*c->spareScreen == NULL) {
        o->log(o->userData, c->noScreenText);
        return 0;
    }
    MemoryFillBytes((uint32_t *)(void *)*c->spareScreen,
        EventReasonTextBufferBytes, 0);
    if (o->loadFile(o->userData, c->filename, *c->spareScreen, 0) == 0) {
        o->log(o->userData, c->noFileText);
        return 0;
    }
    size = o->fileSize(o->userData, c->filename);
    text = *c->spareScreen;
    span = IniFindByte((const char *)text, '{', size);
    if (span != 0) {
        do {
            if (++rows > EventReasonPhraseRows) break;
            text += span;
            span = IniFindByte((const char *)text, '{', size);
        } while (span != 0);
    }
    if (rows != EventReasonPhraseRows) {
        char errorText[ReasonErrorTextBytes];
        char promptText[ReasonPromptTextBytes];
        (void)snprintf(errorText, sizeof errorText, c->rowCountFormat,
            EventReasonPhraseRows);
        (void)snprintf(promptText, sizeof promptText, c->promptFormat,
            errorText);
        if (o->messageBox(o->userData, *c->window, promptText,
                c->promptCaption, ReasonMessageBoxYesNo) ==
                ReasonMessageBoxNo) {
            o->log(o->userData, errorText);
            return 0;
        }
    }
    text = *c->spareScreen;
    for (int32_t row = 0; row < EventReasonPhraseRows; ++row) {
        text += IniFindByte((const char *)text, '{', size);
        for (int32_t column = 0; column < EventReasonPhraseColumns;
                ++column) {
            text += ModelTextSkipToNumber((const char *)text);
            c->table->value[row][column] =
                (uint8_t)ParseDecimalWithTail(text, c->decimalTail);
            text += IniFindByte((const char *)text, ',', size);
        }
    }
    o->log(o->userData, c->loadedText);
    return 1;
}
