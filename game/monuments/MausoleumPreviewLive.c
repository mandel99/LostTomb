#include "monuments/MausoleumPreviewLive.h"
#include "map/OrientationIds.h"
void MausoleumPreviewDrawLive(const MausoleumPreviewLive *c){
    uint32_t mask=MausoleumCanPlace(c->placement,c->projection,c->orientation,(uint32_t)*c->cell)?0x1fe3u:0xf863u;
    int32_t view=*c->orientation/2,px,py;
    CityViewTileToPixel(c->view,c->lookup,c->bounds,*c->x,*c->y,&px,&py);
    int32_t width=*c->tileWidth+1,height=*c->tileHeight;
    for(int32_t part=0;part<116;++part){
        MausoleumPartDescriptor d;int32_t orientation=*c->orientation;
        MausoleumPartDescribe(c->projection,&d,part,orientation,orientation);
        int32_t x=d.viewX[view]+px,y=d.viewY[view]+*c->tileHeight+py;
        int32_t count=c->counts[d.size];orientation=*c->orientation;
        if(d.size>1){int32_t n=d.size-1;
            if(orientation==OrientationRight){x+=n*width;y-=n*height;}
            else if(orientation==OrientationBottom)y-=2*n*height;
            else if(orientation==OrientationLeft){x-=n*width;y-=n*height;}
        }
        for(int32_t i=0;i<count;++i)ImageDrawMasked(c->drawing,*c->image,c->positions[i][0]+x,c->positions[i][1]-*c->tileHeight+y,mask);
    }
}
