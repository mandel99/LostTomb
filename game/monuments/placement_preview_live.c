#include "pharaoh/monuments/placement_preview_live.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/building/building_type_ids.h"
#include <string.h>
#include <stddef.h>
#include "pharaoh/scenario/player_record.h"

_Static_assert(offsetof(PharaohProjectionRecord,preserved_word_2)==8 &&
    offsetof(PharaohProjectionRecord,difference_step)==20 &&
    offsetof(PharaohProjectionRecord,sum_scale)==36,"native projection offsets");
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static int32_t word(const PharaohProjectionRecord *r,int32_t offset){int32_t v;memcpy(&v,(const uint8_t*)r+offset,4);return v;}
static void project(const PharaohPlacementPreviewLive *c,int32_t x,int32_t y,int32_t *px,int32_t *py){
    pharaoh_city_view_tile_to_pixel(c->view,c->projection,&c->geometry->bounds,x,y,px,py);
}
static bool outside(const PharaohPlacementPreviewLive *c,int32_t x,int32_t y){
    return pharaoh_map_grid_size_reaches_outside(c->geometry,x,y,3);
}
static void draw_mask(const PharaohPlacementPreviewLive *c,int32_t x,int32_t y,uint32_t mask){
    (void)pharaoh_image_draw_masked(c->draw,*c->mask_image,x,y,mask);
}
static int32_t base_cell(const PharaohPlacementPreviewLive *c,const PharaohProjectionRecord *r,int32_t bx,int32_t by){
    return add(add(*c->origin,mul(add(word(r,4),by),228)),add(word(r,0),bx));
}
static void preview_parts(const PharaohPlacementPreviewLive *c,void *object,const int32_t *special_part,
    const PharaohProjectionRecord *parts,int32_t count,const int32_t *indices){
    int32_t orientation=*c->orientation/2, height=*c->tile_height, width=add(*c->tile_width,1);
    int32_t px,py;
    project(c,*c->anchor_x,*c->anchor_y,&px,&py);
    int32_t relative=sub(*c->anchor,*c->origin), bx=relative%228, by=relative/228;
    for(int32_t i=0;i<count;++i){
        const PharaohProjectionRecord *r=parts+i;
        bool neighbor=false;
        if(special_part && i==*special_part){
            /* All four virtual calls are made, even after an accepted neighbor. */
            if(c->accept(object,c->terrain[base_cell(c,r,bx,by)-228],i))neighbor=true;
            if(c->accept(object,c->terrain[base_cell(c,r,bx,by)+228],i))neighbor=true;
            if(c->accept(object,c->terrain[base_cell(c,r,bx,by)-1],i))neighbor=true;
            if(c->accept(object,c->terrain[base_cell(c,r,bx,by)+1],i))neighbor=true;
        }
        int32_t x0=add(word(r,0),bx), y0=add(word(r,4),by);
        *c->scratch_cell=add(add(*c->origin,mul(y0,228)),x0);
        for(int32_t row=0;row<word(r,8);++row){
            int32_t y=add(y0,row);
            for(int32_t col=0;col<word(r,8);++col){
                int32_t sx=add(word(r,20+orientation*4),px);
                int32_t sy=add(add(word(r,36+orientation*4),*c->tile_height),py);
                if(outside(c,add(add(*c->map_x,col),x0),add(y,*c->map_y)))continue;
                uint32_t terrain=c->terrain[add(c->cell_offsets[row*6+col][0],*c->scratch_cell)];
                bool accepted=c->accept(object,terrain,i)!=0;
                uint32_t mask=accepted && (!special_part || i!=*special_part || neighbor)?0x1fe3u:0xf863u;
                int32_t idx=0,n;
                switch(*c->orientation){
                case 0: idx=indices[row+col*6];break;
                case 2: n=word(r,8);idx=indices[n-col+row*6-1];sx=add(sx,mul(n-1,width));sy=sub(sy,mul(n-1,height));break;
                case 4: n=word(r,8);idx=indices[n*7-col*6-row-7];sy=sub(sy,mul(mul(n-1,height),2));break;
                case 6: n=word(r,8);idx=indices[col+(n-row-1)*6];sx=sub(sx,mul(n-1,width));sy=sub(sy,mul(n-1,height));break;
                default:break;
                }
                draw_mask(c,add(c->pixel_offsets[idx][0],sx),add(sub(c->pixel_offsets[idx][1],*c->tile_height),sy),mask);
            }
        }
    }
}
/* 004E5490 */
void pharaoh_monument_preview_parts_live(const PharaohPlacementPreviewLive *c,void *object,
    const PharaohProjectionRecord *parts,int32_t count){preview_parts(c,object,0,parts,count,c->base_indices);}
/* 00545FC0 */
void pharaoh_monument_preview_special_parts_live(const PharaohPlacementPreviewLive *c,void *object,
    const int32_t *special_part,const PharaohProjectionRecord *parts,int32_t count){preview_parts(c,object,special_part,parts,count,c->special_indices);}

/* 004EDBB0 */
void pharaoh_pyramid_draw_preview_live(const PharaohPyramidDrawPreviewLive *s){
    const PharaohPlacementPreviewLive *c=s->placement;
    const PharaohPyramidPreviewContext *p=s->preview;
    int32_t treasury=((const PharaohScenarioPlayerRuntime *)(const void *)s->players+*s->current_player)->treasury;
    bool poor=treasury<=-5000;
    uint32_t failure;
    uint32_t color=pharaoh_pyramid_preview_is_allowed(p,(uint32_t)*c->anchor,*s->tool,&failure)?0x1fe3u:0xf863u;
    int32_t orientation=*c->orientation/2,px,py;
    project(c,*c->anchor_x,*c->anchor_y,&px,&py);
    int32_t anchor=*c->anchor;
    for(int32_t i=0;;++i){
        bool mastaba=*s->style==5;
        int32_t tool=*s->tool;
        int32_t count=(int32_t)(mastaba?p->style_five_piece_counts[tool]:p->piece_counts[tool]);
        if(i>=count)break;
        const PharaohPyramidPreviewPartLive *part=(mastaba?s->mastaba_parts:s->parts)+(tool*4+orientation)*(mastaba?36:144)+i;
        int32_t offset=mastaba?add(p->style_five_piece_xy[part->index][0],mul(p->style_five_piece_xy[part->index][1],228)):p->piece_offsets[part->index];
        int32_t cell=add(anchor,offset), x=add(mul(part->x,add(*s->double_width,2)),px), y=add(mul(part->y,*s->double_height),py);
        int32_t samples=*s->sample_count;
        if(samples>0){
            for(int32_t j=0;j<samples;++j){
                int32_t sx=add(c->pixel_offsets[j][0],x),sy=add(c->pixel_offsets[j][1],y);
                uint32_t terrain=c->terrain[add(p->sample_offsets[orientation*36+j],cell)]&0xfeffd76eu;
                bool bad=outside(c,cell%228,cell/228);
                draw_mask(c,sx,sy,(bad||terrain||poor)?0xfffff863u:0x1fe3u);
            }
            anchor=*c->anchor; /* native reload only after the nonempty inner loop */
        }
    }
    if(pharaoh_pyramid_has_complex_temple(*s->style,s->complex_offsets,*s->tool)){
        int32_t rel=sub(add(s->complex_offsets[*s->tool],*c->anchor),*c->origin);
        pharaoh_pyramid_map_segment_update(p->surface,rel%228,rel/228,1,color&0xffffu);
    }
    bool mastaba=*s->style==5;int32_t tool=*s->tool;
    int32_t count=(int32_t)(mastaba?p->style_five_strip_counts[tool]:p->strip_counts[tool]);
    int32_t offset=mastaba?p->style_five_strip_offsets[tool]:p->strip_offsets[tool];
    for(int32_t i=0;i<count;++i){
        int32_t cell=add(add(*c->anchor,offset),i);
        if(c->terrain[cell]&0xfeffd72eu){
            int32_t x,y;project(c,sub(cell%228,*c->map_x),sub(cell/228,*c->map_y),&x,&y);
            draw_mask(c,x,y,0xfffff863u);
        }
    }
}
static const PharaohScenarioPlayerRuntime *temple_player(const PharaohTempleUpgradePreviewLive *s){return (const PharaohScenarioPlayerRuntime *)(const void *)s->players+*s->current_player;}
/* 004C2F50 */
void pharaoh_temple_upgrade_draw_preview_live(const PharaohTempleUpgradePreviewLive *s,int32_t tool){
    const PharaohPlacementPreviewLive *c=s->placement;
    int32_t n=*s->sample_count,orientation=*c->orientation/2,px,py;
    project(c,*c->anchor_x,*c->anchor_y,&px,&py);
    py=add(py,*c->tile_height);
    bool bad=temple_player(s)->temple_complex_enabled==0;
    int32_t anchor=*c->anchor;
    int32_t id=pharaoh_building_follow_link(s->buildings,s->building_ids[anchor]);
    int32_t type=s->buildings[id].building_type;
    if(type<BuildingTempleComplexOsiris||type>BuildingTempleComplexBast)bad=true;
    if((int16_t)temple_player(s)->temple_complex_upgrades<2)bad=true; /* native MOVSX */
    if(pharaoh_temple_upgrade_present(s->buildings,temple_player(s)->temple_complex_building_id,tool==0xd3?1u:2u))bad=true;
    if(temple_player(s)->treasury<=-5000)bad=true;
    if(bad){
        for(int32_t i=0;i<n;++i){
            int32_t cell=add(anchor,s->sample_offsets[orientation*36+i]);
            /* Native reads both grids even if the invalid-placement flag is already set. */
            uint32_t occupied=(uint32_t)(int32_t)s->walker_ids[cell]|(c->terrain[cell]&TerrainMaskNotClear);
            uint32_t mask=(bad||occupied)?0xfffff863u:0x1fe3u;
            draw_mask(c,add(c->pixel_offsets[i][0],px),add(sub(c->pixel_offsets[i][1],*c->tile_height),py),mask);
        }
        *s->tint=0;return;
    }
    int32_t xoff=0,yoff=0;
    switch(*c->orientation){case 2:xoff=2;break;case 4:xoff=yoff=2;break;case 6:yoff=2;break;default:break;}
    *s->tint=0x1fe3;
    int32_t base=tool==0xd3?*s->base_image_a:*s->base_image_b,origin=*c->origin;
    int32_t sprite_offset=tool==0xd3?2:0;
    while(id){
        const PharaohBuildingTypeRecord *b=&s->buildings[id];
        int32_t image=s->image_ids[add(add(origin,b->x),mul(b->y,228))];
        if(image==base || image==add(base,3)){
            int32_t delta=sprite_offset+(image!=base);
            project(c,add(b->x,xoff),add(b->y,yoff),&px,&py);
            (void)pharaoh_image_draw(c->draw,add(*s->upgrade_image,delta),px,py);
            PharaohUpperSpriteDrawContext upper=*s->upper;
            upper.tint_mask=*s->tint; /* owner stores tint by value; native reloads the WORD */
            (void)pharaoh_image_draw_isometric_top(&upper,add(*s->upgrade_image,delta),px,py);
            break;
        }
        id=b->next_part_building_id;
    }
    *s->tint=0;
}
