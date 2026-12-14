#include "runtime/LowioWriteLive.h"
#include "core/MemoryStrings.h"
#include <stddef.h>
static CrtLowioRecord *Record(CrtLowioState *s,uint32_t fd){return &s->blocks[fd>>5][fd&31u];}
int32_t CrtWriteDescriptorLive(const LowioWriteLive *c,uint32_t fd,const uint8_t *p,uint32_t count){
    CrtLowioState *s=c->lowio;
    if(fd>=s->capacity||!(Record(s,fd)->flags&1u)){*s->dosError=0;*s->errorNumber=9;return -1;}
    if(!count)return 0;
    if(Record(s,fd)->flags&0x20u)CrtSeekDescriptor(s,fd,0,2);
    uint32_t written=0,extra=0,error=0,done;
    if(Record(s,fd)->flags&0x80u){
        uint32_t consumed=0;uint8_t buf[1025];
        do{
            uint32_t n=0;
            while(consumed<count&&n<1024u){uint8_t b=p[consumed++];if(b==10){++extra;buf[n++]=13;}buf[n++]=b;}
            if(!c->writeFile(Record(s,fd)->handle,buf,n,&done)){error=c->lastError();break;}
            written+=done;
            if((int32_t)done<(int32_t)n)break;
        }while(consumed<count);
    }else{
        if(c->writeFile(Record(s,fd)->handle,p,count,&done))written=done;else error=c->lastError();
    }
    if(written)return (int32_t)(written-extra);
    if(error){if(error==5){*s->errorNumber=9;*s->dosError=5;}else CrtErrorFromWin32(c->errors,error);return -1;}
    if((Record(s,fd)->flags&0x40u)&&p[0]==0x1a)return 0;
    *s->errorNumber=0x1c;*s->dosError=0;return -1;
}
uint32_t CrtFlushPutByteLive(const LowioWriteLive *c,uint32_t value,CrtFileLeaf *f){
    uint32_t flags=f->flags,fd=f->descriptor;
    if(!(flags&0x82u)||(flags&0x40u)){f->flags=flags|0x20u;return UINT32_MAX;}
    if(flags&1u){f->count=0;if(!(flags&0x10u)){f->flags=flags|0x20u;return UINT32_MAX;}f->current=f->base;f->flags=flags&~1u;}
    flags=f->flags;f->count=0;f->flags=(flags&~0x10u)|2u;
    if(!(flags&0x10cu)&&((f!=c->stdoutStream&&f!=c->stderrStream)||!CrtMultibyteBlockFlag(c->modes,fd)))c->allocateBuffer(f);
    int32_t expected,actual=0;uint8_t ch=(uint8_t)value;
    if(!(f->flags&0x108u)){expected=1;actual=CrtWriteDescriptorLive(c,fd,&ch,1);}
    else{
        uint8_t *base=f->base;
        expected=(int32_t)((uintptr_t)f->current-(uintptr_t)base);f->current=base+1;f->count=(int32_t)((uint32_t)f->bufferSize-1u);
        if(expected>0)actual=CrtWriteDescriptorLive(c,fd,base,(uint32_t)expected);
        else if((fd==UINT32_MAX?c->invalidRecord:Record(c->lowio,fd))->flags&0x20u)CrtSeekDescriptor(c->lowio,fd,0,2);
        *f->base=ch;
    }
    if(actual==expected)return value&255u;
    f->flags|=0x20u;return UINT32_MAX;
}
int32_t CrtResizeFileLive(const LowioWriteLive *c,uint32_t fd,int32_t length){
    CrtLowioState *s=c->lowio;
    if(fd>=s->capacity||!(Record(s,fd)->flags&1u)){*s->errorNumber=9;return -1;}
    uint32_t old=CrtSeekDescriptor(s,fd,0,1);if(old==UINT32_MAX)return -1;
    uint32_t end=CrtSeekDescriptor(s,fd,0,2);if(end==UINT32_MAX)return -1;
    int32_t diff=(int32_t)((uint32_t)length-end),result=0;
    if(diff>0){uint8_t zero[4096];MemorySet(zero,0,sizeof(zero));int32_t mode=CrtMultibyteSetMode(c->modes,fd,0x8000);
        do{int32_t n=CrtWriteDescriptorLive(c,fd,zero,(uint32_t)(diff<4096?diff:4096));if(n==-1){if(*s->dosError==5)*s->errorNumber=13;result=-1;break;}diff=(int32_t)((uint32_t)diff-(uint32_t)n);}while(diff>0);
        CrtMultibyteSetMode(c->modes,fd,mode);
    }else if(diff<0){CrtSeekDescriptor(s,fd,length,0);if(!c->setEndOfFile(CrtGetOsHandle(s,fd))){result=-1;*s->errorNumber=13;*s->dosError=c->lastError();}}
    CrtSeekDescriptor(s,fd,(int32_t)old,0);return result;
}
static void InitBlock(CrtLowioRecord *p){for(unsigned i=0;i<32;++i){p[i].flags=0;p[i].handle=UINT32_MAX;p[i].reserved05[0]=10;}}
static uint32_t Read32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
void CrtLowioStartupLive(const LowioStartupLive *c){
    CrtLowioState *s=c->lowio;CrtLowioRecord *p=CrtMalloc(c->heap,256);if(!p){c->fatalError(0x1b);return;}
    s->blocks[0]=p;s->capacity=32;InitBlock(p);
    uint16_t size;const uint8_t *raw=c->startupReserved2(&size);
    if(size&&raw){int32_t total=(int32_t)Read32(raw);const uint8_t *flags=raw+4,*handles=flags+total;int32_t n=total<2048?total:2048;
        for(uint32_t block=1;(int32_t)s->capacity<n;++block){p=CrtMalloc(c->heap,256);if(!p){n=(int32_t)s->capacity;break;}s->capacity+=32;s->blocks[block]=p;InitBlock(p);}
        for(int32_t i=0;i<n;++i){uint32_t h=Read32(handles+4*i);if(h!=UINT32_MAX&&(flags[i]&1u)&&((flags[i]&8u)||c->fileType(h))){p=Record(s,(uint32_t)i);p->handle=Read32(handles+4*i);p->flags=flags[i];}}
    }
    for(int32_t i=0;i<3;++i){p=Record(s,(uint32_t)i);if(p->handle==UINT32_MAX){p->flags=0x81;uint32_t h=c->standardHandle(-10-i),type;if(h==UINT32_MAX||!(type=c->fileType(h)))p->flags|=0x40;else{p->handle=h;type&=255u;if(type==2)p->flags|=0x40;else if(type==3)p->flags|=8;}}else p->flags|=0x80;}
    c->setHandleCount(s->capacity);
}
