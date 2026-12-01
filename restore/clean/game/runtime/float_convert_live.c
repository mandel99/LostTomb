#include "pharaoh/runtime/float_convert_live.h"
#include "pharaoh/runtime/numeric_rounding.h"
_Static_assert(sizeof(PharaohCrtFloatTarget)==24,"native format stride");
static uint32_t get16(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8);}
static uint32_t get32(const uint8_t *p){return get16(p)|(get16(p+2)<<16);}
uint32_t pharaoh_crt_convert_extended12(const uint8_t input[12],uint32_t *result,const PharaohCrtFloatTarget *f){
    uint32_t se=get16(input+10),w[3]={get32(input+6),get32(input+2),get16(input)<<16},saved[3],status=2;
    int32_t e=(int32_t)(se&0x7fffu)-0x3fff,encoded=0;
    if(e==-0x3fff){if(pharaoh_crt_is_zero_96(w))status=0;else pharaoh_crt_clear_96(w);}
    else{
        pharaoh_crt_copy_96(saved,w);if(pharaoh_crt_round_96(w,f->precision))++e;
        if(e<f->minimum_exponent-f->precision)pharaoh_crt_clear_96(w);
        else if(e<=f->minimum_exponent){pharaoh_crt_copy_96(w,saved);pharaoh_crt_shift_right_96(w,f->minimum_exponent-e);pharaoh_crt_round_96(w,f->precision);pharaoh_crt_shift_right_96(w,f->shift+1);}
        else if(e>=f->overflow_exponent){pharaoh_crt_clear_96(w);w[0]|=0x80000000u;pharaoh_crt_shift_right_96(w,f->shift);encoded=f->bias+f->overflow_exponent;status=1;}
        else{w[0]&=0x7fffffffu;encoded=f->bias+e;pharaoh_crt_shift_right_96(w,f->shift);status=0;}
    }
    uint32_t high=((uint32_t)encoded<<((31u-(uint32_t)f->shift)&31u))|((se&0x8000u)?0x80000000u:0u)|w[0];
    if(f->width==64){result[1]=high;result[0]=w[1];}else if(f->width==32)result[0]=high;
    return status;
}
