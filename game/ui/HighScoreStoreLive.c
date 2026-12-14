#include "ui/HighScoreStoreLive.h"
#include "scenario/PlayerRecord.h"
_Static_assert(sizeof(HighScoreRecord)==0x4c && offsetof(HighScoreRecord,detail)==0x28 && offsetof(HighScoreRecord,valid)==0x48,"native high score layout");
/* 0x004C5970 */
void HighScoreStoreLive(const HighScoreStoreLiveState *c,int32_t index,int32_t arg2,int32_t arg3,int32_t arg4)
{
    const ScenarioPlayerRuntime *p=
        (const ScenarioPlayerRuntime *)(const void *)c->players+(uint32_t)*c->currentPlayer;
    HighScoreRecord *r=&c->records[index];
    r->detail[0]=p->cultureRating;
    r->difficulty=(int32_t)p->difficulty;
    r->detail[4]=p->treasury;
    r->detail[3]=p->population;
    r->detail[2]=p->kingdomRating;
    r->mission=index;
    r->valid=1;
    r->unknown44=arg2;
    /* Original copies the terminator, without clearing the unused tail. */
    size_t count=0; while(c->family[count]) count++; count++;
    uint8_t *dst=(uint8_t *)(void *)r->family;
    for(size_t i=0;i<count;i++) dst[i]=(uint8_t)c->family[i];
    r->detail[1]=p->prosperityRating;
    r->score=arg3;
    r->detail[5]=arg4;
    c->save(c->saveContext,c->records,c->path);
}
