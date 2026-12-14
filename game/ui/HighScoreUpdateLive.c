#include "ui/HighScoreUpdateLive.h"
_Static_assert(sizeof(HighScoreRecord)==76,"native stride");
/* 004C5A40 */
void HighScoreUpdateLive(HighScoreUpdateContext *c){
    *c->status=0;if(*c->disabled)return;
    uint32_t difference=(uint32_t)(int32_t)*c->startYear-(uint32_t)*c->year;
    if(difference&0x80000000u)difference=0u-difference;
    int32_t months=(int32_t)(difference*12u+(uint32_t)*c->month);
    int32_t score=c->score(c->user,months),count=c->count(c->user);
    if(*c->oneShot){*c->oneShot=0;*c->status=1;return;}
    (void)HighScoresRead(c->scores,c->operations,"save\\highscore.jas");
    int32_t index=*c->mission;
    if(!c->scores->records[index].valid){*c->status=2;c->update(c->user,index,count,score,months);}
    else{
        int same=c->compare(c->user,c->scores->records[index].family,c->family)==0;
        index=*c->mission;
        HighScoreRecord *r=&c->scores->records[index];
        if(r->score>=score)*c->status=same?3:6;
        else{
            *c->status=same?4:5;
            if(!same){size_t i=0;do{c->previousFamily[i]=r->family[i];}while(r->family[i++]);}
            c->update(c->user,index,count,score,months);
        }
    }
    index=*c->mission;
    if(c->baseline[index].score<score)c->updateBaseline(c->user,index,count,score,months);
}
