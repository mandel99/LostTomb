#include "runtime/LowioOpenLive.h"
/* 00568EC2. The existing normalized error views must refer to the same
   native errno/doserrno cells through the integration adapter. */
static uint32_t Fail(const LowioOpenLive *c,int32_t err){
    *c->lowio->errorNumber=err;*c->lowio->dosError=0;return UINT32_MAX;
}
uint32_t CrtOpenSharedLive(const LowioOpenLive *c,const char *path,uint32_t flags,uint32_t share,uint32_t perm){
    uint8_t mode=(flags&0x80u)?0x10:0;
    int32_t inherit=(flags&0x80u)==0;
    if(!(flags&0x8000u) && ((flags&0x4000u)||*c->defaultMode!=0x8000u))mode|=0x80;
    uint32_t access;
    switch(flags&3u){case 0:access=0x80000000u;break;case 1:access=0x40000000u;break;case 2:access=0xc0000000u;break;default:return Fail(c,22);}
    uint32_t sharing;
    switch(share){case 0x10:sharing=0;break;case 0x20:sharing=1;break;case 0x30:sharing=2;break;case 0x40:sharing=3;break;default:return Fail(c,22);}
    static const uint32_t disposition[8]={3,4,5,2,3,1,5,1};
    uint32_t attributes=0x80;
    if((flags&0x100u) && !(~*c->creationMask&perm&0x80u))attributes=1;
    if(flags&0x40u){attributes|=0x04000000u;access|=0x10000u;}
    if(flags&0x1000u)attributes|=0x100u;
    if(flags&0x20u)attributes|=0x08000000u;
    else if(flags&0x10u)attributes|=0x10000000u;
    uint32_t fd=c->allocateDescriptor(c->user);
    if(fd==UINT32_MAX){*c->lowio->dosError=0;*c->lowio->errorNumber=24;return UINT32_MAX;}
    uint32_t handle=c->createFile(c->user,path,access,sharing,inherit,disposition[(flags>>8)&7u],attributes);
    if(handle==UINT32_MAX)goto winError;
    uint32_t type=c->fileType(c->user,handle);
    if(!type){c->closeHandle(c->user,handle);goto winError;}
    if(type==2)mode|=0x40;
    else if(type==3)mode|=8;
    (void)CrtSetOsHandle(c->lowio,fd,handle);
    CrtLowioRecord **block=c->lowio->blocks+(fd>>5);
    uint32_t slot=fd&31u;
    (*block)[slot].flags=mode|1u;
    uint8_t special=mode&0x48u;
    if(!special && (mode&0x80u) && (flags&2u)){
        uint32_t pos=CrtSeekDescriptor(c->lowio,fd,-1,2);
        if(pos==UINT32_MAX){if(*c->lowio->dosError!=0x83u)goto closeError;}
        else{
            uint8_t last=0;
            if(c->readBytes(c->user,fd,&last,1)==0 && last==0x1a && c->truncateAt(c->user,fd,pos)==-1)goto closeError;
            if(CrtSeekDescriptor(c->lowio,fd,0,0)==UINT32_MAX)goto closeError;
        }
    }
    if(!special && (flags&8u))(*block)[slot].flags|=0x20u;
    return fd;
closeError:
    (void)CrtCloseDescriptor(c->lowio,fd);return UINT32_MAX;
winError:
    CrtErrorFromWin32(c->errors,c->lastError(c->user));
    *c->lowio->dosError=*c->errors->dosError;*c->lowio->errorNumber=*c->errors->errnoValue;
    return UINT32_MAX;
}
