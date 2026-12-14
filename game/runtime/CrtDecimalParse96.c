#include "runtime/CrtDecimalParse96.h"
#include "runtime/CrtFormatExtension.h"

_Static_assert(sizeof(CrtScale96Value)==12,"native 96-bit value");
/* The 12-byte value: a 16-bit tail, the 64-bit mantissa (low and high
   DWORDs) and the sign/exponent WORD. */
enum { ValueMantissaLow = 2, ValueMantissaHigh = 6, ValueSignExponent = 10 };
static int DecimalDigit(const CrtLocaleCaseContext *c,uint8_t ch)
{
    if (*c->width>1) return CrtClassifyCharacter(c,ch,4)!=0;
    return ((*c->characterTable)[ch]&4u)!=0;
}
static int NonzeroAsciiDigit(uint8_t ch) {return ch>='1'&&ch<='9';}
static int ExponentLetter(uint8_t ch) {return ch=='D'||ch=='E'||ch=='d'||ch=='e';}
static void Store16(uint8_t *p,uint16_t v) {p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void Store32(uint8_t *p,uint32_t v) {Store16(p,(uint16_t)v);Store16(p+2,(uint16_t)(v>>16));}
static uint16_t Load16(const uint8_t *p) {return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));}
static uint32_t Load32(const uint8_t *p) {return (uint32_t)Load16(p)|((uint32_t)Load16(p+2)<<16);}

/* 0x00569FAD: parser state numbers follow the native jump table. */
uint32_t CrtParseDecimal96(const CrtDecimalParse96Context *c,
    CrtScale96Value *out,const uint8_t **end,const uint8_t *input,
    int32_t scaleFlag,int32_t defaultExponent,int32_t impliedFraction,
    int32_t allowMarkerlessExponent)
{
    enum {Start,LeadingZero,SignedStart,Integer,Fraction,PointOnly,
          ExpMark,ExpSign,ExpZero,ExpDigits,Stop,BareExpSign};
    const uint8_t *p=input,*rollback=input;
    int state=Start,seen=0,point=0,explicitExp=0,expNegative=0;
    uint16_t sign=0;
    uint32_t shift=0,count=0,exponent=0,status=0;
    int8_t digits[25];
    uint8_t ch;
    while (*p==' '||*p=='\t'||*p=='\n'||*p=='\r') ++p;
    for (;;) {
        ch=*p++;
        switch (state) {
        case Start:
        case SignedStart:
            if (NonzeroAsciiDigit(ch)) {state=Integer;--p;break;}
            if (ch==*c->decimalSeparator) {state=PointOnly;break;}
            if (state==Start&&(ch=='+'||ch=='-')) {
                sign=ch=='-'?0x8000:0;state=SignedStart;break;
            }
            if (ch=='0') {state=LeadingZero;break;}
            if (state==Start) goto stopBeforeCurrent;
            goto rollbackEnd;
        case LeadingZero:
            seen=1;
            if (NonzeroAsciiDigit(ch)) {state=Integer;--p;break;}
            if (ch==*c->decimalSeparator) {state=Fraction;break;}
            if (ch=='0') break;
            goto mantissaSuffix;
        case Integer:
            seen=1;
            while (DecimalDigit(c->classification,ch)) {
                if (count<25) digits[count++]=(int8_t)(uint8_t)(ch-'0');
                else ++shift;
                ch=*p++;
            }
            if (ch==*c->decimalSeparator) {state=Fraction;break;}
            goto mantissaSuffix;
        case Fraction:
            seen=point=1;
            if (count==0) while (ch=='0') {--shift;ch=*p++;}
            while (DecimalDigit(c->classification,ch)) {
                if (count<25) {digits[count++]=(int8_t)(uint8_t)(ch-'0');--shift;}
                ch=*p++;
            }
        mantissaSuffix:
            if (ch=='+'||ch=='-') {state=BareExpSign;--p;break;}
            if (ExponentLetter(ch)) {state=ExpMark;break;}
            goto stopBeforeCurrent;
        case PointOnly:
            point=1;
            if (!DecimalDigit(c->classification,ch)) goto rollbackEnd;
            state=Fraction;--p;break;
        case ExpMark:
            rollback=p-2;
            if (ch=='+'||ch=='-') {expNegative=ch=='-';state=ExpSign;break;}
            if (ch=='0') {state=ExpZero;break;}
            if (!NonzeroAsciiDigit(ch)) goto rollbackEnd;
            state=ExpDigits;--p;break;
        case ExpSign:
            if (ch=='0') {state=ExpZero;break;}
            if (!NonzeroAsciiDigit(ch)) goto rollbackEnd;
            state=ExpDigits;--p;break;
        case ExpZero:
            explicitExp=1;
            while (ch=='0') ch=*p++;
            if (!NonzeroAsciiDigit(ch)) goto stopBeforeCurrent;
            state=ExpDigits;--p;break;
        case ExpDigits:
            explicitExp=1;
            exponent=0;
            while (DecimalDigit(c->classification,ch)) {
                exponent=exponent*10u+(uint32_t)((int32_t)(int8_t)ch-'0');
                if ((int32_t)exponent>0x1450) {exponent=0x1451;break;}
                ch=*p++;
            }
            /* Native reclassifies the last examined byte, even when not a digit. */
            while (DecimalDigit(c->classification,ch)) ch=*p++;
            goto stopBeforeCurrent;
        case BareExpSign:
            if (!allowMarkerlessExponent) {--p;goto finished;}
            rollback=p-1;
            if (ch=='+'||ch=='-') {expNegative=ch=='-';state=ExpSign;break;}
            goto rollbackEnd;
        default: goto finished;
        }
    }
stopBeforeCurrent:
    --p;goto finished;
rollbackEnd:
    p=rollback;
finished:
    *end=p;
    uint32_t words[3]={0,0,0};
    CrtScale96Value value={{0}};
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
            CrtDecimalDigitsToExtended96(digits,count,words);
            uint32_t power=(expNegative?0u-exponent:exponent)+shift;
            if (!explicitExp) power+=(uint32_t)defaultExponent;
            if (!point) power-=(uint32_t)impliedFraction;
            if ((int32_t)power>0x1450) {
                status=2;Store32(value.bytes+ValueMantissaHigh,0x80000000u);
                Store16(value.bytes+ValueSignExponent,0x7fff);
            } else if ((int32_t)power< -0x1450) status=1;
            else {
                for (unsigned i=0;i<3;++i) Store32(value.bytes+4*i,words[i]);
                CrtScaleRaw96(c->scaling,&value,(int32_t)power,scaleFlag);
            }
        }
    }
    /* Preserve native write order (middle, low, sign/exponent, tail). */
    Store32(out->bytes+ValueMantissaHigh,Load32(value.bytes+ValueMantissaHigh));
    Store32(out->bytes+ValueMantissaLow,Load32(value.bytes+ValueMantissaLow));
    Store16(out->bytes+ValueSignExponent,(uint16_t)(Load16(value.bytes+ValueSignExponent)|sign));
    Store16(out->bytes,Load16(value.bytes));
    return status;
}
