#ifndef PHARAOH_SPATIAL_PROVIDER_LIVE_H
#define PHARAOH_SPATIAL_PROVIDER_LIVE_H
#include <stddef.h>
#include "pharaoh/runtime/digital_sound_device.h"
typedef struct PharaohSpatialProviderLive {
    void *user;
    /* Five original stack DWORDs at EBP-14..-4 are NOT initialized by EXE.
       A replay binding must capture them; do not silently substitute zeros. */
    const uint32_t *incoming_provider_slots;
    int32_t incoming_attribute;
    const char *const *patterns; /* 00604790,98,A0,AC,BC: EAX,A3D,Intel,hardware,software */
    const char *const *formats; /* 00604794,9C,A8,B8,C8: all "%s" */
    const char *attribute_name; /* 006047CC: EAX environment selection */
    int32_t (*enumerate)(void *,uint32_t *,uint32_t *,const char **); /* IAT 0056F280 */
    int32_t (*open)(void *,uint32_t); /* IAT 0056F284 */
    void (*attribute)(void *,uint32_t,const char *,int32_t *); /* IAT 0056F288 */
    int32_t (*allocate_samples)(void *,PharaohDigitalSoundDeviceState *,int32_t); /* 0055E14F */
    void (*set_environment)(void *,PharaohDigitalSoundDeviceState *,int32_t); /* 0055FEC8 */
} PharaohSpatialProviderLive;
void pharaoh_digital_sound_select_spatial_provider_live(PharaohDigitalSoundDeviceState *s,const PharaohSpatialProviderLive *c); /* 0055F697 */
#endif
