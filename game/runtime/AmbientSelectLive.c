#include "runtime/AmbientSelectLive.h"
#define AMB "audio\\ambient\\"
/* 0053B960; filenames and dispatch table read from original PE. */
void AmbientSelectLive(AmbientSelectContext *c){
    if(!*c->enabled||!*c->active)return;
    int32_t best=0,index=-1;
    for(int32_t i=0;i<12;++i)if(c->scores[i]>best){best=c->scores[i];index=i;}
    if(index==*c->current&&DigitalSoundStreamIsPlaying(c->sound,2,c->ops)){
        if(DigitalSoundStreamGetVolume(c->sound,2,c->ops)<100)c->fadeUp(c->user,2);
        return;
    }
    *c->current=index;
    const char *path=0;
    switch(index){
    case 1:{int32_t p=*c->population;path=p<500?AMB "housing1.mp3":p<2000?AMB "housing2.mp3":p<5000?AMB "housing3.mp3":p<8000?AMB "housing4.mp3":AMB "housing5.mp3";break;}
    case 2:path=AMB "industrial.mp3";break; /* the native x87 score/total compare selects the same file either way */
    case 3:case 7:path=AMB "meadow.mp3";break;
    case 4:path=*c->monumentValue<1000?AMB "monument_b.mp3":AMB "monument_f.mp3";break;
    case 6:path=AMB "desert.mp3";break;
    case 8:path=AMB "floodplain.mp3";break;
    case 9:path=AMB "rock.mp3";break;
    case 10:path=AMB "water.mp3";break;
    case 11:path=AMB "vegetation.mp3";break;
    default:break;
    }
    if(path)(void)DigitalSoundStreamPlay(c->sound,path,2,0,c->ops);
    else DigitalSoundStreamClose(c->sound,2,c->ops);
    DigitalSoundStreamSetVolume(c->sound,2,0,c->ops);
}
