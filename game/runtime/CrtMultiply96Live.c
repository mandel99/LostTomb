#include "runtime/CrtMultiply96Live.h"
#include "runtime/CrtNumericBits.h"
#include <string.h>
static uint16_t Half(const uint32_t *p, unsigned n){uint16_t v;memcpy(&v,(const uint8_t *)p+2u*n,2);return v;}
static void PutHalf(uint32_t *p,unsigned n,uint16_t v){memcpy((uint8_t *)p+2u*n,&v,2);}
static uint32_t Word(const uint32_t *p,unsigned byte){uint32_t v;memcpy(&v,(const uint8_t *)p+byte,4);return v;}
static void PutWord(uint32_t *p,unsigned byte,uint32_t v){memcpy((uint8_t *)p+byte,&v,4);}
/* 0x0056A904 */
void CrtMultiplyRaw96Live(uint32_t left[3],const uint32_t right[3]){
    uint32_t product[3]={0,0,0},sticky=0;
    uint16_t le=Half(left,5)&0x7fffu,re=Half(right,5)&0x7fffu;
    uint16_t sign=(Half(left,5)^Half(right,5))&0x8000u;
    uint32_t exponent=(uint32_t)le+re;
    if(le==0x7fff||re==0x7fff||(uint16_t)exponent>0xbffd)goto overflow;
    if((uint16_t)exponent<=0x3fbf)goto zero;
    if(le==0){++exponent;if((left[2]&0x7fffffffu)==0&&left[1]==0&&left[0]==0){PutHalf(left,5,0);return;}}
    if(re==0){++exponent;if((right[2]&0x7fffffffu)==0&&right[1]==0&&right[0]==0)goto zero;}
    /* The native routine omits the four low product diagonals. */
    for(unsigned outer=0;outer<5;++outer){
        for(unsigned inner=0;inner<5-outer;++inner){
            unsigned offset=2*outer;
            uint32_t a=Word(product,offset),b=(uint32_t)Half(left,outer+inner)*Half(right,4-inner),sum;
            uint32_t carry=CrtAddU32WithCarry(a,b,&sum);
            PutWord(product,offset,sum);
            if(carry)PutHalf(product,outer+2,(uint16_t)(Half(product,outer+2)+1u));
        }
    }
    exponent+=0xc002u;
    while((int16_t)exponent>0&&(product[2]&0x80000000u)==0){CrtShiftLeftOne96(product);exponent+=0xffffu;}
    if((int16_t)exponent<=0){
        exponent+=0xffffu;
        if((int16_t)exponent<0){int32_t shifts=-(int32_t)(int16_t)exponent;exponent+=(uint32_t)shifts;
            do{sticky|=product[0]&1u;CrtShiftRightOne96(product);}while(--shifts);
            if(sticky)product[0]|=1u;
        }
    }
    if(Half(product,0)>0x8000u||(product[0]&0x1ffffu)==0x18000u){
        uint32_t a=Word(product,2);PutWord(product,2,a+1u);
        if(a==UINT32_MAX){a=Word(product,6);PutWord(product,6,a+1u);
            if(a==UINT32_MAX){uint16_t h=Half(product,5);if(h==UINT16_MAX){++exponent;PutHalf(product,5,0x8000);}else PutHalf(product,5,(uint16_t)(h+1u));}}
    }
    if((uint16_t)exponent>=0x7fff)goto overflow;
    PutHalf(left,0,Half(product,1));PutWord(left,2,product[1]);PutWord(left,6,product[2]);PutHalf(left,5,(uint16_t)exponent|sign);return;
zero:
    left[2]=0;left[1]=0;left[0]=0;return;
overflow:
    left[1]=0;left[0]=0;left[2]=0x7fff8000u+(sign?0x80000000u:0u);
}
