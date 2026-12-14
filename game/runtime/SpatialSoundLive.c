#include "runtime/SpatialSoundLive.h"
#include <stddef.h>
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(DigitalSoundDeviceState, soundDisabled)==0x200,"device layout");
_Static_assert(offsetof(DigitalSoundDeviceState, spatialCacheEntries)==0x1f8,"cache layout");
#endif
_Static_assert(sizeof(DigitalSoundSample)==40,"sample layout");
_Static_assert(sizeof(SpatialSoundRequest)==40,"request layout");
static void Put32(uint8_t *p,uint32_t v) { for(unsigned j=0;j<4;j++) p[j]=(uint8_t)(v>>(j*8)); }
static uint32_t Get32(const uint8_t *p) { return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24); }
/* 0055E38B. First three fields are the normalized sound-table prefix. */
DigitalSoundDeviceState *DigitalSoundConstructLive(DigitalSoundDeviceState *s,uint32_t *liveBytes,const uint32_t defaults[26][3],DigitalSoundDeviceState **current) {
    SoundFileTable table;
    SoundFileTableConstruct(&table,liveBytes);
    s->soundFiles=(DigitalSoundFileEntry *)table.entries; s->soundFileCount=table.count; s->reserved000=(uint32_t)table.capacity;
    s->soundDisabled=0; s->sampleHandles=0; s->auxiliaryHandles=0; s->samples=0; s->cacheEntries=0;
    s->spatialSampleHandles=0; s->spatialSamples=0; s->spatialCacheEntries=0;
    s->sampleRate=0x5622; s->bitsPerSampleSource=16; s->channels=2;
    for(unsigned i=0;i<0x28;i++) s->opaque1b0To1d7[i]=255;
    s->streamMusicVolume=100; s->sampleVolume=100; s->streamSpeechVolume=100; s->streamCityVolume=100;
    s->eaxSupported=0; s->eaxEnvironment=0;
    for(unsigned i=0;i<3;i++) s->streamHandles[i]=0;
    for(unsigned i=0;i<26;i++) for(unsigned j=0;j<3;j++) s->soundDefaults[i][j]=defaults[i][j];
    s->constructedMarker=UINT32_MAX; s->constructedFlag=1;
    s->reverbEnabled=0; s->reverbLevel=0x3f000000; s->reverbReflectTime=0x3d75c28f; s->reverbDecayTime=0x3f000000;
    Put32(s->opaque15cTo167+8,5); *current=s; return s;
}
static void ReleaseSpatial(DigitalSoundDeviceState *s,const SpatialSoundOps *o) {
    for(int32_t i=0;i<s->spatialSampleCount;i++) {
        o->release(o->user,s->spatialSampleHandles[i]);
        if(s->spatialCacheEntries[i].lockedData) {
            o->base->freeLockedMemory(o->base->userData,s->spatialCacheEntries[i].lockedData);
            s->spatialCacheEntries[i].lockedData=0;
        }
    }
}
/* 0055E14F */
int32_t SpatialSoundResize(DigitalSoundDeviceState *s,int32_t count,const SpatialSoundOps *o) {
    if(count<1) return 0;
    if(s->spatialSampleHandles) { DigitalSoundStopAll(s,o->base); ReleaseSpatial(s,o); }
    if(s->spatialSampleHandles) { o->base->deallocateBytes(o->base->userData,s->spatialSampleHandles); s->spatialSampleHandles=0; }
    if(s->spatialSamples) { o->base->deallocateBytes(o->base->userData,s->spatialSamples); s->spatialSamples=0; }
    if(s->spatialCacheEntries) { o->base->deallocateBytes(o->base->userData,s->spatialCacheEntries); s->spatialCacheEntries=0; }
    s->spatialSampleHandles=o->base->allocateBytes(o->base->userData,(uint32_t)count*4); if(!s->spatialSampleHandles) return 0;
    s->spatialSamples=o->base->allocateBytes(o->base->userData,(uint32_t)count*40); if(!s->spatialSamples) return 0;
    s->spatialCacheEntries=o->base->allocateBytes(o->base->userData,(uint32_t)count*12); if(!s->spatialCacheEntries) return 0;
    s->spatialSampleCount=count;
    for(int32_t i=0;i<s->spatialSampleCount;i++) { uint32_t h=o->allocate(o->user,s->spatialDevice); s->spatialSampleHandles[i]=h; if(!h) break; }
    return 1;
}
/* 0055E92B: spatial arrays are deliberately not freed here. */
int32_t DigitalSoundShutdownLive(DigitalSoundDeviceState *s,const SpatialSoundOps *o) {
    if(s->soundDisabled) return 1;
    for(int32_t i=0;i<s->sampleCount;i++) {
        DigitalSoundSampleReset(s,i); o->base->releaseSampleHandle(o->base->userData,s->sampleHandles[i]);
        if(s->cacheEntries[i].lockedData) { o->base->freeLockedMemory(o->base->userData,s->cacheEntries[i].lockedData); s->cacheEntries[i].lockedData=0; }
    }
    for(unsigned i=0;i<3;i++) if(s->streamHandles[i]) { o->closeStream(o->user,s->streamHandles[i]); s->streamHandles[i]=0; }
    if(Get32(s->opaque15cTo167+8)!=5) { ReleaseSpatial(s,o); o->closeProvider(o->user,s->spatialDevice); }
    o->shutdown(o->user);
    if(s->cacheEntries) { o->base->deallocateBytes(o->base->userData,s->cacheEntries); s->cacheEntries=0; }
    if(s->samples) { o->base->deallocateBytes(o->base->userData,s->samples); s->samples=0; }
    if(s->auxiliaryHandles) { o->base->deallocateBytes(o->base->userData,s->auxiliaryHandles); s->auxiliaryHandles=0; }
    if(s->sampleHandles) { o->base->deallocateBytes(o->base->userData,s->sampleHandles); s->sampleHandles=0; }
    return 1;
}
/* 0055FCA4 */
int32_t SpatialSoundLoadCache(DigitalSoundDeviceState *s,const SpatialSoundRequest *r,int32_t channel,const SpatialSoundOps *o) {
    if(!s->soundFiles[r->basic.fileId].name || !*s->soundFiles[r->basic.fileId].name || s->soundDisabled) return -1;
    int32_t c=-1;
    for(int32_t i=0;i<s->spatialSampleCount;i++) if(!s->spatialCacheEntries[i].activeReferences) { c=i; break; }
    if(c==-1) return -1;
    if(s->spatialCacheEntries[c].lockedData) { o->base->freeLockedMemory(o->base->userData,s->spatialCacheEntries[c].lockedData); DigitalSoundSpatialSampleReset(s,channel); }
    s->spatialSamples[channel].nativeWord00=(uint32_t)r->basic.owner;
    s->spatialSamples[channel].nativeWord04=(uint32_t)r->basic.fileId;
    s->spatialSamples[channel].nativeWord08=(uint32_t)r->basic.volume;
    s->spatialSamples[channel].nativeWord10=(uint32_t)r->basic.loopCount;
    s->spatialSamples[channel].nativeWord1c=r->x; s->spatialSamples[channel].nativeWord20=r->y; s->spatialSamples[channel].nativeWord24=r->z;
    uint32_t data=o->base->fileRead(o->base->userData,s->soundFiles[r->basic.fileId].name,0);
    s->spatialCacheEntries[c].lockedData=data;
    if(!data) return -1;
    s->spatialCacheEntries[c].fileId=r->basic.fileId;
    o->setFile(o->user,s->spatialSampleHandles[channel],s->spatialCacheEntries[c].lockedData); return c;
}
/* 0055FF20 */
int32_t SpatialSoundPlay(DigitalSoundDeviceState *s,const SpatialSoundRequest *r,const SpatialSoundOps *o) {
    if(s->soundDisabled || r->basic.fileId<0 || r->basic.fileId>=s->soundFileCount) return -1;
    for(int32_t i=0;i<s->spatialSampleCount;i++)
        if(o->status(o->user,s->spatialSampleHandles[i])==4 && s->spatialSamples[i].nativeWord00==(uint32_t)r->basic.owner && s->spatialSamples[i].nativeWord04==(uint32_t)r->basic.fileId) return -1;
    int32_t channel=(int8_t)o->findAvailable(o->user,s); if(channel==-1) return -1;
    o->refreshCacheUsers(o->user,s);
    int32_t c=(int8_t)DigitalSoundFindCachedSpatialSample(s,&r->basic);
    if(c==-1) { int32_t result=SpatialSoundLoadCache(s,r,channel,o); if(result==-1) return -1; c=(int8_t)result; }
    else o->setFile(o->user,s->spatialSampleHandles[channel],s->spatialCacheEntries[c].lockedData);
    o->setLoopCount(o->user,s->spatialSampleHandles[channel],(uint32_t)r->basic.loopCount);
    o->setVolume(o->user,s->spatialSampleHandles[channel],(uint32_t)r->basic.volume);
    o->setPosition(o->user,s->spatialSampleHandles[channel],r->x,r->y,r->z);
    s->spatialSamples[channel].nativeWord18=(uint32_t)c;
    o->start(o->user,s->spatialSampleHandles[channel]); return channel;
}
