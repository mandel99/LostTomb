#include "pharaoh/runtime/crt_multiply96_live.h"
#include "pharaoh/runtime/crt_numeric_bits.h"
#include <string.h>
static uint16_t half(const uint32_t *p, unsigned n){uint16_t v;memcpy(&v,(const uint8_t *)p+2u*n,2);return v;}
static void put_half(uint32_t *p,unsigned n,uint16_t v){memcpy((uint8_t *)p+2u*n,&v,2);}
static uint32_t word(const uint32_t *p,unsigned byte){uint32_t v;memcpy(&v,(const uint8_t *)p+byte,4);return v;}
static void put_word(uint32_t *p,unsigned byte,uint32_t v){memcpy((uint8_t *)p+byte,&v,4);}
/* 0x0056A904 */
void pharaoh_crt_multiply_raw96_live(uint32_t left[3],const uint32_t right[3]){
    uint32_t product[3]={0,0,0},sticky=0;
    uint16_t le=half(left,5)&0x7fffu,re=half(right,5)&0x7fffu;
    uint16_t sign=(half(left,5)^half(right,5))&0x8000u;
    uint32_t exponent=(uint32_t)le+re;
    if(le==0x7fff||re==0x7fff||(uint16_t)exponent>0xbffd)goto overflow;
    if((uint16_t)exponent<=0x3fbf)goto zero;
    if(le==0){++exponent;if((left[2]&0x7fffffffu)==0&&left[1]==0&&left[0]==0){put_half(left,5,0);return;}}
    if(re==0){++exponent;if((right[2]&0x7fffffffu)==0&&right[1]==0&&right[0]==0)goto zero;}
    /* The native routine omits the four low product diagonals. */
    for(unsigned outer=0;outer<5;++outer){
        for(unsigned inner=0;inner<5-outer;++inner){
            unsigned offset=2*outer;
            uint32_t a=word(product,offset),b=(uint32_t)half(left,outer+inner)*half(right,4-inner),sum;
            uint32_t carry=pharaoh_crt_add_u32_with_carry(a,b,&sum);
            put_word(product,offset,sum);
            if(carry)put_half(product,outer+2,(uint16_t)(half(product,outer+2)+1u));
        }
    }
    exponent+=0xc002u;
    while((int16_t)exponent>0&&(product[2]&0x80000000u)==0){pharaoh_crt_shift_left_one_96(product);exponent+=0xffffu;}
    if((int16_t)exponent<=0){
        exponent+=0xffffu;
        if((int16_t)exponent<0){int32_t shifts=-(int32_t)(int16_t)exponent;exponent+=(uint32_t)shifts;
            do{sticky|=product[0]&1u;pharaoh_crt_shift_right_one_96(product);}while(--shifts);
            if(sticky)product[0]|=1u;
        }
    }
    if(half(product,0)>0x8000u||(product[0]&0x1ffffu)==0x18000u){
        uint32_t a=word(product,2);put_word(product,2,a+1u);
        if(a==UINT32_MAX){a=word(product,6);put_word(product,6,a+1u);
            if(a==UINT32_MAX){uint16_t h=half(product,5);if(h==UINT16_MAX){++exponent;put_half(product,5,0x8000);}else put_half(product,5,(uint16_t)(h+1u));}}
    }
    if((uint16_t)exponent>=0x7fff)goto overflow;
    put_half(left,0,half(product,1));put_word(left,2,product[1]);put_word(left,6,product[2]);put_half(left,5,(uint16_t)exponent|sign);return;
zero:
    left[2]=0;left[1]=0;left[0]=0;return;
overflow:
    left[1]=0;left[0]=0;left[2]=0x7fff8000u+(sign?0x80000000u:0u);
}
