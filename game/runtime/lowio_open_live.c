#include "pharaoh/runtime/lowio_open_live.h"
/* 00568EC2. The existing normalized error views must refer to the same
   native errno/doserrno cells through the integration adapter. */
static uint32_t fail(const PharaohLowioOpenLive *c,int32_t err){
    *c->lowio->error_number=err;*c->lowio->dos_error=0;return UINT32_MAX;
}
uint32_t pharaoh_crt_open_shared_live(const PharaohLowioOpenLive *c,const char *path,uint32_t flags,uint32_t share,uint32_t perm){
    uint8_t mode=(flags&0x80u)?0x10:0;
    int32_t inherit=(flags&0x80u)==0;
    if(!(flags&0x8000u) && ((flags&0x4000u)||*c->default_mode!=0x8000u))mode|=0x80;
    uint32_t access;
    switch(flags&3u){case 0:access=0x80000000u;break;case 1:access=0x40000000u;break;case 2:access=0xc0000000u;break;default:return fail(c,22);}
    uint32_t sharing;
    switch(share){case 0x10:sharing=0;break;case 0x20:sharing=1;break;case 0x30:sharing=2;break;case 0x40:sharing=3;break;default:return fail(c,22);}
    static const uint32_t disposition[8]={3,4,5,2,3,1,5,1};
    uint32_t attributes=0x80;
    if((flags&0x100u) && !(~*c->creation_mask&perm&0x80u))attributes=1;
    if(flags&0x40u){attributes|=0x04000000u;access|=0x10000u;}
    if(flags&0x1000u)attributes|=0x100u;
    if(flags&0x20u)attributes|=0x08000000u;
    else if(flags&0x10u)attributes|=0x10000000u;
    uint32_t fd=c->allocate_descriptor(c->user);
    if(fd==UINT32_MAX){*c->lowio->dos_error=0;*c->lowio->error_number=24;return UINT32_MAX;}
    uint32_t handle=c->create_file(c->user,path,access,sharing,inherit,disposition[(flags>>8)&7u],attributes);
    if(handle==UINT32_MAX)goto win_error;
    uint32_t type=c->file_type(c->user,handle);
    if(!type){c->close_handle(c->user,handle);goto win_error;}
    if(type==2)mode|=0x40;
    else if(type==3)mode|=8;
    (void)pharaoh_crt_set_os_handle(c->lowio,fd,handle);
    PharaohCrtLowioRecord **block=c->lowio->blocks+(fd>>5);
    uint32_t slot=fd&31u;
    (*block)[slot].flags=mode|1u;
    uint8_t special=mode&0x48u;
    if(!special && (mode&0x80u) && (flags&2u)){
        uint32_t pos=pharaoh_crt_seek_descriptor(c->lowio,fd,-1,2);
        if(pos==UINT32_MAX){if(*c->lowio->dos_error!=0x83u)goto close_error;}
        else{
            uint8_t last=0;
            if(c->read_bytes(c->user,fd,&last,1)==0 && last==0x1a && c->truncate_at(c->user,fd,pos)==-1)goto close_error;
            if(pharaoh_crt_seek_descriptor(c->lowio,fd,0,0)==UINT32_MAX)goto close_error;
        }
    }
    if(!special && (flags&8u))(*block)[slot].flags|=0x20u;
    return fd;
close_error:
    (void)pharaoh_crt_close_descriptor(c->lowio,fd);return UINT32_MAX;
win_error:
    pharaoh_crt_error_from_win32(c->errors,c->last_error(c->user));
    *c->lowio->dos_error=*c->errors->dos_error;*c->lowio->error_number=*c->errors->errno_value;
    return UINT32_MAX;
}
