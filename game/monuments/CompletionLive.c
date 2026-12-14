#include "monuments/CompletionLive.h"
#include "building/BuildingTypeIds.h"
#include "ui/MessageIds.h"
#include "building/BuildingStateIds.h"
#include "scenario/PlayerRecord.h"
/* 0x0046F200 */
void MonumentCheckCompletionLive(const MonumentCompletionContext *c)
{
    static const int16_t pyramidPhrases[5]={0x22b,0x22d,0x229,0x227,0x22f}; /* 0x0046F79C */
    int16_t phrases[15];
    phrases[0]=phrases[1]=phrases[2]=-1;
    for(int32_t id=1;id<4000;++id){
        BuildingTypeRecord *b=&c->buildings[id];
        if(b->state!=BuildingStateInUse)continue;
        int32_t progress,skip=0;
        uint8_t *flag=NULL;
        int16_t phrase=-1;
        int tomb=-1;
        switch(b->buildingType){
        case Pyramid:
            if(PyramidIsComplete(c->buildings,id,c->pyramid) && b->pyramidCompletionShown==0){
                const uint32_t style=(uint32_t)*c->pyramidStyle-1u;
                if(style<5){phrases[0]=pyramidPhrases[style];phrases[1]=(int16_t)(phrases[0]-1);}
                b->pyramidCompletionShown=1;goto post;
            }
            id+=(*c->pyramidStyle==5?c->mastabaParts:c->pyramidParts)[b->pyramidSizeVariant]-1;
            continue;
        case SmallObelisk:case LargeObelisk:
            if(b->pyramidWorkPhase==100 && b->pyramidCompletionShown==0){b->pyramidCompletionShown=1;phrase=0x233;goto setPhrases;}
            continue;
        case Sphinx:{
            CityRecord *p=&c->players[*c->currentPlayer];
            if(p->sphinxStage>=16 && p->sphinxCompletionShown==0){p->sphinxCompletionShown=1;phrase=0x231;goto setPhrases;}
            continue;
        }
        case SunTemple:progress=SunTempleProgress(c->complex,id,0);flag=&b->complexCompletionShown;skip=99;phrase=0x235;break;
        case Mausoleum:progress=MausoleumProgress(c->complex,id,0);flag=&b->mausoleumCompletionShown;skip=115;phrase=0x23f;break;
        case AlexandriaLibrary:progress=LibraryProgress(c->library,id,0);flag=&b->complexCompletionShown;skip=24;phrase=0x237;break;
        case Caesareum:progress=CaesareumProgress(c->caesareum,id,0);flag=&b->complexCompletionShown;skip=8;phrase=0x23b;break;
        case Lighthouse:progress=LighthouseProgress(c->lighthouse,id,0);flag=&b->complexCompletionShown;skip=1;phrase=0x23d;break;
        case AbuSimbel:progress=AbuSimbelProgress(c->buildings,id,0);flag=&b->abuSimbelCompletionShown;skip=15;phrase=0x239;break;
        case SmallRoyalTomb:progress=SmallRoyalTombProgress(c->tombs[0],id,0);flag=&b->royalTombCompletionShown;skip=166;phrase=0x241;tomb=0;break;
        case MediumRoyalTomb:progress=MediumRoyalTombProgress(c->tombs[1],id,0);flag=&b->royalTombCompletionShown;skip=157;phrase=0x243;tomb=1;break;
        case LargeRoyalTomb:progress=LargeRoyalTombProgress(c->tombs[2],id,0);flag=&b->royalTombCompletionShown;skip=436;phrase=0x245;tomb=2;break;
        case GrandRoyalTomb:progress=GrandRoyalTombProgress(c->tombs[3],id,0);flag=&b->royalTombCompletionShown;skip=512;phrase=0x247;tomb=3;break;
        default:continue;
        }
        if(progress>=100 && (tomb!=0 || b->serialNumber>=-1) && *flag==0){
            if(tomb>=0){CityRefreshTombOverlay(c->overlay);MapRefreshAllTiles(c->surface);}
            *flag=1;
            goto setPhrases;
        }
        id+=skip;
        continue;
setPhrases:
        phrases[0]=phrase;phrases[1]=(int16_t)(phrase-1);
post:
        *c->event54Popup=1;
        CityMessagePost(c->message,MessageMonumentComplete,UINT32_MAX,0,phrases,0);
        return;
    }
}
