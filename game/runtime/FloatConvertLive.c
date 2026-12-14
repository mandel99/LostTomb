#include "runtime/FloatConvertLive.h"
#include "runtime/NumericRounding.h"
_Static_assert(sizeof(CrtFloatTarget)==24,"native format stride");
static uint32_t Get16(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8);}
static uint32_t Get32(const uint8_t *p){return Get16(p)|(Get16(p+2)<<16);}
uint32_t CrtConvertExtended12(const uint8_t input[12],uint32_t *result,const CrtFloatTarget *f){
    uint32_t se=Get16(input+10),w[3]={Get32(input+6),Get32(input+2),Get16(input)<<16},saved[3],status=2;
    int32_t e=(int32_t)(se&0x7fffu)-0x3fff,encoded=0;
    if(e==-0x3fff){if(CrtIsZero96(w))status=0;else CrtClear96(w);}
    else{
        CrtCopy96(saved,w);if(CrtRound96(w,f->precision))++e;
        if(e<f->minimumExponent-f->precision)CrtClear96(w);
        else if(e<=f->minimumExponent){CrtCopy96(w,saved);CrtShiftRight96(w,f->minimumExponent-e);CrtRound96(w,f->precision);CrtShiftRight96(w,f->shift+1);}
        else if(e>=f->overflowExponent){CrtClear96(w);w[0]|=0x80000000u;CrtShiftRight96(w,f->shift);encoded=f->bias+f->overflowExponent;status=1;}
        else{w[0]&=0x7fffffffu;encoded=f->bias+e;CrtShiftRight96(w,f->shift);status=0;}
    }
    uint32_t high=((uint32_t)encoded<<((31u-(uint32_t)f->shift)&31u))|((se&0x8000u)?0x80000000u:0u)|w[0];
    if(f->width==64){result[1]=high;result[0]=w[1];}else if(f->width==32)result[0]=high;
    return status;
}
