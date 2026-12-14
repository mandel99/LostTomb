#include "runtime/CrtIntegerParseLive.h"
#include <stddef.h>

static uint32_t Classify(const CrtIntegerParseLive *c,uint8_t ch,uint32_t mask)
{
    if (*c->locale->width>1) return CrtClassifyCharacter(c->locale,ch,mask);
    return (*c->locale->characterTable)[ch]&mask;
}
/* 0x00562DE2 */
uint32_t CrtParseIntegerLive(const CrtIntegerParseLive *c,const uint8_t *text,const uint8_t **end,int32_t base,uint32_t flags)
{
    const uint8_t *next=text+1;
    uint8_t ch=*text;
    uint32_t value=0;
    while (Classify(c,ch,8)) ch=*next++;
    if (ch=='-') flags|=2;
    if (ch=='-' || ch=='+') ch=*next++;
    if (base<0 || base==1 || base>36) { if (end) *end=text; return 0; }
    if (base==0) base=ch!='0'?10:(*next=='x'||*next=='X')?16:8;
    if (base==16 && ch=='0' && (*next=='x'||*next=='X')) { ch=next[1]; next+=2; }
    const uint32_t radix=(uint32_t)base;
    const uint32_t cutoff=UINT32_MAX/radix;
    for (;;) {
        uint32_t digit;
        if (Classify(c,ch,4)) digit=(uint32_t)((int32_t)(int8_t)ch-0x30);
        else {
            if (!Classify(c,ch,0x103)) break;
            digit=CrtCharacterUpper(c->locale,(int8_t)ch)-0x37u;
        }
        if (digit>=radix) break;
        flags|=8; /* Native OR precedes the overflow branch. */
        if (value<cutoff || (value==cutoff && digit<=UINT32_MAX%radix)) value=value*radix+digit;
        else flags|=4;
        ch=*next++;
    }
    --next;
    if (!(flags&8)) { if (end) next=text; value=0; }
    else if ((flags&4) || (!(flags&1) && value>((flags&2)?0x80000000u:0x7fffffffu))) {
        *c->errorCode=0x22;
        value=(flags&1)?UINT32_MAX:((flags&2)?0x80000000u:0x7fffffffu);
    }
    if (end) *end=next;
    return (flags&2)?0u-value:value;
}
/* 0x00562DCB; native wrapper leaves full result in EAX. */
uint32_t CrtParseSignedIntegerLive(const CrtIntegerParseLive *c,const uint8_t *text,const uint8_t **end,int32_t base)
{
    return CrtParseIntegerLive(c,text,end,base,0);
}
