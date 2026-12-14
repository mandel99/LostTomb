#include "monuments/PlacementPreviewLive.h"
#include "map/TerrainFlags.h"
#include "monuments/Placement.h"
#include "monuments/MonumentObjects.h"
#include <stddef.h>
#include "building/BuildingTypeIds.h"

_Static_assert(sizeof(MonumentImagePart)==52 &&
    offsetof(MonumentImagePart,kind)==12 && sizeof(MapTileAreaOffset)==8,
    "native monument descriptor and square-offset strides");

void MonumentPlacementBindSurface(MonumentPlacementContext *c,
    const MapSurfaceContext *surface,const int32_t *worldX,const int32_t *worldY)
{
    c->geometry=surface->geometry;c->terrain=surface->map->terrain;
    c->origin=&surface->map->origin;c->currentTile=surface->currentTile;
    c->footprints=surface->footprints;c->worldX=worldX;c->worldY=worldY;
}

/* Actual native004E5310,00401440,00547DE0,004E6620 predicates. */
uint8_t MonumentTileIsFree(const MonumentPlacementObject *self,
    uint32_t terrain,int32_t part)
{
    (void)self;(void)part;
    return (terrain&TerrainMaskPlacementBlocked)==0;
}
uint8_t AbuSimbelTileIsFree(const MonumentPlacementObject *self,
    uint32_t terrain,int32_t part)
{
    uint32_t bits=terrain&TerrainMaskPlacementBlocked;
    return self->parts[part].kind==9?bits==0:bits==0x20000002u;
}
uint8_t RoyalTombTerrainAllowed(const MonumentPlacementObject *self,
    uint32_t terrain,int32_t part)
{
    uint32_t bits=terrain&TerrainMaskPlacementBlocked;
    return (uint32_t)part==*self->specialPart?bits==0:bits==0x20000002u;
}
uint8_t LighthouseTileIsFree(const MonumentPlacementObject *self,
    uint32_t terrain,int32_t part)
{
    uint32_t bits=terrain&TerrainMaskPlacementBlocked;
    (void)self;
    return part==1?bits==0:bits==2;
}

/* Complete shared area algorithm reused from GeneralPlacement. Live globals
 * and part size are reloaded across actual calls, including failed adjacency. */
static uint8_t CheckArea(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,const MonumentImagePart *piece,
    uint32_t index,uint32_t x,uint32_t y,uint8_t accepted)
{
    uint32_t row=0,col,tile,terrain;
    *c->currentTile=(uint32_t)*c->origin+y*228u+x;
    while((int32_t)row<piece->size&&accepted){
        col=0;
        while((int32_t)col<piece->size&&accepted){
            if(MapGridSizeReachesOutside(c->geometry,
                (int32_t)((uint32_t)*c->worldX+col+x),
                (int32_t)((uint32_t)*c->worldY+row+y),3))accepted=0;
            else{
                tile=*c->currentTile+c->footprints[row][col].gridOffset;
                terrain=c->terrain[tile];
                accepted=self->predicate(self,terrain,(int32_t)index);
            }
            ++col;
        }
        ++row;
    }
    return accepted;
}

/* Native004E5330; the original count/index upper EAX is not logical AL. */
uint8_t MonumentPlacementCheck(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell,
    const MonumentImagePart *pieces,int32_t count)
{
    int32_t delta=(int32_t)(cell-(uint32_t)*c->origin);
    uint32_t x=(uint32_t)(delta%228),y=(uint32_t)(delta/228),index=0;
    uint8_t accepted=1;
    if(count<=0)return 1;
    do{
        if(!accepted)break;
        accepted=CheckArea(c,self,pieces,index,(uint32_t)pieces->dx+x,
            (uint32_t)pieces->dy+y,accepted);
        ++index;++pieces;
    }while((int32_t)index<count);
    return accepted;
}

/* Native005463E0. All four real virtual tests execute, including after a hit.
 * A failed special-piece adjacency still writes that piece's current tile. */
uint8_t RoyalTombPlacementCheck(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell,
    const MonumentImagePart *pieces,int32_t count)
{
    static const int32_t neighbors[4]={-228,228,-1,1};
    int32_t delta=(int32_t)(cell-(uint32_t)*c->origin);
    uint32_t x=(uint32_t)(delta%228),y=(uint32_t)(delta/228),index=0,px,py;
    uint8_t accepted=1;
    if(count<=0)return 1;
    do{
        if(!accepted)break;
        px=(uint32_t)pieces->dx+x;py=(uint32_t)pieces->dy+y;
        if(index==*self->specialPart){
            uint32_t side,center,terrain;
            uint8_t adjacent=0,last=0;
            for(side=0;side<4;++side){
                center=(uint32_t)*c->origin+py*228u+px;
                terrain=c->terrain[center+(uint32_t)neighbors[side]];
                last=self->predicate(self,terrain,(int32_t)index);
                if(side<3&&last)adjacent=1;
            }
            if(!last&&!adjacent)accepted=0;
        }
        accepted=CheckArea(c,self,pieces,index,px,py,accepted);
        ++index;++pieces;
    }while((int32_t)index<count);
    return accepted;
}

/* Native00401400; reuse the real shared C query. */
uint8_t AbuSimbelCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell)
{
    return MonumentPlacementCheck(c,self,cell,self->parts,16);
}

/* Native00401430: native scan count is the fixed part count, not4000. */
uint8_t AbuSimbelHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress)
{
    return MonumentObjectHasIncomplete(object,buildings,AbuSimbel,16,progress);
}

/* Native0040D850; reuse the real shared C query. */
uint8_t LibraryCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell)
{
    return MonumentPlacementCheck(c,self,cell,self->parts,25);
}

/* Native0040D880: native scan count is the fixed part count, not4000. */
uint8_t LibraryHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress)
{
    return MonumentObjectHasIncomplete(object,buildings,AlexandriaLibrary,25,progress);
}

/* Native00416F70; reuse the real shared C query. */
uint8_t CaesareumCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell)
{
    return MonumentPlacementCheck(c,self,cell,self->parts,9);
}

/* Native00416FA0: native scan count is the fixed part count, not4000. */
uint8_t CaesareumHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress)
{
    return MonumentObjectHasIncomplete(object,buildings,Caesareum,9,progress);
}

/* Native 0x004E52E0, the base placement object's default: one part at
   object+0x0C. */
uint8_t MonumentBaseCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell)
{
    return MonumentPlacementCheck(c,self,cell,self->parts,1);
}

/* Native 0x004E5320, the base default: building type 0 and no parts. */
uint8_t MonumentBaseHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress)
{
    return MonumentObjectHasIncomplete(object,buildings,BuildingNone,0,progress);
}

/* Native004E65F0; reuse the real shared C query. */
uint8_t LighthouseCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell)
{
    return MonumentPlacementCheck(c,self,cell,self->parts,2);
}

/* Native004E6650: native scan count is the fixed part count, not4000. */
uint8_t LighthouseHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress)
{
    return MonumentObjectHasIncomplete(object,buildings,Lighthouse,2,progress);
}

/* Native005456C0; reuse the real shared C query. */
uint8_t SmallRoyalTombCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell)
{
    return RoyalTombPlacementCheck(c,self,cell,self->parts,167);
}

/* Native00545700: native scan count is the fixed part count, not4000. */
uint8_t SmallRoyalTombHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress)
{
    return MonumentObjectHasIncomplete(object,buildings,SmallRoyalTomb,167,progress);
}

/* Native0054F3F0; reuse the real shared C query. */
uint8_t GrandRoyalTombCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell)
{
    return RoyalTombPlacementCheck(c,self,cell,self->parts,513);
}

/* Native0054F430: native scan count is the fixed part count, not4000. */
uint8_t GrandRoyalTombHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress)
{
    return MonumentObjectHasIncomplete(object,buildings,GrandRoyalTomb,513,progress);
}

/* Native00555E00; reuse the real shared C query. */
uint8_t LargeRoyalTombCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell)
{
    return RoyalTombPlacementCheck(c,self,cell,self->parts,437);
}

/* Native00555E40: native scan count is the fixed part count, not4000. */
uint8_t LargeRoyalTombHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress)
{
    return MonumentObjectHasIncomplete(object,buildings,LargeRoyalTomb,437,progress);
}

/* Native00558B60; reuse the real shared C query. */
uint8_t MediumRoyalTombCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell)
{
    return RoyalTombPlacementCheck(c,self,cell,self->parts,158);
}

/* Native00558BA0: native scan count is the fixed part count, not4000. */
uint8_t MediumRoyalTombHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress)
{
    return MonumentObjectHasIncomplete(object,buildings,MediumRoyalTomb,158,progress);
}

/* Native 0x004E5300, the base preview: the single part at object+0x0C. */
void MonumentBasePreviewLive(const PlacementPreviewLive *c,void *object)
{
    const MonumentObjectHeader *const header=object;
    MonumentPreviewPartsLive(c,object,&header->basePart,1);
}
