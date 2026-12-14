#pragma once

#include "ui/WindowLayoutKey.h"

enum { UiLayoutEntryCount = 120 };
typedef struct UiLayoutFile UiLayoutFile;

/* Native FILE/allocator boundaries. readElements preserves unread bytes,
   and flags exposes native EOF=0x10/error=0x20. Providers must be real IO. */
typedef struct UiLayoutIo {
    void *userData;
    UiLayoutFile *(*open)(void *, const char *, const char *);
    uint32_t (*readElements)(void *, void *, uint32_t, uint32_t,
        UiLayoutFile *);
    uint32_t (*flags)(void *, const UiLayoutFile *);
    void (*close)(void *, UiLayoutFile *);
    void *(*allocate)(void *, uint32_t);
    void (*release)(void *, void *);
} UiLayoutIo;

typedef struct UiLayoutState {
    UiLayoutEntry entries[UiLayoutEntryCount];
    int32_t initialized;      /* 0x00E94D9C */
    int32_t columnWidths[6]; /* 0x00E945D0 */
    int32_t labelColumns;    /* 0x00E94DB0 */
    int32_t labelWidth;      /* 0x00E94DAC */
} UiLayoutState;

typedef struct UiLayoutContext {
    UiLayoutState *state;
    const UiLayoutTextContext *text;
    GenericButton *labelButtons; /* 30 logical records */
    const UiLayoutIo *io;
} UiLayoutContext;

/* Complete native algorithms 0x004D6900, 0x004D69B0 and 0x004D5D90.
   Native-valid streams initialize each count and allocations must succeed.
   Initial truncated count bytes have native stack-dependent behavior and
   are not promoted to invented API inputs. */
void UiLayoutReadList(const UiLayoutIo *io,
    UiLayoutFile *file, int32_t count, UiLayoutNode **head);
void UiLayoutLoad(UiLayoutState *state, const UiLayoutIo *io);
void UiLayoutInitialize(const UiLayoutContext *context);

/* Concrete host provider; this does not relabel the original CRT entries. */
void UiLayoutBindStdio(UiLayoutIo *);
