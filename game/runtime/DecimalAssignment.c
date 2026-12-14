#include "runtime/DecimalAssignment.h"
#include <string.h>



/* 0x00568CB7 */
uint32_t CrtParseDouble(const CrtDecimalInputBindings *c,void *destination,const char *text)
{
    uint32_t extended[3];
    c->parse(extended,&text,text,0,0,0,0);
    return c->toDouble(extended,destination);
}

/* 0x00568CE4 */
uint32_t CrtParseFloat(const CrtDecimalInputBindings *c,void *destination,const char *text)
{
    uint32_t extended[3];
    c->parse(extended,&text,text,0,0,0,0);
    return c->toFloat(extended,destination);
}

/* 0x00564225 */
void CrtAssignFloatText(const CrtDecimalInputBindings *c,int32_t flag,void *destination,const char *text)
{
    uint32_t result[2];
    if (flag) {
        (void)CrtParseDouble(c,result,text);
        memcpy(destination,result,4);
        memcpy((uint8_t *)destination+4,result+1,4);
    } else {
        (void)CrtParseFloat(c,result,text);
        memcpy(destination,result,4);
    }
}

/* 0x00568D88 */
CrtDecimalView *CrtFormatDoubleView(const CrtDecimalOutputBindings *c,const CrtDoubleBits *value)
{
    CrtExtended80Bits extended;
    CrtDoubleToExtended80(&extended,value);
    c->view->status=c->format(&extended,17,0,c->raw);
    c->view->sign=c->raw->sign;
    c->view->exponent=c->raw->exponent;
    c->view->digits=c->raw->digits;
    return c->view;
}

