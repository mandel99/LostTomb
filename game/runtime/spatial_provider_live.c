#include "pharaoh/runtime/spatial_provider_live.h"
#include "pharaoh/runtime/format_unbounded.h"
#include "pharaoh/core/memory_strings.h"
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(PharaohDigitalSoundDeviceState,spatial_device)==0x1e8 && offsetof(PharaohDigitalSoundDeviceState,spatial_cache_entries)==0x1f8 && offsetof(PharaohDigitalSoundDeviceState,sound_disabled)==0x200,"native sound state");
#endif
static void set_provider_kind(PharaohDigitalSoundDeviceState *s,int32_t kind) {
    /* Existing clean structure leaves native +164 unnamed (8th byte of opaque range). */
    uint8_t *p=s->opaque_15c_to_167+8;
    uint32_t k=(uint32_t)kind;
    p[0]=(uint8_t)k;p[1]=(uint8_t)(k>>8);p[2]=(uint8_t)(k>>16);p[3]=(uint8_t)(k>>24);
}
static int32_t provider_kind(const PharaohDigitalSoundDeviceState *s) {
    const uint8_t *p=s->opaque_15c_to_167+8;
    return (int32_t)((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));
}
void pharaoh_digital_sound_select_spatial_provider_live(PharaohDigitalSoundDeviceState *s,const PharaohSpatialProviderLive *c) {
    if(s->sound_disabled) return;
    uint32_t enumeration=0,provider,slots[5];
    const char *name;
    char formatted[5][100];
    for(int i=0;i<5;++i) slots[i]=c->incoming_provider_slots[i];
    while(c->enumerate(c->user,&enumeration,&provider,&name)) {
        for(int i=0;i<5;++i) if(pharaoh_string_find(name,c->patterns[i])) {
            slots[i]=provider;
            pharaoh_format_unbounded(formatted[i],c->formats[i],name);
        }
    }
    set_provider_kind(s,5);
    for(int32_t i=0;i<5;++i) if(!c->open(c->user,slots[i])) {
        set_provider_kind(s,i);s->spatial_device=slots[i];break;
    }
    if(provider_kind(s)==5) return;
    int32_t attribute=c->incoming_attribute;
    c->attribute(c->user,s->spatial_device,c->attribute_name,&attribute);
    if(attribute!=-1) s->eax_supported=1;
    if(!c->allocate_samples(c->user,s,5)) return;
    for(int32_t i=0;i<s->spatial_sample_count;++i) pharaoh_digital_sound_spatial_sample_reset(s,i);
    for(int32_t i=0;i<s->spatial_sample_count;++i) {
        s->spatial_cache_entries[i].file_id=-1;
        s->spatial_cache_entries[i].locked_data=0;
        s->spatial_cache_entries[i].active_references=0;
    }
    if(s->eax_supported) c->set_environment(c->user,s,1);
}
