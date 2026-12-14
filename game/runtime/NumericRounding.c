#include "runtime/NumericRounding.h"
#include <string.h>



/* 0x0056896E */
uint32_t CrtIncrementBit96(uint32_t words[3],int32_t bitIndex)
{
    int32_t i=bitIndex/32;
    uint32_t mask=UINT32_C(1)<<((31u-(uint32_t)(bitIndex%32))&31u);
    uint32_t carry=CrtAddU32WithCarry(words[i],mask,&words[i]);
    while (--i>=0 && carry) carry=CrtAddU32WithCarry(words[i],1,&words[i]);
    return carry;
}

/* 0x005689C4 */
uint32_t CrtRound96(uint32_t words[3],int32_t bitIndex)
{
    int32_t i=bitIndex/32;
    uint32_t shift=(31u-(uint32_t)(bitIndex%32))&31u;
    uint32_t carry=0;
    if ((words[i]&(UINT32_C(1)<<shift)) && !CrtTailIsZero96(words,(int32_t)((uint32_t)bitIndex+1u)))
        carry=CrtIncrementBit96(words,(int32_t)((uint32_t)bitIndex-1u));
    words[i]&=UINT32_MAX<<shift;
    while (++i<3) words[i]=0;
    return carry;
}

/* 0x00569E2D */
uint32_t CrtAdd96LowFirst(uint32_t destination[3],const uint32_t source[3])
{
    if (CrtAddU32WithCarry(destination[0],source[0],&destination[0])) {
        if (CrtAddU32WithCarry(destination[1],1,&destination[1])) ++destination[2];
    }
    if (CrtAddU32WithCarry(destination[1],source[1],&destination[1])) ++destination[2];
    return CrtAddU32WithCarry(destination[2],source[2],&destination[2]);
}

