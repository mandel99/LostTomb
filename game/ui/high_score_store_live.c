#include "pharaoh/ui/high_score_store_live.h"
_Static_assert(sizeof(PharaohHighScoreRecord)==0x4c && offsetof(PharaohHighScoreRecord,detail)==0x28 && offsetof(PharaohHighScoreRecord,valid)==0x48,"native high score layout");
static int32_t read32(const uint8_t *p,size_t o)
{ uint32_t v=0; for(unsigned i=0;i<4;i++) v|=(uint32_t)p[o+i]<<(8*i); return (int32_t)v; }
/* 0x004C5970 */
void pharaoh_high_score_store_live(const PharaohHighScoreStoreLive *c,int32_t index,int32_t arg2,int32_t arg3,int32_t arg4)
{
    const uint8_t *p=c->players+(size_t)(uint32_t)*c->current_player*0x49d8u;
    PharaohHighScoreRecord *r=&c->records[index];
    r->detail[0]=read32(p,0x42cc);
    r->difficulty=read32(p,0x47a8);
    r->detail[4]=read32(p,0xc);
    r->detail[3]=read32(p,0x24);
    r->detail[2]=read32(p,0x42d8);
    r->mission=index;
    r->valid=1;
    r->unknown_44=arg2;
    /* Original copies the terminator, without clearing the unused tail. */
    size_t count=0; while(c->family[count]) count++; count++;
    uint8_t *dst=(uint8_t *)(void *)r+8;
    for(size_t i=0;i<count;i++) dst[i]=(uint8_t)c->family[i];
    r->detail[1]=read32(p,0x42d0);
    r->score=arg3;
    r->detail[5]=arg4;
    c->save(c->save_context,c->records,c->path);
}
