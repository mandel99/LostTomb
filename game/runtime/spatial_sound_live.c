#include "pharaoh/runtime/spatial_sound_live.h"
#include <stddef.h>
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(PharaohDigitalSoundDeviceState, sound_disabled)==0x200,"device layout");
_Static_assert(offsetof(PharaohDigitalSoundDeviceState, spatial_cache_entries)==0x1f8,"cache layout");
#endif
_Static_assert(sizeof(PharaohDigitalSoundSample)==40,"sample layout");
_Static_assert(sizeof(PharaohSpatialSoundRequest)==40,"request layout");
static void put32(uint8_t *p,uint32_t v) { for(unsigned j=0;j<4;j++) p[j]=(uint8_t)(v>>(j*8)); }
static uint32_t get32(const uint8_t *p) { return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24); }
/* 0055E38B. First three fields are the normalized sound-table prefix. */
PharaohDigitalSoundDeviceState *pharaoh_digital_sound_construct_live(PharaohDigitalSoundDeviceState *s,uint32_t *live_bytes,const uint32_t defaults[26][3],PharaohDigitalSoundDeviceState **current) {
    PharaohSoundFileTable table;
    pharaoh_sound_file_table_construct(&table,live_bytes);
    s->sound_files=(PharaohDigitalSoundFileEntry *)table.entries; s->sound_file_count=table.count; s->reserved_000=(uint32_t)table.capacity;
    s->sound_disabled=0; s->sample_handles=0; s->auxiliary_handles=0; s->samples=0; s->cache_entries=0;
    s->spatial_sample_handles=0; s->spatial_samples=0; s->spatial_cache_entries=0;
    s->sample_rate=0x5622; s->bits_per_sample_source=16; s->channels=2;
    for(unsigned i=0;i<0x28;i++) s->opaque_1b0_to_1d7[i]=255;
    s->stream_music_volume=100; s->sample_volume=100; s->stream_speech_volume=100; s->stream_city_volume=100;
    s->eax_supported=0; s->eax_environment=0;
    for(unsigned i=0;i<3;i++) s->stream_handles[i]=0;
    for(unsigned i=0;i<26;i++) for(unsigned j=0;j<3;j++) put32(s->opaque_00c_to_14b+i*12+j*4,defaults[i][j]);
    put32(s->opaque_00c_to_14b+0x13c,UINT32_MAX); put32(s->opaque_00c_to_14b+0x138,1);
    s->reverb_enabled=0; s->reverb_level=0x3f000000; s->reverb_reflect_time=0x3d75c28f; s->reverb_decay_time=0x3f000000;
    put32(s->opaque_15c_to_167+8,5); *current=s; return s;
}
static void release_spatial(PharaohDigitalSoundDeviceState *s,const PharaohSpatialSoundOps *o) {
    for(int32_t i=0;i<s->spatial_sample_count;i++) {
        o->release(o->user,s->spatial_sample_handles[i]);
        if(s->spatial_cache_entries[i].locked_data) {
            o->base->free_locked_memory(o->base->user_data,s->spatial_cache_entries[i].locked_data);
            s->spatial_cache_entries[i].locked_data=0;
        }
    }
}
/* 0055E14F */
int32_t pharaoh_spatial_sound_resize(PharaohDigitalSoundDeviceState *s,int32_t count,const PharaohSpatialSoundOps *o) {
    if(count<1) return 0;
    if(s->spatial_sample_handles) { pharaoh_digital_sound_stop_all(s,o->base); release_spatial(s,o); }
    if(s->spatial_sample_handles) { o->base->deallocate_bytes(o->base->user_data,s->spatial_sample_handles); s->spatial_sample_handles=0; }
    if(s->spatial_samples) { o->base->deallocate_bytes(o->base->user_data,s->spatial_samples); s->spatial_samples=0; }
    if(s->spatial_cache_entries) { o->base->deallocate_bytes(o->base->user_data,s->spatial_cache_entries); s->spatial_cache_entries=0; }
    s->spatial_sample_handles=o->base->allocate_bytes(o->base->user_data,(uint32_t)count*4); if(!s->spatial_sample_handles) return 0;
    s->spatial_samples=o->base->allocate_bytes(o->base->user_data,(uint32_t)count*40); if(!s->spatial_samples) return 0;
    s->spatial_cache_entries=o->base->allocate_bytes(o->base->user_data,(uint32_t)count*12); if(!s->spatial_cache_entries) return 0;
    s->spatial_sample_count=count;
    for(int32_t i=0;i<s->spatial_sample_count;i++) { uint32_t h=o->allocate(o->user,s->spatial_device); s->spatial_sample_handles[i]=h; if(!h) break; }
    return 1;
}
/* 0055E92B: spatial arrays are deliberately not freed here. */
int32_t pharaoh_digital_sound_shutdown_live(PharaohDigitalSoundDeviceState *s,const PharaohSpatialSoundOps *o) {
    if(s->sound_disabled) return 1;
    for(int32_t i=0;i<s->sample_count;i++) {
        pharaoh_digital_sound_sample_reset(s,i); o->base->release_sample_handle(o->base->user_data,s->sample_handles[i]);
        if(s->cache_entries[i].locked_data) { o->base->free_locked_memory(o->base->user_data,s->cache_entries[i].locked_data); s->cache_entries[i].locked_data=0; }
    }
    for(unsigned i=0;i<3;i++) if(s->stream_handles[i]) { o->close_stream(o->user,s->stream_handles[i]); s->stream_handles[i]=0; }
    if(get32(s->opaque_15c_to_167+8)!=5) { release_spatial(s,o); o->close_provider(o->user,s->spatial_device); }
    o->shutdown(o->user);
    if(s->cache_entries) { o->base->deallocate_bytes(o->base->user_data,s->cache_entries); s->cache_entries=0; }
    if(s->samples) { o->base->deallocate_bytes(o->base->user_data,s->samples); s->samples=0; }
    if(s->auxiliary_handles) { o->base->deallocate_bytes(o->base->user_data,s->auxiliary_handles); s->auxiliary_handles=0; }
    if(s->sample_handles) { o->base->deallocate_bytes(o->base->user_data,s->sample_handles); s->sample_handles=0; }
    return 1;
}
/* 0055FCA4 */
int32_t pharaoh_spatial_sound_load_cache(PharaohDigitalSoundDeviceState *s,const PharaohSpatialSoundRequest *r,int32_t channel,const PharaohSpatialSoundOps *o) {
    if(!s->sound_files[r->basic.file_id].name || !*s->sound_files[r->basic.file_id].name || s->sound_disabled) return -1;
    int32_t c=-1;
    for(int32_t i=0;i<s->spatial_sample_count;i++) if(!s->spatial_cache_entries[i].active_references) { c=i; break; }
    if(c==-1) return -1;
    if(s->spatial_cache_entries[c].locked_data) { o->base->free_locked_memory(o->base->user_data,s->spatial_cache_entries[c].locked_data); pharaoh_digital_sound_spatial_sample_reset(s,channel); }
    s->spatial_samples[channel].native_word_00=(uint32_t)r->basic.owner;
    s->spatial_samples[channel].native_word_04=(uint32_t)r->basic.file_id;
    s->spatial_samples[channel].native_word_08=(uint32_t)r->basic.volume;
    s->spatial_samples[channel].native_word_10=(uint32_t)r->basic.loop_count;
    s->spatial_samples[channel].native_word_1c=r->x; s->spatial_samples[channel].native_word_20=r->y; s->spatial_samples[channel].native_word_24=r->z;
    uint32_t data=o->base->file_read(o->base->user_data,s->sound_files[r->basic.file_id].name,0);
    s->spatial_cache_entries[c].locked_data=data;
    if(!data) return -1;
    s->spatial_cache_entries[c].file_id=r->basic.file_id;
    o->set_file(o->user,s->spatial_sample_handles[channel],s->spatial_cache_entries[c].locked_data); return c;
}
/* 0055FF20 */
int32_t pharaoh_spatial_sound_play(PharaohDigitalSoundDeviceState *s,const PharaohSpatialSoundRequest *r,const PharaohSpatialSoundOps *o) {
    if(s->sound_disabled || r->basic.file_id<0 || r->basic.file_id>=s->sound_file_count) return -1;
    for(int32_t i=0;i<s->spatial_sample_count;i++)
        if(o->status(o->user,s->spatial_sample_handles[i])==4 && s->spatial_samples[i].native_word_00==(uint32_t)r->basic.owner && s->spatial_samples[i].native_word_04==(uint32_t)r->basic.file_id) return -1;
    int32_t channel=(int8_t)o->find_available(o->user,s); if(channel==-1) return -1;
    o->refresh_cache_users(o->user,s);
    int32_t c=(int8_t)pharaoh_digital_sound_find_cached_spatial_sample(s,&r->basic);
    if(c==-1) { int32_t result=pharaoh_spatial_sound_load_cache(s,r,channel,o); if(result==-1) return -1; c=(int8_t)result; }
    else o->set_file(o->user,s->spatial_sample_handles[channel],s->spatial_cache_entries[c].locked_data);
    o->set_loop_count(o->user,s->spatial_sample_handles[channel],(uint32_t)r->basic.loop_count);
    o->set_volume(o->user,s->spatial_sample_handles[channel],(uint32_t)r->basic.volume);
    o->set_position(o->user,s->spatial_sample_handles[channel],r->x,r->y,r->z);
    s->spatial_samples[channel].native_word_18=(uint32_t)c;
    o->start(o->user,s->spatial_sample_handles[channel]); return channel;
}
