#include "pharaoh/runtime/command_line_tail_live.h"
/* 0x0056793C */
uint8_t *pharaoh_crt_command_line_tail(const PharaohCommandLineTailLive *c)
{
    if(!*c->initialized) c->initialize_multibyte(c->user);
    uint8_t *p=*c->command_line;
    if(*p=='"') {
        for(;;) {
            uint8_t ch=*++p;
            if(ch=='"' || ch==0) break;
            if(pharaoh_crt_is_multibyte_lead_byte(c->multibyte,ch)) ++p;
        }
        if(*p=='"') ++p;
    } else {
        while(*p>0x20u) ++p;
    }
    while(*p!=0 && *p<=0x20u) ++p;
    return p;
}
