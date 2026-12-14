#include "runtime/CrtDecimalOperationsLive.h"
#include "core/MemoryStrings.h"
/* 0x00568D11 */
void CrtRoundDecimalLive(char *out,int32_t precision,CrtDecimalLive *record)
{
    const char *digits=record->digits;
    char *cursor=out+1;
    *out='0';
    for (int32_t n=0;n<precision;++n) { char ch=*digits; if (ch) ++digits; else ch='0'; *cursor++=ch; }
    *cursor=0;
    if (precision>=0 && (int8_t)*digits>=0x35) {
        while (*--cursor=='9') *cursor='0';
        *cursor=(char)((uint8_t)*cursor+1u);
    }
    if (*out=='1') record->exponent=(int32_t)((uint32_t)record->exponent+1u);
    else (void)MemoryMoveCrt00562880(out,out+1,StringLength(out+1)+1u);
}
/* 0x00564445; decoder accepts the binary64 value, not x87 exception flags. */
char *CrtFormatGeneralLive(const CrtDecimalFormatLive *c,const double *value,char *buffer,int32_t precision,int32_t capitals)
{
    CrtDecimalLive *record=c->decode(*value);
    *c->decimal=record;
    *c->exponent=(int32_t)((uint32_t)record->exponent-1u);
    char *digits=buffer+(record->sign=='-');
    CrtRoundDecimalLive(digits,precision,record);
    record=*c->decimal;
    uint8_t rounded=(uint8_t)(*c->exponent<(int32_t)((uint32_t)record->exponent-1u));
    *c->rounded=rounded;
    int32_t exponent=(int32_t)((uint32_t)record->exponent-1u);
    *c->exponent=exponent;
    if (exponent< -4 || exponent>=precision) return c->exponential(value,buffer,precision,capitals);
    if (rounded) { char *cursor=digits; while (*cursor++) {} cursor[-2]=0; }
    return c->fixed(value,buffer,precision);
}
/* 0x00564165 */
void CrtInsertDecimalPointLive(const CrtDecimalInsertLive *c,char *text)
{
    if (c->lower((int8_t)*text)!='e') {
        int32_t digit;
        do {
            ++text;
            const int32_t ch=(int8_t)*text;
            if (*c->localeWidth>1) digit=c->classify(ch,4);
            else digit=(*c->attributes)[ch]&4;
        } while (digit!=0);
    }
    uint8_t saved=(uint8_t)*text;
    *text=(char)*c->decimalPoint;
    do { ++text; const uint8_t next=(uint8_t)*text; *text=(char)saved; saved=next; } while (*text);
}
