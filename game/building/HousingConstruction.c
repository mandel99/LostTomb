#include "map/FootprintFlags.h"
#include "map/TerrainFlags.h"
#include "building/HousingConstruction.h"
#include "building/ConstructionCommitSupport.h"
#include "map/SurfaceQueries.h"
#include "ui/WarningIds.h"
#include "building/BuildingTypeIds.h"

static int HousingCellAllowed(const HousingConstructionContext *c,
    uint32_t cell)
{
    const MapSurfaceContext *s=c->allocation->surface;
    const uint32_t flags=s->map->terrain[cell];
    if ((flags&TerrainFlagFloodplain)!=0) return 0;
    if (s->floodTiles[cell]!=NULL && s->floodTiles[cell]->isFloodplain==0)
        return 0;
    if ((flags&TerrainMaskNotClear)!=0) return 0;
    if (s->blockedGrid[cell]!=0) return 0;
    return 1;
}

static int NearbyRoad(MapSurfaceContext *s, int32_t x, int32_t y)
{
    MapAreaCursor cursor={s->areaX,s->areaY,s->areaOffset};
    const int32_t result=MapTerrainExistsInAreaWith(
        s->map,x,y,1,2,TerrainFlagRoad,&cursor);
    return result!=0;
}

PercentageScaleStatus ConstructionBuildHousingRectangle(
    const HousingConstructionContext *c, uint32_t preview,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    MapSurfaceContext *s=c->allocation->surface;
    int32_t left=x1,right=x2,top=y1,bottom=y2,swap;
    uint32_t failed=0;
    if (left>right) {swap=left;left=right;right=swap;}
    if (top>bottom) {swap=top;top=bottom;bottom=swap;}
    if (left<0) left=0;
    if (right>=s->map->width) right=(int32_t)((uint32_t)s->map->width-1u);
    if (top<0) top=0;
    if (bottom>=s->map->height) bottom=(int32_t)((uint32_t)s->map->height-1u);
    *c->placedCount=0;
    const uint32_t span=(uint32_t)right-(uint32_t)left+1u;
    MapUndoReleaseReservations(s->undo,s->buildings);
    uint32_t cell=(uint32_t)s->map->origin+(uint32_t)top*228u+(uint32_t)left;
    *s->scanY=top; *s->currentTile=cell;
    if (top<=bottom) {
        uint32_t row=(uint32_t)top;
        do {
            *s->scanX=left;
            if (left<=right) {
                uint32_t column=(uint32_t)left;
                do {
                    if (HousingCellAllowed(c,cell)) {
                        if (preview!=0) {
                            const uint32_t next=*c->placedCount+1u;
                            s->propertyFlags[cell]|=FootprintPreviewCleared;
                            *c->placedCount=next;
                        } else {
                            const int32_t building=BuildingAllocate(
                                c->allocation,*c->allocation->currentPlayer,
                                HouseCrudeHut,*s->scanX,*s->scanY,0,0);
                            (void)MapBuildingUndoCapture(s->undo,building);
                            if (building>0) {
                                const uint32_t next=*c->placedCount+1u;
                                const uint32_t image=*c->houseImage;
                                const int32_t x=*s->scanX;
                                *c->placedCount=next;
                                MapPlaceSurfaceSquare(s,(uint16_t)building,
                                    x,*s->scanY,1,1,image,TerrainFlagBuilding);
                                if (!NearbyRoad(s,*s->scanX,*s->scanY))
                                    failed=1;
                            }
                            cell=*s->currentTile;
                        }
                    }
                    column=(uint32_t)*s->scanX+1u;
                    ++cell;
                    *s->scanX=(int32_t)column; *s->currentTile=cell;
                } while ((int32_t)column<=right);
            }
            row=(uint32_t)*s->scanY+1u;
            cell+=228u-span;
            *s->scanY=(int32_t)row; *s->currentTile=cell;
        } while ((int32_t)row<=bottom);
    }
    if (preview==0) {
        const PercentageScaleStatus status=
            ConstructionWarningFoodSupply(c->foodWarnings,HouseCrudeHut);
        if (status!=PercentageScaleValue) return status;
        HousingWarningUnemployment(c->housingWarnings);
        HousingWarningLaborNeed(c->housingWarnings);
        HousingMigrationPostMessage(c->housingWarnings,HouseCrudeHut);
        if (failed==1)
            CityWarningPost(c->housingWarnings->warnings,WarningPlotsTooFarFromRoad);
        MapRoutingUpdateCitizenRect(c->routing,x1,y1,x2,y2,1);
        MapRoutingUpdateLandNoncitizenRect(c->routing,x1,y1,x2,y2);
        *c->mapChanged=1;
    }
    return PercentageScaleValue;
}
