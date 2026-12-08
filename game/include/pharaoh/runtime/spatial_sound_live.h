#ifndef PHARAOH_SPATIAL_SOUND_LIVE_H
#define PHARAOH_SPATIAL_SOUND_LIVE_H
#include "pharaoh/runtime/digital_sound_device.h"
#include "pharaoh/runtime/crt_heap_alloc.h"
#include "pharaoh/runtime/sound_file_table.h"
typedef struct PharaohSpatialSoundRequest {
    PharaohDigitalSoundRequest basic;
    uint32_t native_14, native_18, x, y, z;
} PharaohSpatialSoundRequest;
typedef struct PharaohSpatialSoundOps {
    const PharaohDigitalSoundDeviceOperations *base;
    PharaohCrtHeapAllocContext *heap;
    void *user;
    uint32_t (*allocate)(void *,uint32_t);
    void (*release)(void *,uint32_t);
    void (*close_stream)(void *,uint32_t);
    void (*close_provider)(void *,uint32_t);
    void (*shutdown)(void *);
    int32_t (*status)(void *,uint32_t);
    void (*set_file)(void *,uint32_t,uint32_t);
    void (*set_loop_count)(void *,uint32_t,uint32_t);
    void (*set_volume)(void *,uint32_t,uint32_t);
    void (*set_position)(void *,uint32_t,uint32_t,uint32_t,uint32_t);
    void (*start)(void *,uint32_t);
    /* Adapter to existing 0055FBD8 owner, binding its normalized arrays to this state. */
    /* Adapter to Batch04 0055FAF7 owner (same device state). */
    int32_t (*find_available)(void *,PharaohDigitalSoundDeviceState *);
    void (*refresh_cache_users)(void *,PharaohDigitalSoundDeviceState *);
} PharaohSpatialSoundOps;
PharaohDigitalSoundDeviceState *pharaoh_digital_sound_construct_live(PharaohDigitalSoundDeviceState *s,uint32_t *live_bytes,const uint32_t defaults[26][3],PharaohDigitalSoundDeviceState **current); /* 0x0055E38B */
int32_t pharaoh_spatial_sound_resize(PharaohDigitalSoundDeviceState *,int32_t,const PharaohSpatialSoundOps *);
int32_t pharaoh_digital_sound_shutdown_live(PharaohDigitalSoundDeviceState *,const PharaohSpatialSoundOps *);
int32_t pharaoh_spatial_sound_load_cache(PharaohDigitalSoundDeviceState *,const PharaohSpatialSoundRequest *,int32_t,const PharaohSpatialSoundOps *);
int32_t pharaoh_spatial_sound_play(PharaohDigitalSoundDeviceState *,const PharaohSpatialSoundRequest *,const PharaohSpatialSoundOps *);
#endif
