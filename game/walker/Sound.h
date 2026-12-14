#pragma once

#include "walker/RecordQueries.h"
#include "runtime/CityView.h"
#include "runtime/DigitalSoundDevice.h"

typedef struct WalkerSoundContext {
    const WalkerQueryRecord *walkers;      /* 0x00BCD5F8 */
    const CityViewState *cityView;
    const CityProjectionLookup *projection;
    const CityMapBounds *mapBounds; /* 0x00BCA2E8 */
    const volatile int32_t *enabled;             /* 0x00F55B88 */
    const volatile uint8_t *effectsEnabled;     /* 0x00E38E63 */
    const volatile int32_t *fullscreen;          /* 0x00F53F78 */
    const volatile int32_t *fullscreenWidth;    /* 0x00F53F60 */
    const volatile int32_t *windowWidth;        /* 0x00F53F64 */
    const volatile int32_t *screenHeight;       /* 0x00E38D98 */
    const volatile int32_t *volume;              /* 0x00E38EC4 */
    const int32_t *sampleIds;                   /* 0x00F54120 */
    DigitalSoundRequest *request;         /* 0x00E92DA8 */
    DigitalSoundDeviceState *device;      /* 0x00E92BF8 */
    const DigitalSoundDeviceOperations *operations;
} WalkerSoundContext;

/* The x87 pan of 0x0053B4A0 and 0x0053ACF0: FILD width, FDIVR 128.0f
   (0x00570150), FILD x, FMUL, then __ftol with the ratio still live. */
int32_t WalkerSoundPanPosition(int32_t width,int32_t x);
/* Complete0053B4A0 and004B5210. Shared cells and real sound operations required. */
void WalkerSoundPlay(const WalkerSoundContext *context,
    int32_t walkerId,int32_t sound,int32_t variant);
void WalkerCombatSound(const WalkerSoundContext *context,
    int32_t walkerId);
