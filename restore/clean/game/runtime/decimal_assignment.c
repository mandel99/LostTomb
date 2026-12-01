#include "pharaoh/runtime/decimal_assignment.h"
#include <string.h>



/* 0x00568CB7 */
uint32_t pharaoh_crt_parse_double(const PharaohCrtDecimalInputBindings *c,void *destination,const char *text)
{
    uint32_t extended[3];
    c->parse(extended,&text,text,0,0,0,0);
    return c->to_double(extended,destination);
}

/* 0x00568CE4 */
uint32_t pharaoh_crt_parse_float(const PharaohCrtDecimalInputBindings *c,void *destination,const char *text)
{
    uint32_t extended[3];
    c->parse(extended,&text,text,0,0,0,0);
    return c->to_float(extended,destination);
}

/* 0x00564225 */
void pharaoh_crt_assign_float_text(const PharaohCrtDecimalInputBindings *c,int32_t flag,void *destination,const char *text)
{
    uint32_t result[2];
    if (flag) {
        (void)pharaoh_crt_parse_double(c,result,text);
        memcpy(destination,result,4);
        memcpy((uint8_t *)destination+4,result+1,4);
    } else {
        (void)pharaoh_crt_parse_float(c,result,text);
        memcpy(destination,result,4);
    }
}

/* 0x00568D88 */
PharaohCrtDecimalView *pharaoh_crt_format_double_view(const PharaohCrtDecimalOutputBindings *c,const PharaohCrtDoubleBits *value)
{
    PharaohCrtExtended80Bits extended;
    pharaoh_crt_double_to_extended80(&extended,value);
    c->view->status=c->format(&extended,17,0,c->raw);
    c->view->sign=c->raw->sign;
    c->view->exponent=c->raw->exponent;
    c->view->digits=c->raw->digits;
    return c->view;
}

