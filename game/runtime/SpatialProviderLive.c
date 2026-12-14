#include "runtime/SpatialProviderLive.h"
#include "runtime/FormatUnbounded.h"
#include "core/MemoryStrings.h"
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(DigitalSoundDeviceState,spatialDevice)==0x1e8 && offsetof(DigitalSoundDeviceState,spatialCacheEntries)==0x1f8 && offsetof(DigitalSoundDeviceState,soundDisabled)==0x200,"native sound state");
#endif
static void SetProviderKind(DigitalSoundDeviceState *s,int32_t kind) {
    /* Existing clean structure leaves native +164 unnamed (8th byte of opaque range). */
    uint8_t *p=s->opaque15cTo167+8;
    uint32_t k=(uint32_t)kind;
    p[0]=(uint8_t)k;p[1]=(uint8_t)(k>>8);p[2]=(uint8_t)(k>>16);p[3]=(uint8_t)(k>>24);
}
static int32_t ProviderKind(const DigitalSoundDeviceState *s) {
    const uint8_t *p=s->opaque15cTo167+8;
    return (int32_t)((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));
}
void DigitalSoundSelectSpatialProviderLive(DigitalSoundDeviceState *s,const SpatialProviderLive *c) {
    if(s->soundDisabled) return;
    uint32_t enumeration=0,provider,slots[5];
    const char *name;
    char formatted[5][100];
    for(int i=0;i<5;++i) slots[i]=c->incomingProviderSlots[i];
    while(c->enumerate(c->user,&enumeration,&provider,&name)) {
        for(int i=0;i<5;++i) if(StringFind(name,c->patterns[i])) {
            slots[i]=provider;
            FormatUnbounded(formatted[i],c->formats[i],name);
        }
    }
    SetProviderKind(s,5);
    for(int32_t i=0;i<5;++i) if(!c->open(c->user,slots[i])) {
        SetProviderKind(s,i);s->spatialDevice=slots[i];break;
    }
    if(ProviderKind(s)==5) return;
    int32_t attribute=c->incomingAttribute;
    c->attribute(c->user,s->spatialDevice,c->attributeName,&attribute);
    if(attribute!=-1) s->eaxSupported=1;
    if(!c->allocateSamples(c->user,s,5)) return;
    for(int32_t i=0;i<s->spatialSampleCount;++i) DigitalSoundSpatialSampleReset(s,i);
    for(int32_t i=0;i<s->spatialSampleCount;++i) {
        s->spatialCacheEntries[i].fileId=-1;
        s->spatialCacheEntries[i].lockedData=0;
        s->spatialCacheEntries[i].activeReferences=0;
    }
    if(s->eaxSupported) c->setEnvironment(c->user,s,1);
}
