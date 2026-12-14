#include "runtime/LocaleBridgeLive.h"
#include "core/MemoryStrings.h"
static const uint16_t emptyW[]={0}; /* 00570B98 */
static const char emptyA[]={0}; /* 00570B94 */
static uint16_t *Scratch(const LocaleBridgeContext *c,int32_t n) {
    return c->scratchAcquire(c->userData,((uint32_t)n*2u+3u)&~3u);
}
int32_t CrtLocaleStringTypeLive(const LocaleBridgeContext *c,uint32_t type,const char *s,int32_t n,uint16_t *out,uint32_t cp,uint32_t locale,int32_t strict) {
    void *u=c->userData;
    int32_t mode=*c->typeMode;
    if(!mode) {
        uint16_t probe;
        if(c->typeW(u,1,emptyW,1,&probe)) mode=1;
        else if(c->typeA(u,0,1,emptyA,1,&probe)) mode=2;
        else return 0;
        *c->typeMode=mode;
    }
    if(mode==2) return c->typeA(u,locale?locale:*c->locale,type,s,n,out);
    if(mode!=1) return 0;
    if(!cp) cp=*c->codepage;
    int32_t count=c->mbToWide(u,cp,strict?9u:1u,s,n,0,0);
    if(!count) return 0;
    uint16_t *buf=Scratch(c,count);
    if(!buf) return 0;
    for(int32_t i=0;i<count;i++) buf[i]=0;
    int32_t actual=c->mbToWide(u,cp,1,s,n,buf,count);
    int32_t result=actual?c->typeW(u,type,buf,actual,out):0;
    c->scratchRelease(u,buf);
    return result;
}
int32_t CrtLocaleMapStringLive(const LocaleBridgeContext *c,uint32_t locale,uint32_t flags,const char *s,int32_t n,void *out,int32_t cap,uint32_t cp,int32_t strict) {
    void *u=c->userData;
    if(!*c->mapMode) {
        if(c->mapW(u,0,0x100,emptyW,1,0,0)) *c->mapMode=1;
        else if(c->mapA(u,0,0x100,emptyA,1,0,0)) *c->mapMode=2;
        else return 0;
    }
    if(n>0) n=StringLengthBounded(s,n);
    int32_t mode=*c->mapMode;
    if(mode==2) return c->mapA(u,locale,flags,s,n,out,cap);
    if(mode!=1) return 0;
    if(!cp) cp=*c->codepage;
    int32_t count=c->mbToWide(u,cp,strict?9u:1u,s,n,0,0);
    if(!count) return 0;
    uint16_t *buf=Scratch(c,count);
    if(!buf) return 0;
    int32_t result=0;
    if(c->mbToWide(u,cp,1,s,n,buf,count)) {
        int32_t required=c->mapW(u,locale,flags,buf,count,0,0);
        if(required) {
            if(flags&0x400u) {
                if(!cap || (cap>=required && c->mapW(u,locale,flags,buf,count,out,cap))) result=required;
            } else {
                uint16_t *mapped=Scratch(c,required);
                if(mapped) {
                    if(c->mapW(u,locale,flags,buf,count,mapped,required))
                        result=c->wideToMb(u,cp,0x220,mapped,required,cap?out:0,cap);
                    c->scratchRelease(u,mapped);
                }
            }
        }
    }
    c->scratchRelease(u,buf);
    return result;
}
static int IsLead(const LocaleCodepageInfo *cp,uint8_t ch) {
    if(cp->maxCharSize<2) return 0;
    for(unsigned i=0;i<sizeof(cp->leadByte);i+=2) {
        if(!cp->leadByte[i] || !cp->leadByte[i+1]) break;
        if(ch>=cp->leadByte[i] && ch<=cp->leadByte[i+1]) return 1;
    }
    return 0;
}
int32_t CrtLocaleCompareStringLive(const LocaleBridgeContext *c,uint32_t locale,uint32_t flags,const char *a,int32_t na,const char *b,int32_t nb,uint32_t cp) {
    void *u=c->userData;
    if(!*c->compareMode) {
        if(c->compareW(u,0,0,emptyW,1,emptyW,1)) *c->compareMode=1;
        else if(c->compareA(u,0,0,emptyA,1,emptyA,1)) *c->compareMode=2;
        else return 0;
    }
    if(na>0) na=StringLengthBounded(a,na);
    if(nb>0) nb=StringLengthBounded(b,nb);
    int32_t mode=*c->compareMode;
    if(mode==2) return c->compareA(u,locale,flags,a,na,b,nb);
    if(mode!=1) return 0;
    if(!cp) cp=*c->codepage;
    if(!na || !nb) {
        if(na==nb) return 2;
        if(nb>1) return 1;
        if(na>1) return 3;
        LocaleCodepageInfo info;
        if(!c->cpInfo(u,cp,&info)) return 0;
        if(na>0) return IsLead(&info,(uint8_t)*a)?2:3;
        if(nb>0) return IsLead(&info,(uint8_t)*b)?2:1;
    }
    int32_t ac=c->mbToWide(u,cp,9,a,na,0,0);
    if(!ac) return 0;
    uint16_t *aw=Scratch(c,ac);
    if(!aw) return 0;
    int32_t result=0;
    if(c->mbToWide(u,cp,1,a,na,aw,ac)) {
        int32_t bc=c->mbToWide(u,cp,9,b,nb,0,0);
        if(bc) {
            uint16_t *bw=Scratch(c,bc);
            if(bw) {
                if(c->mbToWide(u,cp,1,b,nb,bw,bc)) result=c->compareW(u,locale,flags,aw,ac,bw,bc);
                c->scratchRelease(u,bw);
            }
        }
    }
    c->scratchRelease(u,aw);
    return result;
}
