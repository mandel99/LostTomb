#include "pharaoh/rendering/temple_complex_preview_live.h"
#include "pharaoh/building/type_queries.h"

typedef struct TraversalRow { int8_t index,variant,x,y,index_step,x_step,y_step; } TraversalRow;
#include "temple_preview_rows.inc"

static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static int locked(const PharaohTempleComplexPreviewLive *c){return c->players[*c->current_player].fixed_rotation!=0;}
static void project(const PharaohTempleComplexPreviewLive *c,int32_t x,int32_t y,int32_t *px,int32_t *py){
    pharaoh_city_view_tile_to_pixel(c->view->state,c->view->projection,c->view->map_bounds,x,y,px,py);
}
static void draw_pair(const PharaohTempleComplexPreviewLive *c,int32_t image,int32_t x,int32_t y){
    (void)pharaoh_image_draw(c->images,image,x,y);
    PharaohUpperSpriteDrawContext upper=*c->upper;upper.tint_mask=*c->tint;
    (void)pharaoh_image_draw_isometric_top(&upper,image,x,y);
}
static int32_t image_id(const PharaohTempleComplexPreviewLive *c,int32_t group,int32_t delta){return add(c->groups[group].first_image,delta);}
static void draw_parts(const PharaohTempleComplexPreviewLive *c,int phase,int32_t x,int32_t y){
    int32_t v=*c->view_orientation,r=*c->rotation;
    if(v<0||v>6||(v&1)||r<0||r>3)return; /* native default switch target */
    int branch=phase*16+v*2+r;
    for(int row=0;row<traversal_count[branch];++row){
        const TraversalRow *t=&traversal_rows[branch][row];
        for(int i=0;i<13;++i){
            const PharaohTemplePreviewPart *p=&c->parts[t->index+i*t->index_step];
            int32_t group=p->group;
            if(!group)continue;
            int32_t delta=p->image_offset[(unsigned)t->variant],px,py;
            project(c,add(x,t->x+i*t->x_step),add(y,t->y+i*t->y_step),&px,&py);
            (void)pharaoh_image_draw(c->images,image_id(c,group,delta),px,py);
            /* The group base is re-read after the ground sprite draw. */
            PharaohUpperSpriteDrawContext upper=*c->upper;upper.tint_mask=*c->tint;
            (void)pharaoh_image_draw_isometric_top(&upper,image_id(c,group,delta),px,py);
        }
    }
}
/* 7x13 footprint, four transforms around the selected corner. The first
 * pass uses the captured doubled rotation; the second reads it every tile. */
static void footprint(const PharaohTempleComplexPreviewLive *c,int32_t bx,int32_t by,int32_t doubled,int row,int col,int32_t *x,int32_t *y){
    int32_t v=*c->view_orientation;int q;
    if(v==0)q=doubled==0?0:doubled==2?1:doubled==4?2:3;
    else if(v==2)q=doubled==0?3:doubled==2?0:doubled==4?1:2;
    else if(v==4)q=doubled==0?2:doubled==2?3:doubled==4?0:1;
    else q=doubled==0?1:doubled==2?2:doubled==4?3:0;
    if(q==0){*x=add(bx,col);*y=add(by,row);}
    else if(q==1){*x=sub(bx,row);*y=sub(by,col);}
    else if(q==2){*x=sub(bx,col);*y=sub(by,row);}
    else {*x=add(bx,row);*y=add(by,col);}
}
static int32_t grid(const PharaohTempleComplexPreviewLive *c,int32_t x,int32_t y){return add(add(*c->grid_origin,mul(y,228)),x);}
static void draw_center(const PharaohTempleComplexPreviewLive *c,int32_t orientation,int32_t px,int32_t bottom){
    int32_t variant=(orientation==0||orientation==2)?0:3;
    int32_t x=px,y=sub(bottom,*c->tile_height);
    if(orientation!=0&&orientation!=3){
        const PharaohTemplePreviewOffset *o=&c->end_offsets[orientation];
        x=add(add(mul(o->x,*c->double_width),c->end_adjust[orientation]),px);
        y=add(sub(mul(o->y,*c->double_height),*c->tile_height),bottom);
    }
    draw_pair(c,add(*c->first_image,variant),x,y);
    const PharaohTemplePreviewOffset *m=&c->middle_offsets[orientation];
    x=add(add(add(mul(m->x,*c->double_width),c->middle_adjust[orientation]),*c->tile_width),px);
    y=add(mul(m->y,*c->double_height),bottom);
    draw_pair(c,add(*c->middle_image,variant),x,y);
    x=px;y=sub(bottom,*c->tile_height);
    if(orientation==0||orientation==3){
        const PharaohTemplePreviewOffset *o=&c->end_offsets[orientation];
        x=add(add(mul(o->x,*c->double_width),c->end_adjust[orientation]),px);
        y=add(sub(mul(o->y,*c->double_height),*c->tile_height),bottom);
    }
    draw_pair(c,add(*c->last_image,variant),x,y);
}
/* 004C0F30 */
void pharaoh_temple_complex_preview_live(const PharaohTempleComplexPreviewLive *c,int32_t type){
    int32_t px,py;project(c,*c->cursor_x,*c->cursor_y,&px,&py);
    int32_t bottom=add(py,*c->tile_height),v,rotation,orientation;
    if(!locked(c)){
        int16_t key=c->async_key_state(0x52);v=*c->view_orientation;rotation=*c->rotation;
        if((uint16_t)key==0x8001){
            int32_t half=v/2;rotation=rotation==half?add(half,3):half;
            *c->rotation=rotation;if(rotation>=4){rotation=sub(rotation,4);*c->rotation=rotation;}
        }
        if(v==0){if(rotation!=0&&rotation!=3)*c->rotation=rotation=0;}
        else if(v==2){if(rotation!=0&&rotation!=1)*c->rotation=rotation=1;}
        else if(v==4){if(rotation!=2&&rotation!=1)*c->rotation=rotation=2;}
        else if(rotation!=2&&rotation!=3)*c->rotation=rotation=3;
        orientation=rotation;
    }else{v=*c->view_orientation;rotation=*c->rotation;orientation=v/2;}
    int32_t ax=(v==2||v==4)?-2:0,ay=(v==4||v==6)?-2:0;
    int32_t doubled=mul(rotation,2);if(doubled>=8)doubled=sub(doubled,8);
    const PharaohTemplePreviewOffset *a=&c->anchors[rotation+(v/2)*4];
    int32_t bx=add(a->x,*c->cursor_x),by=add(a->y,*c->cursor_y);
    int blocked=0;
    for(int row=0;row<7;++row)for(int col=0;col<13;++col){
        int32_t x,y;footprint(c,bx,by,doubled,row,col,&x,&y);
        if(c->terrain[grid(c,x,y)]&UINT32_C(0xeeffd77f))blocked=1;
    }
    int force=locked(c);
    if(force||blocked){
        for(int row=0;row<7;++row)for(int col=0;col<13;++col){
            int32_t x,y,tx,ty;footprint(c,bx,by,mul(*c->rotation,2),row,col,&x,&y);
            int32_t i=grid(c,x,y);project(c,x,y,&tx,&ty);
            uint32_t mask=force||(c->terrain[i]&UINT32_C(0xeeffd77f))?UINT32_C(0xfffff863):UINT32_C(0x1fe3);
            (void)pharaoh_image_draw_masked(c->images,*c->ghost_image,tx,ty,mask);
        }
        return;
    }
    int32_t library=pharaoh_building_type_group_index(type);
    (void)pharaoh_sprite_library_load_file(c->library,c->library_names[library],10);
    bx=add(bx,ax);by=add(by,ay);*c->tint=0x1fe3;
    draw_parts(c,0,bx,by);draw_center(c,orientation,px,bottom);draw_parts(c,1,bx,by);
    *c->tint=0;
}
