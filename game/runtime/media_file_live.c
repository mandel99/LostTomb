#include "pharaoh/runtime/media_file_live.h"
#include "pharaoh/runtime/exit_and_format_wrappers.h"
#include "pharaoh/runtime/format_unbounded.h"
#include "pharaoh/core/memory_strings.h"
static void put16(uint8_t *p,uint16_t v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }
static void put32(uint8_t *p,uint32_t v) { put16(p,(uint16_t)v); put16(p+2,(uint16_t)(v>>16)); }
int32_t pharaoh_screenshot_write_bitmap(const PharaohScreenshotLive *c,const char *path)
{
    *c->buffer=0;
    *c->buffer=pharaoh_crt_malloc(c->heap,3100000u);
    if(!*c->buffer) return 0;
    uint8_t header[14]={0},dib[40]={0};
    pharaoh_memory_copy_forward(c->signature,header,2);
    uint32_t width=(uint32_t)*c->width,height=(uint32_t)*c->height,bytes=width*height*3u;
    put32(header+2,bytes+54u); put32(header+10,54u);
    put32(dib,40); put32(dib+4,width); put32(dib+8,height);
    put16(dib+12,1); put16(dib+14,24); put32(dib+20,bytes);
    int32_t fd=(int32_t)pharaoh_crt_open_default_sharing(c->open_shared,path,0x8301,0x180);
    if(fd!=-1) {
        pharaoh_memory_copy_forward(header,*c->buffer,14);
        pharaoh_memory_copy_forward(dib,*c->buffer+14,40);
        int32_t w=*c->width,h=*c->height;
        const uint16_t *end=*c->pixels+(int32_t)((uint32_t)w*(uint32_t)h);
        uint8_t *out=*c->buffer+54;
        for(int32_t y=0;y<h;++y) {
            if(w>0) {
                const uint16_t *src=end-w;
                for(int32_t x=0;x<w;++x) {
                    uint16_t v=*src++;
                    *out++=(uint8_t)(v<<3); *out++=(uint8_t)((v>>3)&0xfcu); *out++=(uint8_t)((v>>8)&0xf8u);
                    w=*c->width;
                }
                h=*c->height;
            }
            end-=w;
        }
        c->write_bytes((uint32_t)fd,*c->buffer,((uint32_t)w*(uint32_t)h+18u)*3u);
        pharaoh_crt_close_descriptor(c->lowio,(uint32_t)fd);
    }
    /* Native leaves the freed pointer in its global cell, even on open failure. */
    if(*c->buffer) pharaoh_crt_heap_free(c->heap->heap,*c->buffer);
    return 1;
}
int32_t pharaoh_mission_speech_play(const PharaohMissionSpeechLive *c,const char *name)
{
    if(!*c->enabled||!*c->speech_enabled) return 0;
    char local[300];
    pharaoh_string_copy(local,c->prefix); pharaoh_string_append(local,name);
    pharaoh_string_copy(c->path,local);
    PharaohLegacyStream *f=pharaoh_crt_stream_open(c->open,local,c->mode);
    if(!f) {
        pharaoh_format_unbounded(c->path,c->fallback_format,(int)*c->drive,local);
        f=pharaoh_crt_stream_open(c->open,c->path,c->mode);
        if(!f) return -1;
    }
    c->close(f);
    pharaoh_digital_sound_stream_set_volume(c->sound,1,*c->volume,c->ops);
    pharaoh_digital_sound_set_speech_volume(c->sound,*c->volume,c->ops);
    return pharaoh_digital_sound_stream_play(c->sound,c->path,1,1,c->ops);
}
