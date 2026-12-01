#include "pharaoh/runtime/numeric_rounding.h"
#include <string.h>



/* 0x0056896E */
uint32_t pharaoh_crt_increment_bit_96(uint32_t words[3],int32_t bit_index)
{
    int32_t i=bit_index/32;
    uint32_t mask=UINT32_C(1)<<((31u-(uint32_t)(bit_index%32))&31u);
    uint32_t carry=pharaoh_crt_add_u32_with_carry(words[i],mask,&words[i]);
    while (--i>=0 && carry) carry=pharaoh_crt_add_u32_with_carry(words[i],1,&words[i]);
    return carry;
}

/* 0x005689C4 */
uint32_t pharaoh_crt_round_96(uint32_t words[3],int32_t bit_index)
{
    int32_t i=bit_index/32;
    uint32_t shift=(31u-(uint32_t)(bit_index%32))&31u;
    uint32_t carry=0;
    if ((words[i]&(UINT32_C(1)<<shift)) && !pharaoh_crt_tail_is_zero_96(words,(int32_t)((uint32_t)bit_index+1u)))
        carry=pharaoh_crt_increment_bit_96(words,(int32_t)((uint32_t)bit_index-1u));
    words[i]&=UINT32_MAX<<shift;
    while (++i<3) words[i]=0;
    return carry;
}

/* 0x00569E2D */
uint32_t pharaoh_crt_add_96_low_first(uint32_t destination[3],const uint32_t source[3])
{
    if (pharaoh_crt_add_u32_with_carry(destination[0],source[0],&destination[0])) {
        if (pharaoh_crt_add_u32_with_carry(destination[1],1,&destination[1])) ++destination[2];
    }
    if (pharaoh_crt_add_u32_with_carry(destination[1],source[1],&destination[1])) ++destination[2];
    return pharaoh_crt_add_u32_with_carry(destination[2],source[2],&destination[2]);
}

