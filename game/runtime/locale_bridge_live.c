#include "pharaoh/runtime/locale_bridge_live.h"
#include "pharaoh/core/memory_strings.h"
static const uint16_t empty_w[]={0}; /* 00570B98 */
static const char empty_a[]={0}; /* 00570B94 */
static uint16_t *scratch(const PharaohLocaleBridgeContext *c,int32_t n) {
    return c->scratch_acquire(c->user_data,((uint32_t)n*2u+3u)&~3u);
}
int32_t pharaoh_crt_locale_string_type_live(const PharaohLocaleBridgeContext *c,uint32_t type,const char *s,int32_t n,uint16_t *out,uint32_t cp,uint32_t locale,int32_t strict) {
    void *u=c->user_data;
    int32_t mode=*c->type_mode;
    if(!mode) {
        uint16_t probe;
        if(c->type_w(u,1,empty_w,1,&probe)) mode=1;
        else if(c->type_a(u,0,1,empty_a,1,&probe)) mode=2;
        else return 0;
        *c->type_mode=mode;
    }
    if(mode==2) return c->type_a(u,locale?locale:*c->locale,type,s,n,out);
    if(mode!=1) return 0;
    if(!cp) cp=*c->codepage;
    int32_t count=c->mb_to_wide(u,cp,strict?9u:1u,s,n,0,0);
    if(!count) return 0;
    uint16_t *buf=scratch(c,count);
    if(!buf) return 0;
    for(int32_t i=0;i<count;i++) buf[i]=0;
    int32_t actual=c->mb_to_wide(u,cp,1,s,n,buf,count);
    int32_t result=actual?c->type_w(u,type,buf,actual,out):0;
    c->scratch_release(u,buf);
    return result;
}
int32_t pharaoh_crt_locale_map_string_live(const PharaohLocaleBridgeContext *c,uint32_t locale,uint32_t flags,const char *s,int32_t n,void *out,int32_t cap,uint32_t cp,int32_t strict) {
    void *u=c->user_data;
    if(!*c->map_mode) {
        if(c->map_w(u,0,0x100,empty_w,1,0,0)) *c->map_mode=1;
        else if(c->map_a(u,0,0x100,empty_a,1,0,0)) *c->map_mode=2;
        else return 0;
    }
    if(n>0) n=pharaoh_string_length_bounded(s,n);
    int32_t mode=*c->map_mode;
    if(mode==2) return c->map_a(u,locale,flags,s,n,out,cap);
    if(mode!=1) return 0;
    if(!cp) cp=*c->codepage;
    int32_t count=c->mb_to_wide(u,cp,strict?9u:1u,s,n,0,0);
    if(!count) return 0;
    uint16_t *buf=scratch(c,count);
    if(!buf) return 0;
    int32_t result=0;
    if(c->mb_to_wide(u,cp,1,s,n,buf,count)) {
        int32_t required=c->map_w(u,locale,flags,buf,count,0,0);
        if(required) {
            if(flags&0x400u) {
                if(!cap || (cap>=required && c->map_w(u,locale,flags,buf,count,out,cap))) result=required;
            } else {
                uint16_t *mapped=scratch(c,required);
                if(mapped) {
                    if(c->map_w(u,locale,flags,buf,count,mapped,required))
                        result=c->wide_to_mb(u,cp,0x220,mapped,required,cap?out:0,cap);
                    c->scratch_release(u,mapped);
                }
            }
        }
    }
    c->scratch_release(u,buf);
    return result;
}
static int is_lead(const PharaohLocaleCodepageInfo *cp,uint8_t ch) {
    if(cp->max_char_size<2) return 0;
    for(unsigned i=0;i<sizeof(cp->lead_byte);i+=2) {
        if(!cp->lead_byte[i] || !cp->lead_byte[i+1]) break;
        if(ch>=cp->lead_byte[i] && ch<=cp->lead_byte[i+1]) return 1;
    }
    return 0;
}
int32_t pharaoh_crt_locale_compare_string_live(const PharaohLocaleBridgeContext *c,uint32_t locale,uint32_t flags,const char *a,int32_t na,const char *b,int32_t nb,uint32_t cp) {
    void *u=c->user_data;
    if(!*c->compare_mode) {
        if(c->compare_w(u,0,0,empty_w,1,empty_w,1)) *c->compare_mode=1;
        else if(c->compare_a(u,0,0,empty_a,1,empty_a,1)) *c->compare_mode=2;
        else return 0;
    }
    if(na>0) na=pharaoh_string_length_bounded(a,na);
    if(nb>0) nb=pharaoh_string_length_bounded(b,nb);
    int32_t mode=*c->compare_mode;
    if(mode==2) return c->compare_a(u,locale,flags,a,na,b,nb);
    if(mode!=1) return 0;
    if(!cp) cp=*c->codepage;
    if(!na || !nb) {
        if(na==nb) return 2;
        if(nb>1) return 1;
        if(na>1) return 3;
        PharaohLocaleCodepageInfo info;
        if(!c->cp_info(u,cp,&info)) return 0;
        if(na>0) return is_lead(&info,(uint8_t)*a)?2:3;
        if(nb>0) return is_lead(&info,(uint8_t)*b)?2:1;
    }
    int32_t ac=c->mb_to_wide(u,cp,9,a,na,0,0);
    if(!ac) return 0;
    uint16_t *aw=scratch(c,ac);
    if(!aw) return 0;
    int32_t result=0;
    if(c->mb_to_wide(u,cp,1,a,na,aw,ac)) {
        int32_t bc=c->mb_to_wide(u,cp,9,b,nb,0,0);
        if(bc) {
            uint16_t *bw=scratch(c,bc);
            if(bw) {
                if(c->mb_to_wide(u,cp,1,b,nb,bw,bc)) result=c->compare_w(u,locale,flags,aw,ac,bw,bc);
                c->scratch_release(u,bw);
            }
        }
    }
    c->scratch_release(u,aw);
    return result;
}
