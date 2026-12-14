#include "map/TerrainFlags.h"
#include "rendering/Minimap.h"
#include "assets/SpritePixelConversion.h"
#include "rendering/OverlayIds.h"
#include "ui/SidebarContent.h"

static int32_t Add(int32_t a,int32_t b) {return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b) {return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t TerrainImage(const Minimap *c,uint32_t f,uint8_t r,uint8_t extra)
{
    if((f&0x40000044u)!=0 && extra) return *c->building;
    if(f&0x10000000u) return Add(*c->special,55);
    if(f&0x20u) return Add(*c->special,50);
    if(f&4u) return Add(*c->rock,r&3);
    if(f&0x11u) return Add(*c->trees,r&3);
    if(f&2u) return Add(*c->water,r&3);
    if(f&0x2000000u) return Add(*c->duneImage,r&3);
    if(f&0x200u) return Add(*c->water,r&3);
    if(f&0x40000040u) return *c->building;
    if(f&0x100u) return *c->garden;
    if(f&0x4000u) return Add(*c->special,60);
    if(f&0x10800u) return Add(*c->road,r&3);
    if(f&0x40000u) return Add(*c->trees,r&4);
    return Add(*c->land,r&7);
}

static void SidebarMinimap(void *data,int32_t x,int32_t y,int32_t width,int32_t height)
{MinimapDraw(data,x,y,width,height);}
void SidebarBindMinimap(SidebarContent *c,Minimap *m)
{c->drawMinimap=SidebarMinimap;c->minimapUserData=m;}

/* Native0043E810; prior mixed Unit00579 reused with native correction:
 * highlighted walkers use the color in BOTH WORD halves (color*10001h).
 * Projection initializer is the established actual0043E670 C owner. */
void MinimapDraw(Minimap *c,int32_t x,int32_t y,int32_t width,int32_t height)
{
    uint32_t background,highlight;
    const uint8_t climate=*c->colorVariant;
    if(*c->pixelMode==SpritePixelModeRgb565) {
        background=0xf000f000u;highlight=climate==1?0x7800u:climate==0?0x181fu:0x80fu;
    } else {
        background=0x78007800u;highlight=climate==0?0x3c00u:climate==1?0xc1fu:0x41fu;
    }
    c->clip->clipXMin=x;c->clip->clipXMax=Add(x,(int32_t)((uint32_t)width*2u));
    c->clip->clipYMin=y;c->clip->clipYMax=Add(y,height);
    MinimapCalculateProjectionOrigin(c->view,c->projection,width,height,&c->originX,&c->originY);
    c->left=x;c->right=c->clip->clipXMax;c->top=y;c->bottom=Add(y,height);
    c->scanY=Sub(c->originY,4);
    uint32_t phase=0;
    for(int32_t row=-4;row<Add(height,4);row=Add(row,1),c->scanY=Add(c->scanY,1)) {
        int32_t sx=Sub(x,phase?9:8),sy=Add(y,row);phase^=1u;
        c->scanX=Sub(c->originX,4);
        for(int32_t col=-4;col<width;col=Add(col,1),sx=Add(sx,2),c->scanX=Add(c->scanX,1)) {
            const int outside=row<0 || row>=height || col<0 || col>=width;
            if(c->scanX<0 || c->scanX>=231 || c->scanY<0 || c->scanY>=457) continue;
            c->tile=(uint32_t)c->projection->cells[c->scanY*231+c->scanX];
            if((int32_t)c->tile>=0x0fff0000) goto black;
            const uint32_t flags=c->terrain[c->tile];
            if(flags&TerrainFlagOutsideMap) goto black;
            if(!*c->showAll && (c->scanX<*c->view->visibleMinimumX || c->scanY<*c->view->visibleMinimumY ||
                c->scanX>*c->view->visibleMaximumX || c->scanY>(int32_t)(((uint32_t)*c->view->visibleMaximumY-1u)&0xfffeu))) goto black;
            const int32_t building=c->buildings[c->tile],walker=c->walkers[c->tile];
            void *walkerData=c->walkerUserData!=0?c->walkerUserData:c->userData;
            const int32_t first=c->walkerLandKind(walkerData,walker);
            const int32_t second=c->walkerShipKind(walkerData,walker);
            uint32_t pair=background;
            if(first==2 || (first==0 && second==2)) pair=highlight*0x10001u;
            else if(first==3) pair=0;
            const int32_t third=c->walkerOtherKind(walkerData,walker);
            if(first || second || third) {
                c->pixelX=sx;c->pixelY=sy;
                if(!outside) c->drawPair(c->pairUserData!=0?c->pairUserData:c->userData,pair,sx,sy);
                continue;
            }
            int32_t image;
            if((flags&TerrainFlagBuilding)!=0 && building!=0) {
                if((c->edges[c->tile]&0x40u)==0 || outside) continue;
                if(c->drawBuilding(c->buildingUserData!=0?c->buildingUserData:c->userData,building,sx,sy)) continue;
                image=Add(*c->special,(flags&TerrainFlagMonumentSite)?55:60);
            } else if((flags&TerrainMaskAnyWall)!=0 && *c->overlay==OverlayCityDefenses) image=Add(*c->overlayImage,5);
            else {
                if(outside) continue;
                image=TerrainImage(c,flags,c->random[c->tile],c->extra[c->tile]);
            }
            c->drawImage(c->imageUserData!=0?c->imageUserData:c->userData,image,sx,sy);
            continue;
black:
            if(!outside) c->drawImage(c->imageUserData!=0?c->imageUserData:c->userData,*c->black,sx,sy);
        }
    }
    int32_t rx=Add(x,(int32_t)((uint32_t)Sub(*c->view->cameraX,c->originX)*2u));
    int32_t rw=(int32_t)((uint32_t)c->view->viewport->widthTiles*2u),rh=c->view->viewport->heightTiles;
    if(*c->editorView!=0 && *c->editorActive==1) {rw=Sub(rw,4);rh=Sub(rh,6);}
    if(rx<x) rx=x;
    c->drawViewRect(c->userData,rx,Add(Sub(*c->view->cameraY,c->originY),y),rw,rh,0xe70b);
    c->clip->clipXMin=0;c->clip->clipXMax=*c->screenWidth;
    c->clip->clipYMin=0;c->clip->clipYMax=*c->screenHeight;
}
