#pragma once

#include <stdint.h>

/* Statically linked QuickTime for Windows component glue.
   The native stubs load EAX with a component selector and jump through
   theQuickTimeDispatcher with the caller's stack arguments untouched; the
   host binding receives the selector and the address of those arguments. */
typedef void (*QuickTimeInitialize)(void);
typedef int32_t (*QuickTimeDispatch)(uint32_t selector, const void *arguments);

typedef struct QuickTimeGlue {
    void **module;                              /* 0x012663B8 HMODULE */
    QuickTimeInitialize *initialize;     /* 0x00604804, initially 0x00560360 */
    QuickTimeDispatch *dispatcher;       /* 0x00604808 theQuickTimeDispatcher */
    void **callComponent;                      /* 0x0060480C _CallComponent */
    void **callWithStorage;                   /* 0x00604810 _CallComponentFunctionWithStorage */
} QuickTimeGlue;

typedef struct QuickTimeSelectorRecord {
    uint8_t flags;
    uint8_t parameterSize;
    uint16_t selector;
    uint32_t value;
} QuickTimeSelectorRecord;

void QuicktimeBind(QuickTimeGlue *glue);                                  /* 0x00560360 */
void *QuicktimeLoadLibrary(void);                                               /* 0x005603F0 */
int32_t QuicktimeCall(QuickTimeGlue *glue, uint32_t selector,
    const void *arguments);
int32_t QuicktimeStub001d000a(QuickTimeGlue *glue, const void *arguments); /* 0x00560330 */
int32_t QuicktimeStub0002000c(QuickTimeGlue *glue, const void *arguments); /* 0x00560560 */
int32_t QuicktimeStub00020023(QuickTimeGlue *glue, const void *arguments); /* 0x00560580 */
int32_t QuicktimeStub000200dd(QuickTimeGlue *glue, const void *arguments); /* 0x005605A0 */
int32_t QuicktimeStub0002018b(QuickTimeGlue *glue, const void *arguments); /* 0x005605C0 */
int32_t QuicktimeStub00010000(QuickTimeGlue *glue, const void *arguments); /* 0x005605E0 */
int32_t QuicktimeCallSelectorRecord(QuickTimeGlue *glue,
    uint32_t component, uint32_t value);                                                   /* 0x005602F0 */
