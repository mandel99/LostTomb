#include "runtime/CrtIoExtensions.h"
#include "core/MemoryStrings.h"
void CrtEnvironmentBuild(const CrtEnvironmentContext *c)
{
    if(!*c->startupFlag)c->initialize();
    uint32_t count=0;
    for(const char *p=*c->rawBlock;*p;p+=StringLength(p)+1) if(*p!='=') ++count;
    char **out=CrtMalloc(c->heap,(size_t)(count+1)*sizeof(*out));
    *c->environment=out;
    if(!out)c->fatal(9);
    for(const char *p=*c->rawBlock;*p;) {
        size_t n=StringLength(p)+1;
        if(*p!='=') {
            *out=CrtMalloc(c->heap,n);
            if(!*out)c->fatal(9);
            StringCopy(*out,p);++out;
        }
        p+=n;
    }
    CrtHeapFree(c->heap->heap,*c->rawBlock);
    *c->rawBlock=0;*out=0;*c->ready=1;
}
uint32_t CrtFileRefill(const CrtFileReadContext *c,CrtFileLeaf *f)
{
    uint32_t flags=f->flags;
    if(!(flags&0x83)||(flags&0x40)) return UINT32_MAX;
    if(flags&2) {f->flags=flags|0x20;return UINT32_MAX;}
    f->flags=flags|1;
    if(!(flags&0x10c))c->allocateBuffer(f);else f->current=f->base;
    int32_t n=c->readBytes(f->descriptor,f->base,f->bufferSize);
    f->count=n;
    if(n==0||n==-1) {f->flags|=n?0x20u:0x10u;f->count=0;return UINT32_MAX;}
    flags=f->flags;
    if(!(flags&0x82)) {
        uint32_t fd=f->descriptor;
        const CrtLowioRecord *r=fd==UINT32_MAX?c->invalidDescriptor:&c->blocks[(int32_t)fd>>5][fd&31u];
        if((r->flags&0x82)==0x82)f->flags=flags|0x2000;
    }
    if(f->bufferSize==0x200&&(f->flags&8)&&!(f->flags&0x400))f->bufferSize=0x1000;
    f->count=(int32_t)((uint32_t)n-1u);return *f->current++;
}
uint32_t CrtFrameHandlerForward(CrtFrameHandler handler,void *exception,void *frame,void *cpu,void *dispatch,void *info)
{ return handler(exception,frame,cpu,dispatch,info,0,0,0); }
uint32_t CrtFrameHandlerFromFrame(CrtFrameHandler handler,void *exception,CrtHandlerFrame *frame,void *cpu)
{ return handler(exception,frame->registration,cpu,0,frame->functionInfo,frame->flags,frame,0); }
