#include "pharaoh/ui/high_score_store_live.h"
#include "pharaoh/scenario/player_record.h"
_Static_assert(sizeof(PharaohHighScoreRecord)==0x4c && offsetof(PharaohHighScoreRecord,detail)==0x28 && offsetof(PharaohHighScoreRecord,valid)==0x48,"native high score layout");
/* 0x004C5970 */
void pharaoh_high_score_store_live(const PharaohHighScoreStoreLive *c,int32_t index,int32_t arg2,int32_t arg3,int32_t arg4)
{
    const PharaohScenarioPlayerRuntime *p=
        (const PharaohScenarioPlayerRuntime *)(const void *)c->players+(uint32_t)*c->current_player;
    PharaohHighScoreRecord *r=&c->records[index];
    r->detail[0]=p->culture_rating;
    r->difficulty=(int32_t)p->difficulty;
    r->detail[4]=p->treasury;
    r->detail[3]=p->population;
    r->detail[2]=p->kingdom_rating;
    r->mission=index;
    r->valid=1;
    r->unknown_44=arg2;
    /* Original copies the terminator, without clearing the unused tail. */
    size_t count=0; while(c->family[count]) count++; count++;
    uint8_t *dst=(uint8_t *)(void *)r->family;
    for(size_t i=0;i<count;i++) dst[i]=(uint8_t)c->family[i];
    r->detail[1]=p->prosperity_rating;
    r->score=arg3;
    r->detail[5]=arg4;
    c->save(c->save_context,c->records,c->path);
}
