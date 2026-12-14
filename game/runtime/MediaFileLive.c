#include "runtime/MediaFileLive.h"
#include "runtime/ExitAndFormatWrappers.h"
#include "runtime/FormatUnbounded.h"
#include "core/MemoryStrings.h"
static void Put16(uint8_t *p,uint16_t v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }
static void Put32(uint8_t *p,uint32_t v) { Put16(p,(uint16_t)v); Put16(p+2,(uint16_t)(v>>16)); }
int32_t ScreenshotWriteBitmap(const ScreenshotLive *c,const char *path)
{
    *c->buffer=0;
    *c->buffer=CrtMalloc(c->heap,3100000u);
    if(!*c->buffer) return 0;
    uint8_t header[14]={0},dib[40]={0};
    MemoryCopyForward(c->signature,header,2);
    uint32_t width=(uint32_t)*c->width,height=(uint32_t)*c->height,bytes=width*height*3u;
    Put32(header+2,bytes+54u); Put32(header+10,54u);
    Put32(dib,40); Put32(dib+4,width); Put32(dib+8,height);
    Put16(dib+12,1); Put16(dib+14,24); Put32(dib+20,bytes);
    int32_t fd=(int32_t)CrtOpenDefaultSharing(c->openShared,path,0x8301,0x180);
    if(fd!=-1) {
        MemoryCopyForward(header,*c->buffer,14);
        MemoryCopyForward(dib,*c->buffer+14,40);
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
        c->writeBytes((uint32_t)fd,*c->buffer,((uint32_t)w*(uint32_t)h+18u)*3u);
        CrtCloseDescriptor(c->lowio,(uint32_t)fd);
    }
    /* Native leaves the freed pointer in its global cell, even on open failure. */
    if(*c->buffer) CrtHeapFree(c->heap->heap,*c->buffer);
    return 1;
}
int32_t MissionSpeechPlay(const MissionSpeechLive *c,const char *name)
{
    if(!*c->enabled||!*c->speechEnabled) return 0;
    char local[300];
    StringCopy(local,c->prefix); StringAppend(local,name);
    StringCopy(c->path,local);
    LegacyStream *f=CrtStreamOpen(c->open,local,c->mode);
    if(!f) {
        FormatUnbounded(c->path,c->fallbackFormat,(int)*c->drive,local);
        f=CrtStreamOpen(c->open,c->path,c->mode);
        if(!f) return -1;
    }
    c->close(f);
    DigitalSoundStreamSetVolume(c->sound,1,*c->volume,c->ops);
    DigitalSoundSetSpeechVolume(c->sound,*c->volume,c->ops);
    return DigitalSoundStreamPlay(c->sound,c->path,1,1,c->ops);
}
