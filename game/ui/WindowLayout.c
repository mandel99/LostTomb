#include "ui/WindowLayout.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <share.h>

void UiLayoutReadList(const UiLayoutIo *io,
    UiLayoutFile *file, int32_t count, UiLayoutNode **head)
{
    if ((io->flags(io->userData, file) & 0x20u) != 0) return;
    *head = NULL;
    while (count > 0) {
        UiLayoutNode *const node =
            io->allocate(io->userData, sizeof(*node));
        (void)io->readElements(io->userData, &node->relativeX, 4, 1, file);
        (void)io->readElements(io->userData, &node->relativeY, 4, 1, file);
        for (int32_t field = 0; field < 4; ++field) {
            (void)io->readElements(io->userData,
                &node->values08[field], 4, 1, file);
        }
        node->next = *head;
        if ((io->flags(io->userData, file) & 0x30u) == 0) {
            *head = node;
        } else {
            io->release(io->userData, node);
        }
        --count;
    }
}

void UiLayoutLoad(UiLayoutState *state,
    const UiLayoutIo *io)
{
    UiLayoutFile *const file =
        io->open(io->userData, "dialog.loc", "rb");
    if (file == NULL) return;
    int32_t count;
    for (int32_t index = 0; index < UiLayoutEntryCount; ++index) {
        UiLayoutEntry *const entry = &state->entries[index];
        (void)io->readElements(io->userData, &count, 4, 1, file);
        UiLayoutReadList(io, file, count, &entry->lists[1]);
        if (entry->lists[1] != NULL) entry->buttonsInitialized = 0;
        (void)io->readElements(io->userData, &count, 4, 1, file);
        UiLayoutReadList(io, file, count, &entry->lists[0]);
        (void)io->readElements(io->userData, &count, 4, 1, file);
        UiLayoutReadList(io, file, count, &entry->lists[2]);
        if ((io->flags(io->userData, file) & 0x30u) != 0) {
            /* Native discards these heads without freeing prior linked nodes. */
            entry->lists[1] = NULL;
            entry->lists[0] = NULL;
            entry->lists[2] = NULL;
            entry->buttonsInitialized = 1;
            break;
        }
    }
    io->close(io->userData, file);
}

void UiLayoutInitialize(const UiLayoutContext *context)
{
    UiLayoutState *const state = context->state;
    for (int32_t index = 0; index < UiLayoutEntryCount; ++index) {
        UiLayoutEntry *const entry = &state->entries[index];
        entry->lists[1] = NULL;
        entry->lists[2] = NULL;
        entry->lists[0] = NULL;
        entry->buttonsInitialized = 1;
    }
    state->initialized = 1;
    UiLayoutInitColumnWidths(context->text, state->columnWidths);
    UiLayoutInitLabelWidth(context->text, context->labelButtons,
        &state->labelColumns, &state->labelWidth);
    UiLayoutLoad(state, context->io);
}

static UiLayoutFile *StdioOpen(void *data,
    const char *path, const char *mode)
{
    (void)data;
    /* Native 00561A0A forwards sharing flag 0x40 (_SH_DENYNO). */
    return (UiLayoutFile *)_fsopen(path, mode, _SH_DENYNO);
}

static uint32_t StdioRead(void *data, void *out, uint32_t size,
    uint32_t count, UiLayoutFile *file)
{
    (void)data;
    return (uint32_t)fread(out, size, count, (FILE *)file);
}

static uint32_t StdioFlags(void *data, const UiLayoutFile *file)
{
    uint32_t flags = 0;
    (void)data;
    if (feof((FILE *)file) != 0) flags |= 0x10u;
    if (ferror((FILE *)file) != 0) flags |= 0x20u;
    return flags;
}

static void StdioClose(void *data, UiLayoutFile *file)
{ (void)data; (void)fclose((FILE *)file); }
static void *StdioAllocate(void *data, uint32_t bytes)
{ (void)data; return malloc(bytes); }
static void StdioRelease(void *data, void *allocation)
{ (void)data; free(allocation); }

void UiLayoutBindStdio(UiLayoutIo *io)
{
    *io = (UiLayoutIo){NULL, StdioOpen, StdioRead, StdioFlags,
        StdioClose, StdioAllocate, StdioRelease};
}
