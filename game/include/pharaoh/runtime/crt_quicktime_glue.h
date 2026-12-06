#ifndef PHARAOH_RUNTIME_CRT_QUICKTIME_GLUE_H
#define PHARAOH_RUNTIME_CRT_QUICKTIME_GLUE_H

#include <stdint.h>

/* Statically linked QuickTime for Windows component glue.
   The native stubs load EAX with a component selector and jump through
   theQuickTimeDispatcher with the caller's stack arguments untouched; the
   host binding receives the selector and the address of those arguments. */
typedef void (*PharaohQuickTimeInitialize)(void);
typedef int32_t (*PharaohQuickTimeDispatch)(uint32_t selector, const void *arguments);

typedef struct PharaohQuickTimeGlue {
    void **module;                              /* 0x012663B8 HMODULE */
    PharaohQuickTimeInitialize *initialize;     /* 0x00604804, initially 0x00560360 */
    PharaohQuickTimeDispatch *dispatcher;       /* 0x00604808 theQuickTimeDispatcher */
    void **call_component;                      /* 0x0060480C _CallComponent */
    void **call_with_storage;                   /* 0x00604810 _CallComponentFunctionWithStorage */
} PharaohQuickTimeGlue;

typedef struct PharaohQuickTimeSelectorRecord {
    uint8_t flags;
    uint8_t parameter_size;
    uint16_t selector;
    uint32_t value;
} PharaohQuickTimeSelectorRecord;

void pharaoh_quicktime_bind(PharaohQuickTimeGlue *glue);                                  /* 0x00560360 */
void *pharaoh_quicktime_load_library(void);                                               /* 0x005603F0 */
int32_t pharaoh_quicktime_call(PharaohQuickTimeGlue *glue, uint32_t selector,
    const void *arguments);
int32_t pharaoh_quicktime_stub_001d000a(PharaohQuickTimeGlue *glue, const void *arguments); /* 0x00560330 */
int32_t pharaoh_quicktime_stub_0002000c(PharaohQuickTimeGlue *glue, const void *arguments); /* 0x00560560 */
int32_t pharaoh_quicktime_stub_00020023(PharaohQuickTimeGlue *glue, const void *arguments); /* 0x00560580 */
int32_t pharaoh_quicktime_stub_000200dd(PharaohQuickTimeGlue *glue, const void *arguments); /* 0x005605A0 */
int32_t pharaoh_quicktime_stub_0002018b(PharaohQuickTimeGlue *glue, const void *arguments); /* 0x005605C0 */
int32_t pharaoh_quicktime_stub_00010000(PharaohQuickTimeGlue *glue, const void *arguments); /* 0x005605E0 */
int32_t pharaoh_quicktime_call_selector_record(PharaohQuickTimeGlue *glue,
    uint32_t component, uint32_t value);                                                   /* 0x005602F0 */

#endif
