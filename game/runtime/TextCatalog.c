#include "runtime/TextLoading.h"

#include <windows.h>

void TextSelect(TextSelection *selection, int32_t group,
                         int32_t entry)
{
    const TextGroupIndex *groupIndex =
        &selection->catalog->primaryIndex[group];
    const uint8_t *text = (const uint8_t *)*selection->catalog->primaryText +
        groupIndex->textOffset;
    selection->current = (const char *)text;

    while (entry > 0) {
        if (text[0] == 0 && (text[-1] >= 32 || text[-1] == 0)) {
            --entry;
        }
        ++text;
        selection->current = (const char *)text;
    }

    while (*text < 32) {
        ++text;
        selection->current = (const char *)text;
    }
}

/* Complete C translation of Pharaoh.exe 0x004CC160. It traverses the same
 * catalog but stores the secondary native selection pointer. */
void TextSelectSecondary(
    TextSelection *selection, int32_t group, int32_t entry)
{
    const TextGroupIndex *groupIndex =
        &selection->catalog->primaryIndex[group];
    const uint8_t *text = (const uint8_t *)*selection->catalog->primaryText +
        groupIndex->textOffset;
    while (entry > 0) {
        if (text[0] == 0 && (text[-1] >= 32 || text[-1] == 0)) --entry;
        ++text;
    }
    while (*text < 32) ++text;
    selection->current = (const char *)text;
}

int32_t FileLoadRetryPrompt(TextSelection *selection)
{
    const char *previousText = selection->current;
    TextSelect(selection, TextErrorGroup,
        TextErrorCaptionEntry);
    const char *caption = selection->current;
    TextSelect(selection, TextErrorGroup,
        TextErrorBodyEntry);
    const char *body = selection->current;
    selection->current = previousText;

    return MessageBoxA(NULL, body, caption,
        TextErrorMessageBoxFlags);
}
