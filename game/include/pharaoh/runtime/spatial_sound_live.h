#ifndef PHARAOH_SPATIAL_SOUND_LIVE_H
#define PHARAOH_SPATIAL_SOUND_LIVE_H
#include "pharaoh/runtime/digital_sound_device.h"
#include "pharaoh/runtime/sound_file_table.h"
typedef struct PharaohSpatialSoundRequest {
    PharaohDigitalSoundRequest basic;
    uint32_t native_14, native_18, x, y, z;
} PharaohSpatialSoundRequest;
typedef struct PharaohSpatialSoundOps {
    const PharaohDigitalSoundDeviceOperations *base;
    void *user;
    uint32_t (*allocate)(void *,uint32_t); /* 0x0056F2EC */
    void (*release)(void *,uint32_t); /* 0x0056F2E8 */
    void (*close_stream)(void *,uint32_t); /* 0x0056F2D0 */
    void (*close_provider)(void *,uint32_t); /* 0x0056F2D4 */
    void (*shutdown)(void *); /* 0x0056F2D8 */
    int32_t (*status)(void *,uint32_t); /* 0x0056F27C */
    void (*set_file)(void *,uint32_t,uint32_t); /* 0x0056F274 */
    void (*set_loop_count)(void *,uint32_t,uint32_t); /* 0x0056F2AC */
    void (*set_volume)(void *,uint32_t,uint32_t); /* 0x0056F278 */
    void (*set_position)(void *,uint32_t,uint32_t,uint32_t,uint32_t); /* 0x0056F268 */
    void (*start)(void *,uint32_t); /* 0x0056F26C */
    /* Adapter to existing 0055FBD8 owner, binding its normalized arrays to this state. */
    /* Adapter to Batch04 0055FAF7 owner (same device state). */
    int32_t (*find_available)(void *,PharaohDigitalSoundDeviceState *); /* 0x0055FAF7 */
    void (*refresh_cache_users)(void *,PharaohDigitalSoundDeviceState *); /* 0x0055FBD8 */
} PharaohSpatialSoundOps;
PharaohDigitalSoundDeviceState *pharaoh_digital_sound_construct_live(PharaohDigitalSoundDeviceState *s,uint32_t *live_bytes,const uint32_t defaults[26][3],PharaohDigitalSoundDeviceState **current); /* 0x0055E38B */
int32_t pharaoh_spatial_sound_resize(PharaohDigitalSoundDeviceState *s,int32_t count,const PharaohSpatialSoundOps *o); /* 0x0055E14F */
int32_t pharaoh_digital_sound_shutdown_live(PharaohDigitalSoundDeviceState *s,const PharaohSpatialSoundOps *o); /* 0x0055E92B */
int32_t pharaoh_spatial_sound_load_cache(PharaohDigitalSoundDeviceState *s,const PharaohSpatialSoundRequest *r,int32_t channel,const PharaohSpatialSoundOps *o); /* 0x0055FCA4 */
int32_t pharaoh_spatial_sound_play(PharaohDigitalSoundDeviceState *s,const PharaohSpatialSoundRequest *r,const PharaohSpatialSoundOps *o); /* 0x0055FF20 */
#endif
