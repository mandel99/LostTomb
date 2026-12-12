#include "pharaoh/runtime/crt_decimal_parse96.h"
#include "pharaoh/runtime/crt_format_extension.h"

_Static_assert(sizeof(PharaohCrtScale96Value)==12,"native 96-bit value");
/* The 12-byte value: a 16-bit tail, the 64-bit mantissa (low and high
   DWORDs) and the sign/exponent WORD. */
enum { VALUE_MANTISSA_LOW = 2, VALUE_MANTISSA_HIGH = 6, VALUE_SIGN_EXPONENT = 10 };
static int decimal_digit(const PharaohCrtLocaleCaseContext *c,uint8_t ch)
{
    if (*c->width>1) return pharaoh_crt_classify_character(c,ch,4)!=0;
    return ((*c->character_table)[ch]&4u)!=0;
}
static int nonzero_ascii_digit(uint8_t ch) {return ch>='1'&&ch<='9';}
static int exponent_letter(uint8_t ch) {return ch=='D'||ch=='E'||ch=='d'||ch=='e';}
static void store16(uint8_t *p,uint16_t v) {p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void store32(uint8_t *p,uint32_t v) {store16(p,(uint16_t)v);store16(p+2,(uint16_t)(v>>16));}
static uint16_t load16(const uint8_t *p) {return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));}
static uint32_t load32(const uint8_t *p) {return (uint32_t)load16(p)|((uint32_t)load16(p+2)<<16);}

/* 0x00569FAD: parser state numbers follow the native jump table. */
uint32_t pharaoh_crt_parse_decimal96(const PharaohCrtDecimalParse96Context *c,
    PharaohCrtScale96Value *out,const uint8_t **end,const uint8_t *input,
    int32_t scale_flag,int32_t default_exponent,int32_t implied_fraction,
    int32_t allow_markerless_exponent)
{
    enum {START,LEADING_ZERO,SIGNED_START,INTEGER,FRACTION,POINT_ONLY,
          EXP_MARK,EXP_SIGN,EXP_ZERO,EXP_DIGITS,STOP,BARE_EXP_SIGN};
    const uint8_t *p=input,*rollback=input;
    int state=START,seen=0,point=0,explicit_exp=0,exp_negative=0;
    uint16_t sign=0;
    uint32_t shift=0,count=0,exponent=0,status=0;
    int8_t digits[25];
    uint8_t ch;
    while (*p==' '||*p=='\t'||*p=='\n'||*p=='\r') ++p;
    for (;;) {
        ch=*p++;
        switch (state) {
        case START:
        case SIGNED_START:
            if (nonzero_ascii_digit(ch)) {state=INTEGER;--p;break;}
            if (ch==*c->decimal_separator) {state=POINT_ONLY;break;}
            if (state==START&&(ch=='+'||ch=='-')) {
                sign=ch=='-'?0x8000:0;state=SIGNED_START;break;
            }
            if (ch=='0') {state=LEADING_ZERO;break;}
            if (state==START) goto stop_before_current;
            goto rollback_end;
        case LEADING_ZERO:
            seen=1;
            if (nonzero_ascii_digit(ch)) {state=INTEGER;--p;break;}
            if (ch==*c->decimal_separator) {state=FRACTION;break;}
            if (ch=='0') break;
            goto mantissa_suffix;
        case INTEGER:
            seen=1;
            while (decimal_digit(c->classification,ch)) {
                if (count<25) digits[count++]=(int8_t)(uint8_t)(ch-'0');
                else ++shift;
                ch=*p++;
            }
            if (ch==*c->decimal_separator) {state=FRACTION;break;}
            goto mantissa_suffix;
        case FRACTION:
            seen=point=1;
            if (count==0) while (ch=='0') {--shift;ch=*p++;}
            while (decimal_digit(c->classification,ch)) {
                if (count<25) {digits[count++]=(int8_t)(uint8_t)(ch-'0');--shift;}
                ch=*p++;
            }
        mantissa_suffix:
            if (ch=='+'||ch=='-') {state=BARE_EXP_SIGN;--p;break;}
            if (exponent_letter(ch)) {state=EXP_MARK;break;}
            goto stop_before_current;
        case POINT_ONLY:
            point=1;
            if (!decimal_digit(c->classification,ch)) goto rollback_end;
            state=FRACTION;--p;break;
        case EXP_MARK:
            rollback=p-2;
            if (ch=='+'||ch=='-') {exp_negative=ch=='-';state=EXP_SIGN;break;}
            if (ch=='0') {state=EXP_ZERO;break;}
            if (!nonzero_ascii_digit(ch)) goto rollback_end;
            state=EXP_DIGITS;--p;break;
        case EXP_SIGN:
            if (ch=='0') {state=EXP_ZERO;break;}
            if (!nonzero_ascii_digit(ch)) goto rollback_end;
            state=EXP_DIGITS;--p;break;
        case EXP_ZERO:
            explicit_exp=1;
            while (ch=='0') ch=*p++;
            if (!nonzero_ascii_digit(ch)) goto stop_before_current;
            state=EXP_DIGITS;--p;break;
        case EXP_DIGITS:
            explicit_exp=1;
            exponent=0;
            while (decimal_digit(c->classification,ch)) {
                exponent=exponent*10u+(uint32_t)((int32_t)(int8_t)ch-'0');
                if ((int32_t)exponent>0x1450) {exponent=0x1451;break;}
                ch=*p++;
            }
            /* Native reclassifies the last examined byte, even when not a digit. */
            while (decimal_digit(c->classification,ch)) ch=*p++;
            goto stop_before_current;
        case BARE_EXP_SIGN:
            if (!allow_markerless_exponent) {--p;goto finished;}
            rollback=p-1;
            if (ch=='+'||ch=='-') {exp_negative=ch=='-';state=EXP_SIGN;break;}
            goto rollback_end;
        default: goto finished;
        }
    }
stop_before_current:
    --p;goto finished;
rollback_end:
    p=rollback;
finished:
    *end=p;
    uint32_t words[3]={0,0,0};
    PharaohCrtScale96Value value={{0}};
    if (!seen) status=4;
    else {
        if (count>24) {
            /* Native rounds the last retained digit itself (index 23),
               NOT the discarded 25th digit. Retained 9 can become 10. */
            if (digits[23]>=5) ++digits[23];
            count=24;++shift;
        }
        if (count) {
            /* The native loop assumes nonzero magnitude (first retained digit nonzero). */
            while (digits[count-1]==0) {--count;++shift;}
            pharaoh_crt_decimal_digits_to_extended96(digits,count,words);
            uint32_t power=(exp_negative?0u-exponent:exponent)+shift;
            if (!explicit_exp) power+=(uint32_t)default_exponent;
            if (!point) power-=(uint32_t)implied_fraction;
            if ((int32_t)power>0x1450) {
                status=2;store32(value.bytes+VALUE_MANTISSA_HIGH,0x80000000u);
                store16(value.bytes+VALUE_SIGN_EXPONENT,0x7fff);
            } else if ((int32_t)power< -0x1450) status=1;
            else {
                for (unsigned i=0;i<3;++i) store32(value.bytes+4*i,words[i]);
                pharaoh_crt_scale_raw96(c->scaling,&value,(int32_t)power,scale_flag);
            }
        }
    }
    /* Preserve native write order (middle, low, sign/exponent, tail). */
    store32(out->bytes+VALUE_MANTISSA_HIGH,load32(value.bytes+VALUE_MANTISSA_HIGH));
    store32(out->bytes+VALUE_MANTISSA_LOW,load32(value.bytes+VALUE_MANTISSA_LOW));
    store16(out->bytes+VALUE_SIGN_EXPONENT,(uint16_t)(load16(value.bytes+VALUE_SIGN_EXPONENT)|sign));
    store16(out->bytes,load16(value.bytes));
    return status;
}
