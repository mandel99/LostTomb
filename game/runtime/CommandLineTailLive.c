#include "runtime/CommandLineTailLive.h"
/* 0x0056793C */
uint8_t *CrtCommandLineTail(const CommandLineTailLive *c)
{
    if(!*c->initialized) c->initializeMultibyte(c->user);
    uint8_t *p=*c->commandLine;
    if(*p=='"') {
        for(;;) {
            uint8_t ch=*++p;
            if(ch=='"' || ch==0) break;
            if(CrtIsMultibyteLeadByte(c->multibyte,ch)) ++p;
        }
        if(*p=='"') ++p;
    } else {
        while(*p>0x20u) ++p;
    }
    while(*p!=0 && *p<=0x20u) ++p;
    return p;
}
