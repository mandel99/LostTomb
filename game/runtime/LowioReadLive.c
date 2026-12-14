#include "runtime/LowioReadLive.h"
static CrtLowioRecord *Record(CrtLowioRecord **block,uint32_t slot){return *block+slot;}
int32_t CrtReadDescriptorLive(const LowioReadLive *c,uint32_t fd,uint8_t *buffer,uint32_t count){
    CrtLowioState *s=c->lowio;
    if(fd>=s->capacity){*s->dosError=0;*s->errorNumber=9;return -1;}
    CrtLowioRecord **block=s->blocks+(fd>>5);uint32_t slot=fd&31u;
    CrtLowioRecord *r=Record(block,slot);
    uint8_t flags=r->flags;
    if(!(flags&1)){*s->dosError=0;*s->errorNumber=9;return -1;}
    if(!count||(flags&2))return 0;
    uint32_t prefix=0,got;
    if((flags&0x48)&&r->reserved05[0]!=10){
        --count;buffer[0]=r->reserved05[0];prefix=1;Record(block,slot)->reserved05[0]=10;
    }
    if(!c->readFile(Record(block,slot)->handle,buffer+prefix,count,&got)){
        uint32_t err=c->lastError();
        if(err==5){*s->errorNumber=9;*s->dosError=5;return -1;}
        if(err==0x6d)return 0;
        CrtErrorFromWin32(c->errors,err);
        *s->dosError=*c->errors->dosError;*s->errorNumber=*c->errors->errnoValue;return -1;
    }
    r=Record(block,slot);flags=r->flags;
    uint32_t total=prefix+got;
    if(!(flags&0x80))return (int32_t)total;
    r->flags=(uint8_t)((got&&buffer[0]==10)?flags|4:flags&~4u);
    uint32_t i=0,o=0;
    while(i<total){
        uint8_t ch=buffer[i++];
        if(ch==0x1a){r=Record(block,slot);if(!(r->flags&0x40))r->flags|=2;break;}
        if(ch!=13){buffer[o++]=ch;continue;}
        if(i<total){if(buffer[i]==10){++i;buffer[o++]=10;}else buffer[o++]=13;continue;}
        uint8_t next;
        int32_t ok=c->readFile(Record(block,slot)->handle,&next,1,&got);
        if((!ok&&c->lastError()!=0)||!got){buffer[o++]=13;continue;}
        if(Record(block,slot)->flags&0x48){
            if(next==10)buffer[o++]=10;
            else {buffer[o++]=13;Record(block,slot)->reserved05[0]=next;}
        }else if(o==0&&next==10)buffer[o++]=10;
        else {CrtSeekDescriptor(s,fd,-1,1);if(next!=10)buffer[o++]=13;}
    }
    return (int32_t)o;
}
int32_t CrtTellStreamLive(CrtLowioState *s,CrtFileLeaf *f){
    uint32_t fd=f->descriptor;
    if(f->count<0)f->count=0;
    uint32_t pos=CrtSeekDescriptor(s,fd,0,1);
    if((int32_t)pos<0)return -1;
    uint32_t flags=f->flags;
    if(!(flags&0x108))return (int32_t)(pos-(uint32_t)f->count);
    uint8_t *cur=f->current,*base=f->base;
    uint32_t delta=(uint32_t)((uintptr_t)cur-(uintptr_t)base);
    if(flags&3){
        if(s->blocks[fd>>5][fd&31].flags&0x80)
            for(const uint8_t *p=base;p<cur;++p)if(*p==10)++delta;
    }else if(!(flags&0x80)){*s->errorNumber=22;return -1;}
    if(pos==0)return (int32_t)delta;
    if(f->flags&1){
        if(!f->count)delta=0;
        else {
            uint32_t consumed=(uint32_t)((uintptr_t)cur-(uintptr_t)base)+(uint32_t)f->count;
            CrtLowioRecord **block=s->blocks+(fd>>5);uint32_t slot=fd&31;
            if(Record(block,slot)->flags&0x80){
                if(CrtSeekDescriptor(s,fd,0,2)==pos){
                    const uint8_t *p=f->base,*end=p+consumed;
                    for(;p<end;++p)if(*p==10)++consumed;
                    if(f->flags&0x2000)++consumed;
                }else {
                    CrtSeekDescriptor(s,fd,(int32_t)pos,0);
                    if(consumed<=512&&(f->flags&8)&&!(f->flags&0x400))consumed=512;
                    else consumed=(uint32_t)f->bufferSize;
                    if(Record(block,slot)->flags&4)++consumed;
                }
            }
            pos-=consumed;
        }
    }
    return (int32_t)(delta+pos);
}
