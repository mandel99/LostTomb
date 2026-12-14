#include "map/TerrainFlags.h"
#include "SurfaceRefreshInternal.h"

void MapShrinkDeepwaterAround(MapSurfaceContext *c,int32_t x,int32_t y)
{
    uint32_t xmin=(uint32_t)x-1u,xmax,width,ymin=(uint32_t)y-1u,ymax,height,padding,step,tile,row,column,flags,remove;
    width=(c->map->width);
    if((int32_t)xmin<0)xmin=0;xmax=(uint32_t)x+1u;if((int32_t)width<(int32_t)xmax)xmax=width;
    if((int32_t)ymin<0)ymin=0;height=(c->map->height);ymax=(uint32_t)y+1u;if((int32_t)height<(int32_t)ymax)ymax=height;
    padding=(*c->borderSize);step=padding-xmax+width+xmin-1u;tile=(c->map->origin)+ymin*228u+xmin;row=ymin;
    if((int32_t)row<=(int32_t)ymax){do{
        column=xmin;
        if((int32_t)xmin<=(int32_t)xmax){do{
            flags=c->map->terrain[(tile)];
            if(flags&TerrainFlagDeepWater){
                remove=!MapTerrainColumnHasTwo(c->map,(int32_t)column,(int32_t)row,TerrainFlagDeepWater);
                if(!remove)remove=!MapTerrainRowHasTwo(c->map,(int32_t)column,(int32_t)row,TerrainFlagDeepWater);
                if(!remove){((*c->currentTile) = (tile));MapAdjacentTerrainAny(c->adjacent,c->map->terrain,(int32_t)*c->currentTile,TerrainFlagDeepWater);remove=SurfaceDeepwaterHasTwoRun(c->adjacent);}
                if(remove){flags=c->map->terrain[(tile)];(c->map->terrain[(tile)] = (flags&~(uint32_t)TerrainFlagDeepWater));MapShrinkDeepwaterAround(c,(int32_t)column,(int32_t)row);}
            }
            ++column;++tile;
        }while((int32_t)column<=(int32_t)xmax);}
        ++row;tile+=step;
    }while((int32_t)row<=(int32_t)ymax);}

}

void MapUpdateDeepwater(MapSurfaceContext *c,int32_t xmin,int32_t ymin,int32_t xmax,int32_t ymax)
{
    uint32_t width,height,base,savedTile,step,rowOffset,tile,row,column,flags,clear;
    uint32_t outerTile,nextTile,xlo,xhi,ylo,yhi,substep,subtile,subrow,subcolumn,padding,remove;
    if(xmin<0)xmin=0;if(ymin<0)ymin=0;
    width=(c->map->width);if(xmax>=(int32_t)width)xmax=(int32_t)(width-1u);
    height=(c->map->height);if(ymax>=(int32_t)height)ymax=(int32_t)(height-1u);
    base=(c->map->origin);step=width-(uint32_t)xmax+(uint32_t)xmin-1u;savedTile=(*c->currentTile);rowOffset=(uint32_t)ymin*228u;tile=base+rowOffset+(uint32_t)xmin;row=(uint32_t)ymin;
    if(ymin<=ymax){do{
        if(xmin<=xmax){
            column=(uint32_t)xmin;
            do{
                flags=c->map->terrain[(tile)];
                if((flags&(TerrainFlagWater|TerrainFlagOutsideMap))==TerrainFlagWater){
                    clear=MapTerrainAnyTileInSquareWithout(c->map,(int32_t)column,(int32_t)row,2,TerrainFlagWater);
                    if(!clear)clear=MapTerrainAnyTileInSquareWith(c->map,(int32_t)column,(int32_t)row,2,TerrainFlagFloodplain);
                    flags=c->map->terrain[(tile)];(c->map->terrain[(tile)] = (clear?flags&~(uint32_t)TerrainFlagDeepWater:flags|TerrainFlagDeepWater));
                }
                ++column;++tile;
            }while((int32_t)column<=xmax);
            width=(c->map->width);
        }
        padding=(*c->borderSize);tile+=padding+step;++row;
    }while((int32_t)row<=ymax);}
    base=(c->map->origin);tile=base+rowOffset+(uint32_t)xmin;row=(uint32_t)ymin;
    if(ymin<=ymax){do{
        if(xmin<=xmax){
            outerTile=tile;nextTile=tile+(uint32_t)xmax-(uint32_t)xmin+1u;column=(uint32_t)xmin;
            do{
                flags=c->map->terrain[(outerTile)];
                if(flags&TerrainFlagDeepWater){
                    xlo=column-1u;if((int32_t)xlo<0)xlo=0;xhi=column+1u;if((int32_t)width<(int32_t)xhi)xhi=width;
                    height=(c->map->height);ylo=row-1u;if((int32_t)ylo<0)ylo=0;yhi=row+1u;if((int32_t)height<(int32_t)yhi)yhi=height;
                    padding=(*c->borderSize);substep=padding-xhi+width+xlo-1u;base=(c->map->origin);subtile=base+ylo*228u+xlo;subrow=ylo;
                    if((int32_t)ylo<=(int32_t)yhi){do{
                        if((int32_t)xlo<=(int32_t)xhi){
                            subcolumn=xlo;
                            do{
                                flags=c->map->terrain[(subtile)];
                                if(flags&TerrainFlagDeepWater){
                                    remove=!MapTerrainColumnHasTwo(c->map,(int32_t)subcolumn,(int32_t)subrow,TerrainFlagDeepWater);
                                    if(!remove)remove=!MapTerrainRowHasTwo(c->map,(int32_t)subcolumn,(int32_t)subrow,TerrainFlagDeepWater);
                                    if(!remove){((*c->currentTile) = (subtile));MapAdjacentTerrainAny(c->adjacent,c->map->terrain,(int32_t)*c->currentTile,TerrainFlagDeepWater);remove=SurfaceDeepwaterHasTwoRun(c->adjacent);}
                                    if(remove){flags=c->map->terrain[(subtile)];(c->map->terrain[(subtile)] = (flags&~(uint32_t)TerrainFlagDeepWater));MapShrinkDeepwaterAround(c,(int32_t)subcolumn,(int32_t)subrow);}
                                }
                                ++subcolumn;++subtile;
                            }while((int32_t)subcolumn<=(int32_t)xhi);
                            width=(c->map->width);
                        }
                        subtile+=substep;++subrow;
                    }while((int32_t)subrow<=(int32_t)yhi);}
                }
                ++column;++outerTile;
            }while((int32_t)column<=xmax);
            tile=nextTile;
        }
        padding=(*c->borderSize);tile+=padding+step;++row;
    }while((int32_t)row<=ymax);}
    ((*c->currentTile) = (savedTile));
}
