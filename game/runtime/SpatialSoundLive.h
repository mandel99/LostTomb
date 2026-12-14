#pragma once
#include "runtime/DigitalSoundDevice.h"
#include "runtime/SoundFileTable.h"
typedef struct SpatialSoundRequest {
    DigitalSoundRequest basic;
    uint32_t native14, native18, x, y, z;
} SpatialSoundRequest;
typedef struct SpatialSoundOps {
    const DigitalSoundDeviceOperations *base;
    void *user;
    uint32_t (*allocate)(void *,uint32_t); /* 0x0056F2EC */
    void (*release)(void *,uint32_t); /* 0x0056F2E8 */
    void (*closeStream)(void *,uint32_t); /* 0x0056F2D0 */
    void (*closeProvider)(void *,uint32_t); /* 0x0056F2D4 */
    void (*shutdown)(void *); /* 0x0056F2D8 */
    int32_t (*status)(void *,uint32_t); /* 0x0056F27C */
    void (*setFile)(void *,uint32_t,uint32_t); /* 0x0056F274 */
    void (*setLoopCount)(void *,uint32_t,uint32_t); /* 0x0056F2AC */
    void (*setVolume)(void *,uint32_t,uint32_t); /* 0x0056F278 */
    void (*setPosition)(void *,uint32_t,uint32_t,uint32_t,uint32_t); /* 0x0056F268 */
    void (*start)(void *,uint32_t); /* 0x0056F26C */
    /* Adapter to existing 0055FBD8 owner, binding its normalized arrays to this state. */
    /* Adapter to Batch04 0055FAF7 owner (same device state). */
    int32_t (*findAvailable)(void *,DigitalSoundDeviceState *); /* 0x0055FAF7 */
    void (*refreshCacheUsers)(void *,DigitalSoundDeviceState *); /* 0x0055FBD8 */
} SpatialSoundOps;
DigitalSoundDeviceState *DigitalSoundConstructLive(DigitalSoundDeviceState *s,uint32_t *liveBytes,const uint32_t defaults[26][3],DigitalSoundDeviceState **current); /* 0x0055E38B */
int32_t SpatialSoundResize(DigitalSoundDeviceState *s,int32_t count,const SpatialSoundOps *o); /* 0x0055E14F */
int32_t DigitalSoundShutdownLive(DigitalSoundDeviceState *s,const SpatialSoundOps *o); /* 0x0055E92B */
int32_t SpatialSoundLoadCache(DigitalSoundDeviceState *s,const SpatialSoundRequest *r,int32_t channel,const SpatialSoundOps *o); /* 0x0055FCA4 */
int32_t SpatialSoundPlay(DigitalSoundDeviceState *s,const SpatialSoundRequest *r,const SpatialSoundOps *o); /* 0x0055FF20 */
