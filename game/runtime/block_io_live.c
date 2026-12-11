#include "pharaoh/runtime/block_io_live.h"
#include "pharaoh/core/memory_strings.h"
uint32_t pharaoh_crt_read_blocks(const PharaohBlockIoLive *c,void *out,uint32_t size,uint32_t count,PharaohCrtFileLeaf *f)
{
    uint8_t *p=out;
    uint32_t total=size*count, left=total;
    if (!total) return 0;
    uint32_t block=(f->flags&0x10cu)?(uint32_t)f->buffer_size:4096u;
    while(left) {
        if ((f->flags&0x10cu) && f->count) {
            uint32_t n=(uint32_t)f->count;
            if(n>left) n=left;
            pharaoh_memory_move(p,f->current,n);
            left-=n; f->count=(int32_t)((uint32_t)f->count-n); f->current+=n; p+=n;
        } else if(left>=block) {
            uint32_t n=block?left-left%block:left;
            int32_t got=c->read_bytes(f->descriptor,p,n);
            if(got==0) { f->flags|=0x10u; break; }
            if(got==-1) { f->flags|=0x20u; break; }
            left-=(uint32_t)got; p+=(uint32_t)got;
        } else {
            int32_t v=c->fill_read(f);
            if(v==-1) break;
            *p++=(uint8_t)v; block=(uint32_t)f->buffer_size; --left;
        }
    }
    return left?(total-left)/size:count;
}
uint32_t pharaoh_crt_write_blocks(const PharaohBlockIoLive *c,const void *in,uint32_t size,uint32_t count,PharaohCrtFileLeaf *f)
{
    const uint8_t *p=in;
    uint32_t total=size*count,left=total;
    if(!total) return 0;
    uint32_t block=(f->flags&0x10cu)?(uint32_t)f->buffer_size:4096u;
    while(left) {
        if((f->flags&0x108u)&&f->count) {
            uint32_t n=(uint32_t)f->count;
            if(n>left) n=left;
            pharaoh_memory_move(f->current,p,n);
            f->count=(int32_t)((uint32_t)f->count-n); f->current+=n; left-=n; p+=n;
        } else if(left>=block) {
            if((f->flags&0x108u)&&pharaoh_crt_flush_file_buffer(f,c->writer)!=0) return (total-left)/size;
            uint32_t n=block?left-left%block:left;
            uint32_t wrote=(uint32_t)c->write_bytes(f->descriptor,p,n);
            if(wrote==UINT32_MAX) { f->flags|=0x20u; return (total-left)/size; }
            left-=wrote;
            if(wrote<n) { f->flags|=0x20u; return (total-left)/size; }
            p+=wrote;
        } else {
            if(c->put_byte((int8_t)*p,f)==-1) return (total-left)/size;
            ++p; --left; block=f->buffer_size<1?1u:(uint32_t)f->buffer_size;
        }
    }
    return count;
}
char *pharaoh_crt_environment_block(const PharaohEnvironmentBlockLive *c)
{
    uint16_t *w=0; char *a=0,*out=0;
    if(*c->mode==0) {
        w=c->get_wide();
        if(w) *c->mode=1;
        else { a=c->get_ansi(); if(!a) return 0; *c->mode=2; }
    }
    if(*c->mode==1) {
        if(!w) w=c->get_wide();
        if(!w) return 0;
        const uint16_t *p=w;
        while(*p) { while(*p) ++p; ++p; }
        int32_t n=(int32_t)(p-w)+1;
        int32_t bytes=c->wide_to_multibyte(0,0,w,n,0,0,0,0);
        if(bytes!=0) {
            out=pharaoh_crt_malloc(c->heap,(uint32_t)bytes);
            if(out&&c->wide_to_multibyte(0,0,w,n,out,bytes,0,0)==0) {
                pharaoh_crt_heap_free(c->heap->heap,out); out=0;
            }
        }
        c->release_wide(w); return out;
    }
    if(*c->mode!=2) return 0;
    if(!a) a=c->get_ansi();
    if(!a) return 0;
    const char *p=a;
    while(*p) { while(*p) ++p; ++p; }
    uint32_t n=(uint32_t)(p-a)+1;
    out=pharaoh_crt_malloc(c->heap,n);
    if(out) pharaoh_memory_move(out,a,n);
    c->release_ansi(a); return out;
}
