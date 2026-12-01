#include "pharaoh/runtime/crt_decimal_output_live.h"
#include "pharaoh/runtime/crt_numeric_bits.h"
#include "pharaoh/runtime/crt_multiply96_live.h"
#include "pharaoh/core/memory_strings.h"
static void add_words(uint32_t left[3],const uint32_t right[3])
{
    uint32_t carry=pharaoh_crt_add_u32_with_carry(left[0],right[0],&left[0]);
    if(carry && pharaoh_crt_add_u32_with_carry(left[1],1,&left[1])) ++left[2];
    if(pharaoh_crt_add_u32_with_carry(left[1],right[1],&left[1])) ++left[2];
    (void)pharaoh_crt_add_u32_with_carry(left[2],right[2],&left[2]);
}
static int32_t zero_output(PharaohCrtDecimalOutputLive *out)
{
    out->decimal_exponent=0;out->sign=' ';out->count=1;out->digits[0]='0';out->digits[1]=0;
    return 1;
}
int32_t pharaoh_crt_extended80_format_digits_live(const PharaohCrtDecimalScaleLive *c,
    uint32_t low,uint32_t high,uint32_t sign_exponent,int32_t precision,uint8_t flags,
    PharaohCrtDecimalOutputLive *out)
{
    const uint32_t exponent=sign_exponent&0x7fff;
    const uint32_t negative=sign_exponent&0x8000;
    out->sign=negative?'-':' ';
    if(!exponent && !high && !low) return zero_output(out);
    if(exponent==0x7fff) {
        const char *literal;uint8_t count=6;
        out->decimal_exponent=1;
        if(!((high==0x80000000u && !low)||(high&0x40000000u))) literal="1#SNAN";
        else if(negative && high==0xc0000000u && !low) {literal="1#IND";count=5;}
        else if(high==0x80000000u && !low) {literal="1#INF";count=5;}
        else literal="1#QNAN";
        pharaoh_string_copy(out->digits,literal);out->count=count;return 0;
    }
    /* 12 bytes: extra WORD, low DWORD, high DWORD, exponent WORD. */
    uint32_t words[3]={low<<16,(low>>16)|(high<<16),(high>>16)|(exponent<<16)};
    uint32_t estimate=((exponent>>8)+(high>>24)*2u)*0x4du+exponent*0x4d10u-0x134312f4u;
    int32_t decimal=(int16_t)(estimate>>16);
    c->scale(c->user_data,words,-decimal,1);
    if((words[2]>>16)>=0x3fff) {
        static const uint32_t tenth[3]={0xccccccccu,0xccccccccu,0x3ffbccccu}; /* native 56A49F */
        ++decimal;pharaoh_crt_multiply_raw96_live(words,tenth);
    }
    out->decimal_exponent=(int16_t)decimal;
    int32_t digits=precision;
    if(flags&1) {
        digits=(int32_t)((uint32_t)digits+(uint32_t)(int32_t)out->decimal_exponent);
        if(digits<=0) return zero_output(out);
    }
    if(digits>21) digits=21;
    int32_t shift=(int32_t)(words[2]>>16)-0x3ffe;
    words[2]&=0xffffu;
    for(int i=0;i<8;i++) pharaoh_crt_shift_left_one_96(words);
    if(shift<0) for(unsigned i=(unsigned)(-shift)&255u;i;i--) pharaoh_crt_shift_right_one_96(words);
    int32_t generated=digits>=0?digits+1:0;
    uint8_t *raw=(uint8_t *)out;
    for(int32_t i=0;i<generated;i++) {
        uint32_t prior[3]={words[0],words[1],words[2]};
        pharaoh_crt_shift_left_one_96(words);pharaoh_crt_shift_left_one_96(words);
        add_words(words,prior);pharaoh_crt_shift_left_one_96(words);
        raw[4+i]=(uint8_t)((words[2]>>24)+'0');words[2]&=0x00ffffffu;
    }
    /* Native compares the guard byte as signed, including the zero-digit case. */
    int32_t last=generated+2;
    if((int8_t)raw[generated+3]>='5') {
        while(last>=4 && raw[last]=='9') raw[last--]='0';
        if(last<4) {++last;out->decimal_exponent=(int16_t)((uint16_t)out->decimal_exponent+1u);}
        ++raw[last];
    } else {
        while(last>=4 && raw[last]=='0') --last;
        if(last<4) return zero_output(out);
    }
    out->count=(uint8_t)(last-3);raw[4+(int8_t)out->count]=0;
    return 1;
}
