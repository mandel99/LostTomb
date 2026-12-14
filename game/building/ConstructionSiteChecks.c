#include "map/TerrainFlags.h"
#include "building/ConstructionSiteChecks.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
#include "ui/WarningIds.h"
#include "building/BuildingStateIds.h"

_Static_assert(sizeof(GatehouseImagePart)==16 &&
    offsetof(GatehouseImagePart,size)==4 &&
    offsetof(GatehouseImagePart,dy)==8 &&
    offsetof(GatehouseImagePart,dx)==12 &&
    sizeof(ScenarioEvent)==124 &&
    sizeof(CityRecord)==0x49d8,
    "native gatehouse/event/player record strides");

/* Complete prior PlacementSupport C, native004BFF60. Modes other than0/1
 * retain the anchor. Native scans columns before rows (the prior C did not);
 * the two real rectangle queries retain their order and live cursor writes. */
uint8_t GatehouseSiteFits(MapSurfaceContext *surface,
    const GatehouseImagePart parts[4],int32_t x,int32_t y,int32_t mode)
{
    for(int32_t index=0;index<4;++index){
        const GatehouseImagePart *part=&parts[index];
        uint32_t tileX=(uint32_t)x,tileY=(uint32_t)y;
        if(mode==0){tileX+=(uint32_t)part->dx;tileY+=(uint32_t)part->dy;}
        else if(mode==1){tileX+=(uint32_t)part->dy;tileY+=(uint32_t)part->dx;}
        for(int32_t column=0;column<part->size;++column){
            for(int32_t row=0;row<part->size;++row){
                int32_t px=(int32_t)(tileX+(uint32_t)column);
                int32_t py=(int32_t)(tileY+(uint32_t)row);
                if((!part->onRoad||
                    MapEmptyRectangleFits(surface,px,py,1,1,TerrainFlagRoad,0,0))&&
                    !MapEmptyRectangleFits(surface,px,py,1,1,-1,0,0))return 0;
            }
        }
    }
    return 1;
}

/* Complete prior PlacementSupport C, native004C3730. Native table5E00CC
 * matches these128 bytes. Entry-point precedence and signed results matter. */
int32_t TempleComplexCanPlace(const TempleComplexSiteContext *c,
    int32_t x,int32_t y)
{
    static const int32_t origins[4][4][2]={
        {{0,-2},{4,2},{2,4},{-2,0}},
        {{-2,0},{0,-2},{4,2},{2,4}},
        {{2,4},{-2,0},{0,-2},{4,2}},
        {{4,2},{2,4},{-2,0},{0,-2}}
    };
    int32_t view=*c->orientation/2;
    uint32_t baseX=(uint32_t)x+(uint32_t)origins[view][*c->constructionOrientation][0];
    uint32_t baseY=(uint32_t)y+(uint32_t)origins[view][*c->constructionOrientation][1];
    int32_t turn=(*c->constructionOrientation-view+4)%4;
    for(int32_t row=0;row<7;++row){
        for(int32_t column=0;column<13;++column){
            uint32_t px,py,tile,terrain;
            switch(turn){
            case 0:px=baseX+(uint32_t)column;py=baseY+(uint32_t)row;break;
            case 1:px=baseX-(uint32_t)row;py=baseY-(uint32_t)column;break;
            case 2:px=baseX-(uint32_t)column;py=baseY-(uint32_t)row;break;
            default:px=baseX+(uint32_t)row;py=baseY+(uint32_t)column;break;
            }
            tile=(uint32_t)c->map->origin+py*228u+px;
            terrain=c->map->terrain[tile];
            if(c->walkerIds[tile])return -1;
            if(ConstructionAreaHasEntryPoint(c->entryPoints,
                (int32_t)px,(int32_t)py,(int32_t)px,(int32_t)py))return -2;
            if(terrain&TerrainMaskNotClearOrFloodplain)return -1;
        }
    }
    return 1;
}

/* Shared literal row/column scan from the two complete prior C owners.
 * No virtual predicate: the original site mask differs from4E5310 by bit0. */
static uint8_t SiteArea(const MonumentPlacementContext *c,
    uint32_t x,uint32_t y,int32_t size)
{
    *c->currentTile=(uint32_t)*c->origin+y*228u+x;
    for(int32_t row=0;row<size;++row){
        for(int32_t column=0;column<size;++column){
            if(MapGridSizeReachesOutside(c->geometry,
                (int32_t)((uint32_t)*c->worldX+(uint32_t)column+x),
                (int32_t)((uint32_t)*c->worldY+(uint32_t)row+y),3))return 0;
            uint32_t tile=*c->currentTile+c->footprints[row][column].gridOffset;
            if(c->terrain[tile]&TerrainMaskMonumentBlocked)return 0;
        }
    }
    return 1;
}

/* Complete CityFootprintValidation C, native004DEF00. Orientation is read
 * once per part; the actual descriptor provider supplies all116 pieces. */
uint8_t MausoleumCanPlace(const MonumentPlacementContext *c,
    const MausoleumProjectionContext *projection,
    const int32_t *orientation,uint32_t cell)
{
    int32_t relative=(int32_t)(cell-(uint32_t)*c->origin);
    uint32_t x=(uint32_t)(relative%228),y=(uint32_t)(relative/228);
    for(int32_t index=0;index<116;++index){
        MausoleumPartDescriptor part;
        int32_t view=*orientation;
        MausoleumPartDescribe(projection,&part,index,view,view);
        if(!SiteArea(c,x+(uint32_t)part.dx,y+(uint32_t)part.dy,part.size))return 0;
    }
    return 1;
}

/* Complete SunArchitecture50 C, native00541AE0. Descriptor base601DD8,
 * not its size-based overlay601DE0. Every part writes the shared cursor. */
uint8_t SunTempleCanPlace(const MonumentPlacementContext *c,
    const MonumentImagePart parts[100],uint32_t cell)
{
    int32_t relative=(int32_t)(cell-(uint32_t)*c->origin);
    uint32_t x=(uint32_t)(relative%228),y=(uint32_t)(relative/228);
    for(int32_t index=0;index<100;++index){
        if(!SiteArea(c,x+(uint32_t)parts[index].dx,
            y+(uint32_t)parts[index].dy,parts[index].size))return 0;
    }
    return 1;
}

/* Complete MonumentPlacementQueries loop, native00542EE0. Native callers
 * test AL; upper EAX is incidental. A matched incomplete temple skips99 IDs. */
uint8_t SunTempleHasCompleted(ComplexProgressContext *c)
{
    for(int32_t id=1;id<4000;++id){
        const BuildingRecord *building=&c->buildings[id];
        if(building->state==BuildingStateInUse&&building->buildingType==SunTemple){
            if(SunTempleProgress(c,id,NULL)==100)return 1;
            id+=99;
        }
    }
    return 0;
}

/* Complete MapCommitTownWarning C, native004E2E20. Real event iteration and
 * running-event predicate retain ID/search mutations and calendar semantics. */
void ConstructionWarningMilitary(const ConstructionMilitaryWarnings *c,
    int32_t tool)
{
    ScenarioEvent *event;
    if(*c->editorActive==1)return;
    if(!((tool>=TempleComplexOsiris&&tool<=TempleComplexBast)||(tool>=TempleOsiris&&tool<=TempleBast)||(tool>=ShrineOsiris&&tool<=ShrineGod9))){
        switch(tool){
        case Bandstand:case Booth:case SenetHouse:case Pavilion:case Conservatory:case DanceSchool:case JugglerSchool:case PoliceStation:
        case PersonalMansion:case FamilyMansion:case DynastyMansion:case ArchitectPost:case TaxCollector:case Roadblock:case Firehouse:
        case Courthouse:case VillagePalaceUp:case TownPalaceUp:case CityPalace:case Zoo:break;
        default:return;
        }
    }
    event=ScenarioInvasionNext(c->events,*c->eventCount,NULL,false,
        c->invasionSearchFlag,c->currentEventIndex);
    while(event&&!EventIsRunning(event,c->calendar))
        event=ScenarioInvasionNext(c->events,*c->eventCount,event,false,
            c->invasionSearchFlag,c->currentEventIndex);
    if(!event)return;
    if(*c->invasionWarningShown)return;
    if(c->players[*c->currentPlayer].militaryCounts[PlayerCountWarships])return;
    CityWarningPost(c->warnings,WarningWeNoTroopsDefendAgainstImpendingAttack);
}
