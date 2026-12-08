#include "pharaoh/runtime/mbcase_live.h"
void pharaoh_crt_mbcase_refresh_live(const PharaohMbcaseLive *c)
{
    PharaohCrtMultibyteState *s=c->state;
    PharaohNativeCpInfo info;
    if(c->cp_info(c->user,*s->codepage,&info)==1){
        uint8_t input[256],lower[256],upper[256]; uint16_t type[256];
        for(unsigned i=0;i<256;i++) input[i]=(uint8_t)i;
        input[0]=32;
        for(unsigned j=0;j<12 && info.lead[j];j+=2)
            for(unsigned i=info.lead[j];i<=info.lead[j+1];i++) input[i]=32;
        c->classify(c->user,1,input,256,type,*s->codepage,*s->locale,0);
        c->map(c->user,*s->locale,0x100,input,256,lower,256,*s->codepage,0);
        c->map(c->user,*s->locale,0x200,input,256,upper,256,*s->codepage,0);
        for(unsigned i=0;i<256;i++){
            if(type[i]&1){s->flags[i+1]|=0x10;c->case_map[i]=lower[i];}
            else if(type[i]&2){s->flags[i+1]|=0x20;c->case_map[i]=upper[i];}
            else c->case_map[i]=0;
        }
    }else{
        for(unsigned i=0;i<256;i++){
            if(i>=0x41 && i<=0x5a){s->flags[i+1]|=0x10;c->case_map[i]=(uint8_t)(i+32);}
            else if(i>=0x61 && i<=0x7a){s->flags[i+1]|=0x20;c->case_map[i]=(uint8_t)(i-32);}
            else c->case_map[i]=0;
        }
    }
}
static void clear_flags(PharaohCrtMultibyteState *s){for(unsigned i=0;i<PHARAOH_CRT_MB_FLAG_COUNT;i++)s->flags[i]=0;}
int32_t pharaoh_crt_setmbcp_live(const PharaohMbcaseLive *c,int32_t request)
{
    PharaohCrtMultibyteState *s=c->state;
    uint32_t cp=(uint32_t)pharaoh_crt_system_codepage(c->normalizer,request);
    if(cp==*s->codepage)return 0;
    if(cp){
        for(unsigned n=0;n<5;n++){
            const PharaohNativeMbRange *r=&c->ranges[n];
            if(r->codepage!=cp)continue;
            clear_flags(s);
            for(unsigned g=0;g<4;g++)for(unsigned j=0;j<8 && r->ranges[g][j] && r->ranges[g][j+1];j+=2)
                for(unsigned i=r->ranges[g][j];i<=r->ranges[g][j+1];i++)s->flags[i+1]|=c->range_flags[g];
            *s->enabled=1;*s->codepage=cp;*s->locale=pharaoh_crt_locale_from_codepage((int32_t)cp);
            for(unsigned i=0;i<3;i++)s->symbols[i]=r->symbols[i];
            pharaoh_crt_mbcase_refresh_live(c);return 0;
        }
        PharaohNativeCpInfo info;
        if(c->cp_info(c->user,cp,&info)==1){
            *s->codepage=cp;clear_flags(s);*s->locale=0;
            if(info.max_char_size<2)*s->enabled=0;
            else{
                for(unsigned j=0;j<12 && info.lead[j] && info.lead[j+1];j+=2)
                    for(unsigned i=info.lead[j];i<=info.lead[j+1];i++)s->flags[i+1]|=4;
                for(unsigned i=1;i<255;i++)s->flags[i+1]|=8;
                *s->locale=pharaoh_crt_locale_from_codepage((int32_t)cp);*s->enabled=1;
            }
            for(unsigned i=0;i<3;i++)s->symbols[i]=0;
            pharaoh_crt_mbcase_refresh_live(c);return 0;
        }
        if(!*c->normalizer->use_system_codepage)return -1;
    }
    pharaoh_crt_multibyte_reset(s);pharaoh_crt_mbcase_refresh_live(c);return 0;
}
