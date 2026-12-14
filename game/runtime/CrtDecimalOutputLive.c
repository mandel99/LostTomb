#include "runtime/CrtDecimalOutputLive.h"
#include "runtime/CrtNumericBits.h"
#include "runtime/CrtMultiply96Live.h"
#include "core/MemoryStrings.h"
static void AddWords(uint32_t left[3],const uint32_t right[3])
{
    uint32_t carry=CrtAddU32WithCarry(left[0],right[0],&left[0]);
    if(carry && CrtAddU32WithCarry(left[1],1,&left[1])) ++left[2];
    if(CrtAddU32WithCarry(left[1],right[1],&left[1])) ++left[2];
    (void)CrtAddU32WithCarry(left[2],right[2],&left[2]);
}
static int32_t ZeroOutput(CrtDecimalOutputLive *out)
{
    out->decimalExponent=0;out->sign=' ';out->count=1;out->digits[0]='0';out->digits[1]=0;
    return 1;
}
int32_t CrtExtended80FormatDigitsLive(const CrtDecimalScaleLive *c,
    uint32_t low,uint32_t high,uint32_t signExponent,int32_t precision,uint8_t flags,
    CrtDecimalOutputLive *out)
{
    const uint32_t exponent=signExponent&0x7fff;
    const uint32_t negative=signExponent&0x8000;
    out->sign=negative?'-':' ';
    if(!exponent && !high && !low) return ZeroOutput(out);
    if(exponent==0x7fff) {
        const char *literal;uint8_t count=6;
        out->decimalExponent=1;
        if(!((high==0x80000000u && !low)||(high&0x40000000u))) literal="1#SNAN";
        else if(negative && high==0xc0000000u && !low) {literal="1#IND";count=5;}
        else if(high==0x80000000u && !low) {literal="1#INF";count=5;}
        else literal="1#QNAN";
        StringCopy(out->digits,literal);out->count=count;return 0;
    }
    /* 12 bytes: extra WORD, low DWORD, high DWORD, exponent WORD. */
    uint32_t words[3]={low<<16,(low>>16)|(high<<16),(high>>16)|(exponent<<16)};
    uint32_t estimate=((exponent>>8)+(high>>24)*2u)*0x4du+exponent*0x4d10u-0x134312f4u;
    int32_t decimal=(int16_t)(estimate>>16);
    c->scale(c->userData,words,-decimal,1);
    if((words[2]>>16)>=0x3fff) {
        static const uint32_t tenth[3]={0xccccccccu,0xccccccccu,0x3ffbccccu}; /* native 56A49F */
        ++decimal;CrtMultiplyRaw96Live(words,tenth);
    }
    out->decimalExponent=(int16_t)decimal;
    int32_t digits=precision;
    if(flags&1) {
        digits=(int32_t)((uint32_t)digits+(uint32_t)(int32_t)out->decimalExponent);
        if(digits<=0) return ZeroOutput(out);
    }
    if(digits>21) digits=21;
    int32_t shift=(int32_t)(words[2]>>16)-0x3ffe;
    words[2]&=0xffffu;
    for(int i=0;i<8;i++) CrtShiftLeftOne96(words);
    if(shift<0) for(unsigned i=(unsigned)(-shift)&255u;i;i--) CrtShiftRightOne96(words);
    int32_t generated=digits>=0?digits+1:0;
    uint8_t *raw=(uint8_t *)out;
    for(int32_t i=0;i<generated;i++) {
        uint32_t prior[3]={words[0],words[1],words[2]};
        CrtShiftLeftOne96(words);CrtShiftLeftOne96(words);
        AddWords(words,prior);CrtShiftLeftOne96(words);
        raw[4+i]=(uint8_t)((words[2]>>24)+'0');words[2]&=0x00ffffffu;
    }
    /* Native compares the guard byte as signed, including the zero-digit case. */
    int32_t last=generated+2;
    if((int8_t)raw[generated+3]>='5') {
        while(last>=4 && raw[last]=='9') raw[last--]='0';
        if(last<4) {++last;out->decimalExponent=(int16_t)((uint16_t)out->decimalExponent+1u);}
        ++raw[last];
    } else {
        while(last>=4 && raw[last]=='0') --last;
        if(last<4) return ZeroOutput(out);
    }
    out->count=(uint8_t)(last-3);raw[4+(int8_t)out->count]=0;
    return 1;
}
