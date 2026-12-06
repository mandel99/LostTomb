#ifndef PHARAOH_AMBIENT_TILE_LIVE_H
#define PHARAOH_AMBIENT_TILE_LIVE_H
#include "pharaoh/runtime/digital_sound_device.h"
#include "pharaoh/core/crt_random.h"
#include "pharaoh/building/type_queries.h"
typedef struct PharaohAmbientTileLive {
    const int32_t *enabled,*fullscreen,*fullscreen_width,*window_width,*height,*volume;
    const uint8_t *ambient_enabled;
    const int16_t *building_ids;const uint32_t *terrain;
    const PharaohBuildingTypeRecord *buildings;
    const int32_t (*terrain_samples)[12],(*building_samples)[5];
    const int32_t (*temple_samples[3])[5]; /* native  F54990,F549E0,F549F4 */
    PharaohCrtRandom *random; /* 0x00604950 */
    PharaohDigitalSoundRequest *request;
    PharaohDigitalSoundDeviceState *device;const PharaohDigitalSoundDeviceOperations *operations;
    void *user;
    int32_t (*pixel_to_grid)(void *,int32_t,int32_t,int32_t);
    /* x87 FILD width; FDIVR float 128.0 (EXE 570150); FILD x; FMUL; FTOL.
       Host preserves original x87 precision/control state and exception behaviour. */
    int32_t (*pan_x87)(void *,int32_t,int32_t);
} PharaohAmbientTileLive;
void pharaoh_ambient_tile_play_live(const PharaohAmbientTileLive *); /* 0x0053ACF0 */
#endif
