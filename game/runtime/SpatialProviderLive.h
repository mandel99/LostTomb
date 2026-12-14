#pragma once
#include <stddef.h>
#include "runtime/DigitalSoundDevice.h"
typedef struct SpatialProviderLive {
    void *user;
    /* Five original stack DWORDs at EBP-14..-4 are NOT initialized by EXE.
       A replay binding must capture them; do not silently substitute zeros. */
    const uint32_t *incomingProviderSlots;
    int32_t incomingAttribute;
    const char *const *patterns; /* 0x00604790 0x00604798 0x006047A0 0x006047AC 0x006047BC: EAX,A3D,Intel,hardware,software */
    const char *const *formats; /* 0x00604794 0x0060479C 0x006047A8 0x006047B8 0x006047C8: all "%s" */
    const char *attributeName; /* 0x006047CC: EAX environment selection */
    int32_t (*enumerate)(void *,uint32_t *,uint32_t *,const char **); /* 0x0056F280 */
    int32_t (*open)(void *,uint32_t); /* 0x0056F284 */
    void (*attribute)(void *,uint32_t,const char *,int32_t *); /* 0x0056F288 */
    int32_t (*allocateSamples)(void *,DigitalSoundDeviceState *,int32_t); /* 0x0055E14F */
    void (*setEnvironment)(void *,DigitalSoundDeviceState *,int32_t); /* 0x0055FEC8 */
} SpatialProviderLive;
void DigitalSoundSelectSpatialProviderLive(DigitalSoundDeviceState *s,const SpatialProviderLive *c); /* 0x0055F697 */
