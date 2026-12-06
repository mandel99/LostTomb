#include "pharaoh/monuments/mausoleum_preview_live.h"
void pharaoh_mausoleum_preview_draw_live(const PharaohMausoleumPreviewLive *c){
    uint32_t mask=pharaoh_mausoleum_can_place(c->placement,c->projection,c->orientation,(uint32_t)*c->cell)?0x1fe3u:0xf863u;
    int32_t view=*c->orientation/2,px,py;
    pharaoh_city_view_tile_to_pixel(c->view,c->lookup,c->bounds,*c->x,*c->y,&px,&py);
    int32_t width=*c->tile_width+1,height=*c->tile_height;
    for(int32_t part=0;part<116;++part){
        PharaohMausoleumPartDescriptor d;int32_t orientation=*c->orientation;
        pharaoh_mausoleum_part_describe(c->projection,&d,part,orientation,orientation);
        int32_t x=d.view_x[view]+px,y=d.view_y[view]+*c->tile_height+py;
        int32_t count=c->counts[d.size];orientation=*c->orientation;
        if(d.size>1){int32_t n=d.size-1;
            if(orientation==2){x+=n*width;y-=n*height;}
            else if(orientation==4)y-=2*n*height;
            else if(orientation==6){x-=n*width;y-=n*height;}
        }
        for(int32_t i=0;i<count;++i)pharaoh_image_draw_masked(c->drawing,*c->image,c->positions[i][0]+x,c->positions[i][1]-*c->tile_height+y,mask);
    }
}
