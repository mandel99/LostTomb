#include "ui/MonumentProvisionLive.h"
#include "monuments/ProvisionKinds.h"
#include "scenario/PlayerRecord.h"
#include "events/EventQueries.h"
#include "building/BuildingTypeIds.h"
#include "monuments/Definitions.h"

/* PE tables 0052C4B4 and 0052C4DC/0052C4F0/0052C504/0052C518.
 * All four 12-byte selectors are identical. Zero selects the special branch. */
static const uint8_t resourceSkip[30]={0,1,1,1,1,1,1,0,1,0,1,1,0,1,0,1,0,0,0,0,1,1,0,0,0,0,1,0,1,0};
static const uint8_t unitDefault[12]={0,0,0,1,1,1,0,1,1,1,1,0};
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t Mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static const ScenarioPlayerRuntime *Player(const MonumentProvisionLive *c){return (const ScenarioPlayerRuntime *)(const void *)c->players+*c->currentPlayer;}
static int Special(int r){return r>=24 && r<=35 && !unitDefault[r-24];}
static int SingleUnits(int r){return Special(r)||r==10||r==28;}
static int32_t RowY(const MonumentProvisionLive *c,int32_t y){return Add(Add(*c->g->panelY,y),0x42);}
static void Text(const MonumentProvisionLive *c,int group,int entry,int32_t x,int32_t y){
    c->draw->text(c->draw->userData,group,entry,x,y,c->g->fonts[FontHeading],0,*c->g->originX,*c->g->originY);
}
static void Number(const MonumentProvisionLive *c,int32_t value,int32_t x,int32_t y){
    c->draw->number(c->draw->userData,value,0x40,c->numberSuffix,x,y,c->g->fonts[FontHeading],0,*c->g->originX,*c->g->originY);
}
static void TextRect(const MonumentProvisionLive *c,int entry,int row,int font,int dx,int dy){
    c->draw->textRect(c->draw->userData,0xc7,entry,c->buttons[row].rect,font,0,dx,dy,*c->g->originX,*c->g->originY);
}
static void NumberRect(const MonumentProvisionLive *c,int32_t value,const char *suffix,int row,int font,int dy){
    c->numberRect(c->draw->userData,value,0x40,suffix,c->buttons[row].rect,font,0,Add(*c->g->textWidth,8),dy);
}
static void Highlight(const MonumentProvisionLive *c,int row){
    if(*c->g->focus==row+1)c->draw->borderRect(c->draw->userData,0,c->buttons[row].rect,0xf800,0,0);
}
static int CompletedWait(const MonumentProvisionLive *c){return Player(c)->reservedWaitFlag==0 && Player(c)->reservedWaitMonths>=12;}

typedef struct MonumentLine {int32_t message,detail,percent,provided,needed;} MonumentLine;
/* 0052C534: non-pyramid definition subkind dispatch. */
static MonumentLine LocalMonumentLine(const MonumentProvisionLive *c,int slot,int row,const MonumentDefinition *def){
    MonumentLine m={0,0,100,0,0};
    const int32_t started=Player(c)->monumentDefinitionIds[slot];
    if(def->kind==MonumentKindPyramid){
        /* 0052C524: subkind 1,2,3,4 -> 15,5,10,0; default 20. */
        int base=20;
        switch(def->subkind){case PyramidStyleBent:base=15;break;case PyramidStyleMudbrick:base=5;break;case PyramidStyleStepped:base=10;break;case PyramidStylePyramid:base=0;break;default:break;}
        if(!started){m.message=base+14;m.detail=base+15;return m;}
        PyramidProgressReport report;
        PyramidBuildProgressReport(c->pyramid,Player(c)->monumentBuildingIds[slot],&report);
        if(report.percent<100){m.percent=report.percent;m.message=base+16;m.detail=13;Highlight(c,row);}
        else m.message=base+(CompletedWait(c)?17:18);
        return m;
    }
    int subkind=def->subkind;
    int base;
    switch(subkind){
        case MonumentSphinx:base=0x27;break;case MonumentObelisk:base=0x2b;break;case MonumentSunTemple:base=0x2f;break;
        case MonumentPharosLighthouse:base=0x43;break;case MonumentAlexandriaLibrary:base=0x3b;break;case MonumentCaesareum:base=0x3f;break;
        case MonumentSmallRoyalTomb:base=0x4b;break;case MonumentMediumRoyalTomb:base=0x4f;break;case MonumentLargeRoyalTomb:base=0x53;break;
        case MonumentGrandRoyalTomb:base=0x57;break;case MonumentAbuSimbel:base=0x47;break;default:base=0x33;break;
    }
    if(!started){
        m.message=base;m.detail=base+1;
        if(subkind==MonumentObelisk){
            int32_t type=ScenarioMonumentSlotObeliskType(c->definitions,c->goalDefinitions,slot);
            m.needed=type==SmallObelisk?10000:20000;
            m.provided=(int32_t)Player(c)->resourcesStored[Granite];
        }else if(subkind==MonumentSunTemple){m.needed=22000;m.provided=(int32_t)Player(c)->resourcesStored[Sandstone];}
        else if(base==0x33){m.needed=24000;m.provided=(int32_t)Player(c)->resourcesStored[Sandstone];}
        return m;
    }
    int32_t building=Player(c)->monumentBuildingIds[slot];
    int32_t progress;
    switch(subkind){
        case MonumentSphinx:progress=Mul(Player(c)->sphinxStage,100)/16;break;
        case MonumentObelisk:progress=((const uint8_t *)&c->buildings[building])[0x55];break;
        case MonumentSunTemple:progress=SunTempleProgress(c->complex,building,0);break;
        case MonumentPharosLighthouse:progress=LighthouseProgress(c->lighthouse,building,0);break;
        case MonumentAlexandriaLibrary:progress=LibraryProgress(c->library,building,0);break;
        case MonumentCaesareum:progress=CaesareumProgress(c->caesareum,building,0);break;
        case MonumentSmallRoyalTomb:progress=SmallRoyalTombProgress(c->smallTomb,building,0);break;
        case MonumentMediumRoyalTomb:progress=MediumRoyalTombProgress(c->mediumTomb,building,0);break;
        case MonumentLargeRoyalTomb:progress=LargeRoyalTombProgress(c->largeTomb,building,0);break;
        case MonumentGrandRoyalTomb:progress=GrandRoyalTombProgress(c->grandTomb,building,0);break;
        case MonumentAbuSimbel:progress=AbuSimbelProgress(c->buildings,building,0);break;
        default:progress=MausoleumProgress(c->complex,building,0);break;
    }
    if(progress<100){
        m.percent=progress;m.message=base+2;m.detail=13;
        /* Default mausoleum deliberately does not draw this border. */
        if(base!=0x33)Highlight(c,row);
    }else if(base==0x33)m.message=base+(CompletedWait(c)?3:4);
    else m.message=base+3;
    return m;
}

/* 0052B6D0. Native resource rows and monument rows use different counters:
 * the monument list starts at button index five even if more resource rows were drawn. */
void MonumentProvisionDrawLive(const MonumentProvisionLive *c){
    const WindowGlobals *g=c->g;const WindowDrawOperations *o=c->draw;
    if(MonumentCountProvisionKinds(c->required,0)!=0){
        int row=0;int32_t y=0;
        for(int r=1;r<=30;++r){
            if(resourceSkip[r-1]||c->required[r]<=0)continue;
            *g->textWidth=0;
            o->sprite(o->userData,Add(*c->resourceImages,r),Add(*g->panelX,0x28),RowY(c,y));
            int32_t amount=Sub(c->required[r],c->delivered[r]);
            if(!SingleUnits(r))amount=Mul(amount,100);
            o->borderRect(o->userData,0,c->buttons[row].rect,*g->focus==row+1,0,0);
            *g->textWidth=0;
            if(amount!=0)Number(c,amount,Add(*g->panelX,0x3c),RowY(c,y));
            else Text(c,0xc7,2,Add(*g->panelX,0x3c),RowY(c,y));
            int entry=r;
            if(Special(r)||((r==10||r==28)&&amount>1))entry=r+54;
            Text(c,0x17,entry,Add(Add(*g->panelX,*g->textWidth),0x3c),RowY(c,y));
            int32_t stock=(int32_t)Player(c)->resourcesStored[r];
            *g->textWidth=0;
            if(SingleUnits(r))stock/=100;
            Number(c,stock,Add(*g->panelX,0x12c),RowY(c,y));
            if(Special(r))Text(c,0xc7,stock==1?0x39:0x3a,Add(Add(*g->panelX,*g->textWidth),0x12c),RowY(c,y));
            else Text(c,0xc7,1,Add(Add(*g->panelX,*g->textWidth),0x12c),RowY(c,y));
            ++row;y+=0x2a;
        }
    }
    o->innerPanel(o->userData,Add(*g->panelX,0x26),Add(*g->panelY,0x11a),0x23,8,*g->originX,*g->originY);
    int row=5;
    for(int slot=0;slot<3;++slot){
        int def=c->goalDefinitions[slot];
        if(def<=0)continue;
        MonumentLine m=LocalMonumentLine(c,slot,row,&c->definitions[def]);
        int font=g->fonts[FontHeading]; /* captured once after progress and highlight */
        *g->textWidth=0;*c->textHeight=0;
        TextRect(c,m.message,row,font,8,8);
        if(m.percent<100){NumberRect(c,m.percent,c->percentSuffix,row,font,8);TextRect(c,2,row,font,Add(*g->textWidth,8),8);}
        if(m.needed!=0)NumberRect(c,m.needed/100,c->numberSuffix,row,font,8);
        *g->textWidth=0;
        if(m.detail!=0)TextRect(c,m.detail,row,font,8,0x18);
        if(m.needed!=0){
            NumberRect(c,m.provided/100,c->numberSuffix,row,font,0x18);
            /* Native compares raw supplied amount to 100, not its quotient. */
            TextRect(c,m.provided==100?0x39:0x3a,row,font,Add(*g->textWidth,8),0x18);
        }
        ++row;
    }
}
