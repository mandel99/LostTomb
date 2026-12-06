#include "pharaoh/ui/building_warning_live.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohBuildingTypeRecord,reserved_100)==0x100,"warning flags");
static uint32_t mask(const PharaohBuildingTypeRecord *b) {
    const uint8_t *p=b->reserved_100;
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static void copy(char *d,const char *s) {while((*d++=*s++)) {}}
static void append(char *d,const char *s) {while(*d) ++d;copy(d,s);}
uint32_t pharaoh_building_warning_live(const PharaohBuildingWarningContext *c,int32_t id) {
    const PharaohBuildingTypeRecord *b=&c->buildings[pharaoh_building_follow_link(c->buildings,id)];
    if(!mask(b)) return 0;
    pharaoh_text_select(c->text,66,b->house_size?141:142);
    copy(c->message,c->text->current);append(c->message,"@L");
    unsigned n=0;uint32_t eax=0;
    for(unsigned i=0;i<14;i++) {
        eax=1u<<i;
        if(mask(b)&eax) {
            char number[5];unsigned j=0;
            append(c->message,"@L");++n;
            if(n>=10) number[j++]=(char)('0'+n/10);
            number[j++]=(char)('0'+n%10);number[j++]='.';number[j++]=' ';number[j]=0;
            append(c->message,number);
            pharaoh_text_select(c->text,66,(int32_t)i+143);
            append(c->message,c->text->current);eax=0;
        }
    }
    /* Final native MOV AL,1 leaves upper bits of last test unchanged. */
    return (eax&0xffffff00u)|1u;
}
