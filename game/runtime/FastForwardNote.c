#include "runtime/FastForwardNote.h"

enum {
    FastForwardNotePanelX = 0x80,
    FastForwardNotePanelY = 0xa0,
    FastForwardNotePanelWidthBlocks = 0x18,
    FastForwardNotePanelHeightBlocks = 7,
    FastForwardNoteTextGroup = 0x0b,
    FastForwardNoteFirstEntry = 5,
    FastForwardNoteSecondEntry = 6,
    FastForwardNoteTextX = 0x80,
    FastForwardNoteFirstTextY = 0xbc,
    FastForwardNoteSecondTextY = 0xdc,
    FastForwardNoteTextWidth = 0x180,
    FastForwardNoteTextFlags = 0
};

void FastForwardNoteDraw(
    const FastForwardNoteContext *context)
{
    const FastForwardNoteOperations *const operations =
        context->operations;

    operations->drawPanel(operations->userData,
        context->uiOriginX + FastForwardNotePanelX,
        context->uiOriginY + FastForwardNotePanelY,
        FastForwardNotePanelWidthBlocks,
        FastForwardNotePanelHeightBlocks);
    operations->drawWrappedLocalizedText(operations->userData,
        FastForwardNoteTextGroup, FastForwardNoteFirstEntry,
        context->uiOriginX + FastForwardNoteTextX,
        context->uiOriginY + FastForwardNoteFirstTextY,
        FastForwardNoteTextWidth, context->firstLineFontId,
        FastForwardNoteTextFlags);
    operations->drawWrappedLocalizedText(operations->userData,
        FastForwardNoteTextGroup, FastForwardNoteSecondEntry,
        context->uiOriginX + FastForwardNoteTextX,
        context->uiOriginY + FastForwardNoteSecondTextY,
        FastForwardNoteTextWidth, context->secondLineFontId,
        FastForwardNoteTextFlags);
}
