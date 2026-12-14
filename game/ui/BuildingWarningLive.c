#include "ui/BuildingWarningLive.h"
#include <stddef.h>
_Static_assert(offsetof(BuildingRecord,problemOverlayFlags)==0x100,"warning flags");
static uint32_t Mask(const BuildingRecord *b) {
    return (uint32_t)b->problemOverlayFlags;
}
static void Copy(char *d,const char *s) {while((*d++=*s++)) {}}
static void Append(char *d,const char *s) {while(*d) ++d;Copy(d,s);}
uint32_t BuildingWarningLive(const BuildingWarningContext *c,int32_t id) {
    const BuildingRecord *b=&c->buildings[BuildingFollowLink(c->buildings,id)];
    if(!Mask(b)) return 0;
    TextSelect(c->text,66,b->houseSize?141:142);
    Copy(c->message,c->text->current);Append(c->message,"@L");
    unsigned n=0;uint32_t eax=0;
    for(unsigned i=0;i<14;i++) {
        eax=1u<<i;
        if(Mask(b)&eax) {
            char number[5];unsigned j=0;
            Append(c->message,"@L");++n;
            if(n>=10) number[j++]=(char)('0'+n/10);
            number[j++]=(char)('0'+n%10);number[j++]='.';number[j++]=' ';number[j]=0;
            Append(c->message,number);
            TextSelect(c->text,66,(int32_t)i+143);
            Append(c->message,c->text->current);eax=0;
        }
    }
    /* Final native MOV AL,1 leaves upper bits of last test unchanged. */
    return (eax&0xffffff00u)|1u;
}
