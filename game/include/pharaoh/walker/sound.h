#ifndef PHARAOH_WALKER_SOUND_H
#define PHARAOH_WALKER_SOUND_H

#include "pharaoh/walker/record_queries.h"
#include "pharaoh/runtime/city_view.h"
#include "pharaoh/runtime/digital_sound_device.h"

typedef struct PharaohWalkerSoundContext {
    const PharaohWalkerQueryRecord *walkers;      /* 0x00BCD5F8 */
    const PharaohCityViewState *city_view;
    const PharaohCityProjectionLookup *projection;
    const PharaohCityMapBounds *map_bounds; /* 0x00BCA2E8 */
    const volatile int32_t *enabled;             /* 0x00F55B88 */
    const volatile uint8_t *effects_enabled;     /* 0x00E38E63 */
    const volatile int32_t *fullscreen;          /* 0x00F53F78 */
    const volatile int32_t *fullscreen_width;    /* 0x00F53F60 */
    const volatile int32_t *window_width;        /* 0x00F53F64 */
    const volatile int32_t *screen_height;       /* 0x00E38D98 */
    const volatile int32_t *volume;              /* 0x00E38EC4 */
    const int32_t *sample_ids;                   /* 0x00F54120 */
    PharaohDigitalSoundRequest *request;         /* 0x00E92DA8 */
    PharaohDigitalSoundDeviceState *device;      /* 0x00E92BF8 */
    const PharaohDigitalSoundDeviceOperations *operations;
} PharaohWalkerSoundContext;

/* The x87 pan of 0x0053B4A0 and 0x0053ACF0: FILD width, FDIVR 128.0f
   (0x00570150), FILD x, FMUL, then __ftol with the ratio still live. */
int32_t pharaoh_walker_sound_pan_position(int32_t width,int32_t x);
/* Complete0053B4A0 and004B5210. Shared cells and real sound operations required. */
void pharaoh_walker_sound_play(const PharaohWalkerSoundContext *context,
    int32_t walker_id,int32_t sound,int32_t variant);
void pharaoh_walker_combat_sound(const PharaohWalkerSoundContext *context,
    int32_t walker_id);

#endif
