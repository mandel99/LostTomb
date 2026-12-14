#include "map/NativeLeafQueries.h"
#include "map/TerrainFlags.h"
#include <stddef.h>
#include "walker/WalkerMotionIds.h"

_Static_assert(sizeof(BuildingTypeRecord)==264,"native building stride");
_Static_assert(offsetof(BuildingTypeRecord,hasWellAccess)==0x3f,"well access BYTE");

/* Complete current/old Unit01135 C with actual native load timing. */
void MapUpdateOrientationCorners(const NativeMapLeafContext *c)
{
    int32_t height=*c->height;
    if(height<=0)return;
    const int32_t rotation=*c->cornerRotation;
    uint32_t row=0;
    do{
        const int32_t left=c->rowLeft[row],right=c->rowRight[row];
        uint32_t tile=(uint32_t)c->rowTiles[row];
        if(left<right){
            uint32_t remaining=(uint32_t)right-(uint32_t)left;
            do{
                const uint8_t kind=c->bitfields[tile]&15u;
                uint8_t marker=c->markers[tile];
                const uint8_t position=marker&63u;
                if(kind==0)c->markers[tile]=(uint8_t)(marker|64u);
                else{
                    marker&=0xbfu;c->markers[tile]=marker;
                    if(kind<=5){
                        const int match=(rotation==0&&position==kind*8u)||
                            (rotation==6&&position==kind*9u)||
                            (rotation==4&&position==kind)||(rotation==2&&position==0);
                        if(match)c->markers[tile]=(uint8_t)(marker|64u);
                    }
                }
                ++tile;
            }while(--remaining);
        }
        height=*c->height;++row;
    }while((int32_t)row<height);
}

void MapRotateBridgeSprites(const NativeMapLeafContext *c)
{
    const int32_t height=*c->height;
    if(height<=0)return;
    const uint32_t turn=*c->bridgeTurn;
    for(int32_t row=0;row<height;++row){
        const int32_t left=c->rowLeft[row],right=c->rowRight[row];
        uint32_t tile=(uint32_t)c->rowTiles[row];
        if(left<right){
            uint32_t remaining=(uint32_t)right-(uint32_t)left;
            do{
                /* Native tests BYTE at a DWORD terrain-pool unit. */
                if((*(const volatile uint8_t *)&c->terrain[tile]&TerrainFlagWater)!=0){
                    uint8_t direction=c->bridgeSprites[tile];
                    switch(direction){
                    case WalkerDirectionTopRight:direction=(uint8_t)(turn==1?WalkerDirectionLeft:4);break;
                    case WalkerDirectionRight:direction=WalkerDirectionBottomLeft;break;
                    case WalkerDirectionBottomRight:direction=(uint8_t)(turn==1?WalkerDirectionBottom:6);break;
                    case WalkerDirectionBottom:direction=(uint8_t)(turn==1?WalkerDirectionTopRight:3);break;
                    case WalkerDirectionBottomLeft:direction=WalkerDirectionRight;break;
                    case WalkerDirectionLeft:direction=(uint8_t)(turn==1?WalkerDirectionBottomRight:1);break;
                    default:goto nextBridge;
                    }
                    c->bridgeSprites[tile]=direction;
                }
nextBridge:++tile;
            }while(--remaining);
        }
    }
}

/* Whole Unit01167 C. The native flag is BYTE3F, and no cursor is published. */
void MapMarkWellAccess(const NativeMapLeafContext *c,int32_t id,int32_t radius)
{
    const int32_t x=c->buildings[id].x,y=c->buildings[id].y;
    uint32_t left=(uint32_t)x-(uint32_t)radius,right=(uint32_t)x+(uint32_t)radius;
    uint32_t top=(uint32_t)y-(uint32_t)radius,bottom=(uint32_t)y+(uint32_t)radius;
    *c->resultY=top;
    if((int32_t)left<0)left=0;if((int32_t)top<0){top=0;*c->resultY=top;}
    const uint32_t width=(uint32_t)*c->width,height=(uint32_t)*c->height;
    if((int32_t)right>=(int32_t)width)right=width-1u;
    if((int32_t)bottom>=(int32_t)height)bottom=height-1u;
    uint32_t tile=*c->origin+top*228u+left;
    if((int32_t)top<=(int32_t)bottom){
        uint32_t rows=bottom-top+1u;*c->resultY=top+rows;
        do{
            *c->resultX=left;
            if((int32_t)left<=(int32_t)right){
                uint32_t scan=tile,cells=right-left+1u;tile+=cells;*c->resultX=left+cells;
                do{
                    const int32_t occupant=c->buildingGrid[scan++];
                    if(occupant!=0)c->buildings[occupant].hasWellAccess=1;
                }while(--cells);
            }
            tile+=left-right+227u;
        }while(--rows);
    }
}

/* Whole current/old Unit01207/1208 rectangle C; cursor stays live per cell. */
static void NativeLandChange(const NativeMapLeafContext *c,int32_t x,int32_t y,
    int32_t size,int32_t radius,int mark)
{
    uint32_t left=(uint32_t)x-(uint32_t)radius;
    uint32_t right=(uint32_t)x+(uint32_t)size-1u+(uint32_t)radius;
    uint32_t top=(uint32_t)y-(uint32_t)radius;
    uint32_t bottom=(uint32_t)y+(uint32_t)size-1u+(uint32_t)radius;
    *c->resultY=top;
    if((int32_t)left<0)left=0;if((int32_t)top<0){top=0;*c->resultY=top;}
    const uint32_t width=(uint32_t)*c->width,height=(uint32_t)*c->height;
    if((int32_t)right>=(int32_t)width)right=width-1u;
    if((int32_t)bottom>=(int32_t)height)bottom=height-1u;
    *c->cursor=*c->origin+top*228u+left;
    if((int32_t)top<=(int32_t)bottom){
        uint32_t rows=bottom-top+1u;*c->resultY=top+rows;
        do{
            *c->resultX=left;
            if((int32_t)left<=(int32_t)right){
                uint32_t cells=right-left+1u;*c->resultX=left+cells;
                do{
                    const uint32_t tile=*c->cursor;
                    if(mark)c->markers[tile]=(uint8_t)(c->markers[tile]|0x80u);
                    else c->markers[tile]=(uint8_t)(c->markers[tile]&0x7fu);
                    *c->cursor=*c->cursor+1u;
                }while(--cells);
            }
            *c->cursor=*c->cursor+left-right+227u;
        }while(--rows);
    }
}

void MapNativeLandMark(const NativeMapLeafContext *c,int32_t x,int32_t y,int32_t size,int32_t radius)
{NativeLandChange(c,x,y,size,radius,1);}
void MapNativeLandUnmark(const NativeMapLeafContext *c,int32_t x,int32_t y,int32_t size,int32_t radius)
{NativeLandChange(c,x,y,size,radius,0);}
