#include "ui/PopulationAdvisorLive.h"
#include <stdint.h>
#include "scenario/PlayerRecord.h"
static int32_t Add(int32_t X,int32_t Y){return (int32_t)((uint32_t)X+(uint32_t)Y);}
static const ScenarioPlayerRuntime *Player(const PopulationAdvisorLive *c){
    return (const ScenarioPlayerRuntime *)(const void *)c->players+*c->currentPlayer;
}
static int32_t X(const PopulationAdvisorLive *c,int32_t off){return Add(*c->g->panelX,off);}
static int32_t Y(const PopulationAdvisorLive *c,int32_t off){return Add(*c->g->panelY,off);}
static void Text(const PopulationAdvisorLive *c,int32_t group,int32_t entry,int32_t dx,int32_t dy,int32_t font){
    const WindowGlobals *g=c->g;const WindowDrawOperations *o=c->draw;
    o->text(o->userData,group,entry,X(c,dx),Y(c,dy),font,0,*g->originX,*g->originY);
}
static void Label(const PopulationAdvisorLive *c,int32_t entry,int32_t dx,int32_t dy,int32_t width){
    const WindowGlobals *g=c->g;const WindowDrawOperations *o=c->draw;
    o->centered(o->userData,0x37,entry,X(c,dx),Y(c,dy),width,g->fonts[FontNormal],0,*g->originX,*g->originY);
}
static void Number(const PopulationAdvisorLive *c,int32_t value,int32_t dx,int32_t dy,int32_t font){
    const WindowGlobals *g=c->g;const WindowDrawOperations *o=c->draw;
    o->number(o->userData,value,0x40,c->suffix,X(c,dx),Y(c,dy),font,0,*g->originX,*g->originY);
}
static void Amount(const PopulationAdvisorLive *c,int32_t entry,int32_t value,int32_t dx,int32_t dy){
    c->amount(c->user,8,entry,value,X(c,dx),Y(c,dy),c->g->fonts[FontHeading],0);
}
static void Graph(const PopulationAdvisorLive *c,int32_t kind,int32_t large,int32_t dx,int32_t dy){
    void *u=c->user;
    if(kind==0)c->graphAge(u,large,X(c,dx),Y(c,dy));
    else if(kind==1)c->graphCensus(u,large,X(c,dx),Y(c,dy));
    else c->graphHistory(u,large,X(c,dx),Y(c,dy));
}
static void MigrationDetail(const PopulationAdvisorLive *c){
    const WindowGlobals *g=c->g;
    /* Native performs six separate checks, so the callback can change the reason. */
    static const int32_t entries[]={0x15,0x16,0x17,0x18,0x20,0x21};
    for(int i=0;i<6;i++)if(Player(c)->noImmigrationCause==i)Text(c,0x37,entries[i],Add(0x4b,*g->textWidth),0x18c,g->fonts[FontHeading]);
}
void PopulationAdvisorDrawLive(const PopulationAdvisorLive *c){
    const WindowGlobals *g=c->g;const WindowDrawOperations *o=c->draw;void *u=o->userData;
    int32_t ox=*g->originX,oy=*g->originY,gap=(int32_t)(5u-(uint32_t)*g->openTicks);
    *g->panelX=ox;*g->panelY=oy;*g->panelWidth=40;*g->panelHeight=27;
    if(gap>=5)return;
    if(gap>0){o->rect(u,Add(ox,16*gap),Add(oy,8*gap),(40-2*gap)*16,(27-2*gap)*16,0);return;}
    o->panel(u,ox,oy,40,27);
    o->sprite(u,Add(*c->portrait,5),X(c,10),Y(c,10));
    int32_t mode=*c->mode;
    if(mode>=0)Text(c,0x37,mode<2?0:mode<4?1:2,60,12,g->fonts[FontTitle]);
    o->sprite(u,Add(*c->graphBackground,14),X(c,56),Y(c,60));
    o->border(u,0,X(c,501),Y(c,60),106,57,0,*g->originX,*g->originY);
    o->border(u,0,X(c,501),Y(c,160),106,57,0,*g->originX,*g->originY);
    mode=*c->mode;
    if(mode>=0&&mode<6){
        /* Three graph callbacks, all six orderings; main graph caption uses 6..8. */
        static const uint8_t order[6][3]={{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}};
        static const uint8_t captions[6][3]={{6,4,5},{6,5,4},{7,3,5},{7,5,3},{8,3,4},{8,4,3}};
        Label(c,captions[mode][0],60,280,400);Label(c,captions[mode][1],504,120,100);Label(c,captions[mode][2],504,220,100);
        Graph(c,order[mode][0],1,64,64);Graph(c,order[mode][1],0,505,63);Graph(c,order[mode][2],0,505,163);
    }
    o->innerPanel(u,X(c,48),Y(c,305),34,7,*g->originX,*g->originY);
    static const int32_t bulletY[]={0x136,0x158,0x16a,0x17c,0x18e};
    for(unsigned i=0;i<sizeof bulletY/sizeof bulletY[0];i++)o->sprite(u,*c->bullet,X(c,56),Y(c,bulletY[i]));
    int32_t ratio=0;
    if(Player(c)->population!=0){
        int32_t numerator=(int32_t)((uint32_t)c->foodSupply(c->user)*100u),denominator=Player(c)->population;
        if(denominator==0||(numerator==INT32_MIN&&denominator==-1)){c->divideFault(c->user);return;}
        ratio=numerator/denominator;
    }
    int32_t supply=c->foodSupply(c->user),font=g->fonts[FontF94],entry;
    if(ratio>150)entry=0x33;else if(ratio>110)entry=0x30;else if(ratio>95)entry=0x2d;
    else if(ratio>85)entry=0x2a;else if(ratio>70){entry=0x27;font=g->fonts[FontHeading];}
    else{entry=0x24;font=g->fonts[FontHighlight];}
    int32_t delta=Player(c)->migrationPercentage;if(delta<0)entry++;else if(delta>0)entry+=2;
    *g->textWidth=0;Text(c,0x37,0x22,75,0x134,g->fonts[FontF94]);
    Number(c,supply,Add(75,*g->textWidth),0x134,g->fonts[FontF94]);
    Text(c,0x37,0x23,Add(75,*g->textWidth),0x134,g->fonts[FontF94]);
    Text(c,0x37,entry,75,0x144,font);
    if(*c->scenarioNoFood!=0)Text(c,0x37,0xb,75,0x156,g->fonts[FontHeading]);
    else{
        *g->textWidth=0;Amount(c,6,(int32_t)Player(c)->staffedGranaries,75,0x156);
        int32_t food=(int32_t)Player(c)->foodMonths;
        if(food>0){Text(c,0x37,0xc,Add(75,*g->textWidth),0x156,g->fonts[FontHeading]);Amount(c,4,(int32_t)Player(c)->foodMonths,Add(75,*g->textWidth),0x156);}
        else{int32_t workers=(int32_t)Player(c)->foodStoredTotal;entry=workers>Player(c)->foodMonthlyNeed/2?0xd:workers<=0?0xe:0xf;Text(c,0x37,entry,Add(75,*g->textWidth),0x156,g->fonts[FontHeading]);}
    }
    int32_t pop=Player(c)->roomInHouses;*g->textWidth=0;
    Text(c,0x37,0x10,75,0x168,g->fonts[FontHeading]);Number(c,pop,Add(75,*g->textWidth),0x168,g->fonts[FontHeading]);
    Text(c,0x37,0x11,Add(75,*g->textWidth),0x168,g->fonts[FontHeading]);
    int32_t migration=Player(c)->migrationState;
    if(migration==0){
        *g->textWidth=0;
        if(Add(Player(c)->kingdomSoldiersPresent,Player(c)->enemyPresenceTicks)>3){Text(c,0x37,0x1a,75,0x17a,g->fonts[FontHeading]);*g->textWidth=0;Text(c,0x3d,0x2b,75,0x18c,g->fonts[FontHeading]);return;}
        int32_t count=Player(c)->migrationNewcomers;
        if(count>4){Text(c,0x37,0x19,75,0x17a,g->fonts[FontHeading]);*g->textWidth=0;Number(c,Player(c)->migrationNewcomers,75,0x18c,g->fonts[FontHeading]);Text(c,0x37,0x12,Add(75,*g->textWidth),0x18c,g->fonts[FontHeading]);return;}
        if(Player(c)->refusedImmigrantsToday!=0||Player(c)->roomInHouses<1){Text(c,0x37,0x19,75,0x17a,g->fonts[FontHeading]);*g->textWidth=0;Text(c,0x37,0x14,75,0x18c,g->fonts[FontHeading]);return;}
        if(Player(c)->migrationPercentage>79){Text(c,0x37,0x19,75,0x17a,g->fonts[FontHeading]);*g->textWidth=0;Number(c,Player(c)->migrationNewcomers,75,0x18c,g->fonts[FontHeading]);Text(c,0x37,Player(c)->migrationNewcomers==1?0x13:0x12,Add(75,*g->textWidth),0x18c,g->fonts[FontHeading]);return;}
        Text(c,0x37,0x1a,75,0x17a,g->fonts[FontHeading]);*g->textWidth=0;MigrationDetail(c);
    }else if(migration==1){Text(c,0x37,0x1a,75,0x17a,g->fonts[FontHeading]);MigrationDetail(c);}
    else c->multiline(c->user,0x37,migration==2?0x1e:0x1f,X(c,75),Y(c,0x17a),496,g->fonts[FontHeading],0,*g->originX,*g->originY);
}
