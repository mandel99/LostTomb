#include "pharaoh/runtime/crt_format_extension.h"
#include "pharaoh/runtime/crt_runtime_leaves.h"
#include "pharaoh/core/memory_strings.h"
char *pharaoh_crt_format_scientific(const PharaohCrtDecimalFormatContext *c,const double *value,char *out,int32_t precision,int32_t upper)
{
    PharaohCrtDecimalRecord *r;
    if(*c->reuse) {r=*c->record;pharaoh_crt_move_string_by(out+(r->sign=='-'),precision>0);}
    else {r=c->convert(*value);c->render_digits(out+(r->sign=='-')+(precision>0),(int32_t)((uint32_t)precision+1u),r);}
    char *p=out;
    if(r->sign=='-') *p++='-';
    if(precision>0) { *p=p[1];++p;*p=*c->decimal_separator; }
    p=pharaoh_string_copy(p+precision+(*c->reuse==0),"e+000"); /* 0x005706E8 */
    if(upper) *p='E';
    if(*r->digits!='0') {
        int32_t exp=(int32_t)((uint32_t)r->decimal_position-1u);
        if(exp<0) {exp=(int32_t)(0u-(uint32_t)exp);p[1]='-';}
        if(exp>=100) {p[2]=(char)((uint8_t)p[2]+(uint8_t)(exp/100));exp%=100;}
        if(exp>=10) {p[3]=(char)((uint8_t)p[3]+(uint8_t)(exp/10));exp%=10;}
        p[4]=(char)((uint8_t)p[4]+(uint8_t)exp);
    }
    return out;
}
char *pharaoh_crt_format_fixed(const PharaohCrtDecimalFormatContext *c,const double *value,char *out,int32_t precision)
{
    PharaohCrtDecimalRecord *r;
    if(*c->reuse) {
        r=*c->record;int32_t n=*c->reuse_precision;
        if(n==precision) {char *p=out+n+(r->sign=='-');p[0]='0';p[1]=0;}
    } else {r=c->convert(*value);c->render_digits(out+(r->sign=='-'),(int32_t)((uint32_t)r->decimal_position+(uint32_t)precision),r);}
    char *p=out;
    if(r->sign=='-') *p++='-';
    int32_t pos=r->decimal_position;
    if(pos<=0) {pharaoh_crt_move_string_by(p,1);*p++='0';} else p+=pos;
    if(precision>0) {
        pharaoh_crt_move_string_by(p,1);*p++=*c->decimal_separator;
        pos=r->decimal_position;
        if(pos<0) {
            int32_t n=(int32_t)(0u-(uint32_t)pos);
            if(*c->reuse||n<=precision) precision=n;
            pharaoh_crt_move_string_by(p,(uint32_t)precision);
            pharaoh_memory_set(p,'0',(uint32_t)precision);
        }
    }
    return out;
}
static void add96(uint32_t a[3],const uint32_t b[3])
{
    uint32_t carry=pharaoh_crt_add_u32_with_carry(a[0],b[0],&a[0]);
    if(carry&&pharaoh_crt_add_u32_with_carry(a[1],1,&a[1])) ++a[2];
    if(pharaoh_crt_add_u32_with_carry(a[1],b[1],&a[1])) ++a[2];
    (void)pharaoh_crt_add_u32_with_carry(a[2],b[2],&a[2]);
}
void pharaoh_crt_decimal_digits_to_extended96(const int8_t *digits,uint32_t count,uint32_t words[3])
{
    uint32_t exp=0x404e;
    words[0]=words[1]=words[2]=0;
    for(uint32_t i=0;i<count;i++) {
        uint32_t copy[3]={words[0],words[1],words[2]};
        pharaoh_crt_shift_left_one_96(words);pharaoh_crt_shift_left_one_96(words);
        add96(words,copy);pharaoh_crt_shift_left_one_96(words);
        copy[0]=(uint32_t)(int32_t)digits[i];copy[1]=copy[2]=0;add96(words,copy);
    }
    while(words[2]==0) {
        uint32_t hi=words[1];words[2]=hi>>16;words[1]=(words[0]>>16)|(hi<<16);words[0]<<=16;exp+=0xfff0;
    }
    while(!(words[2]&0x8000)) {pharaoh_crt_shift_left_one_96(words);exp+=0xffff;}
    words[2]=(words[2]&0xffffu)|(exp<<16);
}
