#include "pharaoh/runtime/crt_io_extensions.h"
#include "pharaoh/core/memory_strings.h"
void pharaoh_crt_environment_build(const PharaohCrtEnvironmentContext *c)
{
    if(!*c->startup_flag)c->initialize();
    uint32_t count=0;
    for(const char *p=*c->raw_block;*p;p+=pharaoh_string_length(p)+1) if(*p!='=') ++count;
    char **out=pharaoh_crt_malloc(c->heap,(size_t)(count+1)*sizeof(*out));
    *c->environment=out;
    if(!out)c->fatal(9);
    for(const char *p=*c->raw_block;*p;) {
        size_t n=pharaoh_string_length(p)+1;
        if(*p!='=') {
            *out=pharaoh_crt_malloc(c->heap,n);
            if(!*out)c->fatal(9);
            pharaoh_string_copy(*out,p);++out;
        }
        p+=n;
    }
    pharaoh_crt_heap_free(c->heap->heap,*c->raw_block);
    *c->raw_block=0;*out=0;*c->ready=1;
}
uint32_t pharaoh_crt_file_refill(const PharaohCrtFileReadContext *c,PharaohCrtFileLeaf *f)
{
    uint32_t flags=f->flags;
    if(!(flags&0x83)||(flags&0x40)) return UINT32_MAX;
    if(flags&2) {f->flags=flags|0x20;return UINT32_MAX;}
    f->flags=flags|1;
    if(!(flags&0x10c))c->allocate_buffer(f);else f->current=f->base;
    int32_t n=c->read_bytes(f->descriptor,f->base,f->buffer_size);
    f->count=n;
    if(n==0||n==-1) {f->flags|=n?0x20u:0x10u;f->count=0;return UINT32_MAX;}
    flags=f->flags;
    if(!(flags&0x82)) {
        uint32_t fd=f->descriptor;
        const PharaohCrtLowioRecord *r=fd==UINT32_MAX?c->invalid_descriptor:&c->blocks[(int32_t)fd>>5][fd&31u];
        if((r->flags&0x82)==0x82)f->flags=flags|0x2000;
    }
    if(f->buffer_size==0x200&&(f->flags&8)&&!(f->flags&0x400))f->buffer_size=0x1000;
    f->count=(int32_t)((uint32_t)n-1u);return *f->current++;
}
uint32_t pharaoh_crt_frame_handler_forward(PharaohCrtFrameHandler handler,void *exception,void *frame,void *cpu,void *dispatch,void *info)
{ return handler(exception,frame,cpu,dispatch,info,0,0,0); }
uint32_t pharaoh_crt_frame_handler_from_frame(PharaohCrtFrameHandler handler,void *exception,PharaohCrtHandlerFrame *frame,void *cpu)
{ return handler(exception,frame->registration,cpu,0,frame->function_info,frame->flags,frame,0); }
