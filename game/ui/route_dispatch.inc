/* State 15, 004D9CB5..004DBE56. Fixed-width native route records; path
 * address relocation is confined to the adapters. Native indices are assumed. */
_Static_assert(sizeof(PharaohEmpireRouteRecord)==324,"route stride");
_Static_assert(sizeof(PharaohEmpireObjectRecord)==98,"object stride");
_Static_assert(sizeof(PharaohSpriteImageRecord)==64,"image stride");
static int32_t read_s16(const uint8_t *p){return (int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));}
static void write_s16(uint8_t *p,int32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)((uint32_t)v>>8);}
static bool in_rect(int32_t x,int32_t y,int32_t l,int32_t t,int32_t r,int32_t b){return x>=l&&x<=r&&y>=t&&y<=b;}
static bool route_inside(const PharaohInputDispatchPartial *c){return *c->mouse_x>=*c->empire_inset_x&&*c->mouse_x<sub(*c->empire_width,mul(*c->empire_inset_x,2))&&*c->mouse_y>=*c->empire_inset_y&&*c->mouse_y<sub(sub(*c->empire_height,*c->empire_bottom_inset),*c->empire_inset_y);}
static PharaohEmpireRouteRecord *active_route(const PharaohInputDispatchPartial *c){return &c->routes[*c->route_selected];}
static void route_set_point(PharaohEmpireRouteRecord *r,int32_t i,int32_t x,int32_t y){write_s16(r->points+6*i,x);write_s16(r->points+6*i+2,y);}
static void route_insert_point(PharaohEmpireRouteRecord *r,int32_t i,int32_t x,int32_t y){
    for(int j=r->point_count;j>i;--j)for(int k=0;k<6;++k)r->points[6*j+k]=r->points[6*(j-1)+k];
    route_set_point(r,i,x,y);++r->point_count;
}
static int32_t route_hit_local(const PharaohInputDispatchPartial *c,PharaohEmpireRouteRecord *r,int32_t x,int32_t y,bool *control){
    int32_t l=sub(x,8),t=sub(y,8),rr=add(x,8),b=add(y,8);
    for(int i=0;i<r->point_count;++i)if(in_rect(read_s16(r->points+6*i),read_s16(r->points+6*i+2),l,t,rr,b)){*control=true;return i;}
    *control=false;
    if(r->path_length>0){uint8_t *p=c->ops->route_samples(c->ops->user,r->path);for(int i=0;i<r->path_length;++i,p+=6)if(in_rect(read_s16(p),read_s16(p+2),l,t,rr,b))return p[4];}
    return -1;
}
/* 004DA05A etc. Native grows capacity by 50 and uses float spills for length
 * and unit vectors, then truncates each interpolated coordinate via __ftol.
 * Double arithmetic exactly represents the products of the bounded integers
 * and binary32 directions here. Only the logical result, not x87 flags, is kept. */
static bool route_rebuild(const PharaohInputDispatchPartial *c,PharaohEmpireRouteRecord *r){
    int32_t estimate=0;
    for(int i=1;i<r->point_count;++i){const uint8_t *p=r->points+6*(i-1);int32_t dx=read_s16(p+6)-read_s16(p),dy=read_s16(p+8)-read_s16(p+2);if(dx<0)dx=-dx;if(dy<0)dy=-dy;estimate+=1+(dx>dy?dx:dy);}
    const PharaohInputDispatchOps *o=c->ops;void *u=o->user;
    if(estimate>r->path_capacity&&r->path_capacity<estimate+50){if(r->path){o->route_free(u,r->path);r->path=0;}r->path=o->route_allocate(u,(uint32_t)(estimate+50)*6u);r->path_capacity=estimate+50;}
    r->path_length=estimate;int32_t count=0;
    for(int i=1;i<r->point_count;++i){
        if(count>r->path_length)return false;
        const uint8_t *p=r->points+6*(i-1);int32_t x=read_s16(p),y=read_s16(p+2),dx=read_s16(p+6)-x,dy=read_s16(p+8)-y;
        float length=(float)sqrt((double)dx*dx+(double)dy*dy);
        if(length==0||!r->step)continue;
        float nx=(float)((double)dx/length),ny=(float)((double)dy/length);
        for(int32_t d=0;(double)d<=length;d+=r->step){
            uint8_t *q=o->route_samples(u,r->path)+6*count++;
            write_s16(q,(int32_t)((double)d*nx+x));write_s16(q+2,(int32_t)((double)d*ny+y));q[4]=(uint8_t)(i-1);
        }
    }
    r->path_length=count;return true;
}
/* Four inlined copies of 407F90 in mode 15: last overlapping city wins. */
static void route_endpoints(const PharaohInputDispatchPartial *c,PharaohEmpireRouteRecord *r){
    r->first_object=-1;r->last_object=-1;if(!r->point_count)return;
    int32_t x1=read_s16(r->points),y1=read_s16(r->points+2),x2=read_s16(r->points+6*(r->point_count-1)),y2=read_s16(r->points+6*(r->point_count-1)+2);
    for(int i=0;i<PHARAOH_EMPIRE_OBJECT_COUNT;++i){const PharaohEmpireObjectRecord *b=&c->empire_objects[i];if(!b->in_use||b->kind!=1)continue;
        const uint8_t *p=(const uint8_t *)b;int32_t x=read_s16(p+4),y=read_s16(p+6);unsigned image=b->image_id;if((int32_t)image>=*c->route_image_count)image=0;
        const PharaohSpriteImageRecord *im=&c->route_images[image];
        if(in_rect(x1,y1,x,y,x+im->width,y+im->height))r->first_object=(int16_t)i;
        if(in_rect(x2,y2,x,y,x+im->width,y+im->height))r->last_object=(int16_t)i;
    }
}
static void route_redraw_compare(const PharaohInputDispatchPartial *c,int32_t a,int32_t b,bool via_calls){
    const PharaohInputDispatchOps *o=c->ops;void *u=o->user;PharaohEmpireRouteRecord *r=active_route(c);
    int32_t first=via_calls?o->route_start_city(u,r):r->first_object;
    if(first!=a){*c->redraw=1;return;}
    r=active_route(c);if((via_calls?o->route_end_city(u,r):r->last_object)!=b)*c->redraw=1;
}
static int route_buttons(const PharaohInputDispatchPartial *c,int slot,int count){return c->ops->buttons(c->ops->user,223,add(*c->height,-114),c->route_controls[slot],count);}
static void route_edit_dispatch(const PharaohInputDispatchPartial *c,int32_t mouse_x,int32_t mouse_y){
    const PharaohInputDispatchOps *o=c->ops;void *u=o->user;
    int32_t x=add(sub(*c->route_scroll_x,*c->empire_inset_x),mouse_x),y=add(sub(*c->route_scroll_y,*c->empire_inset_y),mouse_y);
    PharaohEmpireRouteRecord *r=active_route(c);int32_t first=r->first_object,last=r->last_object;
    o->empire_hit_refresh(u);o->empire_image_refresh(u);o->empire_scroll(u,pharaoh_camera_scroll_direction(c->camera_input));
    if(generic(c,c->route_controls[0],8,0,0,c->height,15,-116))return;
    if(!*c->focus_id){if(generic(c,c->route_controls[1],1,0,0,c->height,223,-114))return;if(*c->focus_id==1)*c->focus_id=10;}
    int mode=*c->empire_edit_mode;
    if(mode==15){
        if(route_buttons(c,2,4))return;
        r=active_route(c);first=r->first_object;last=r->last_object;
        if(*c->left_03){
            bool control;int i=route_hit_local(c,r,x,y,&control);*c->route_drag=i;
            if(i>=0){
                if(!control){if(r->point_count<50){int k=i+1;route_insert_point(r,k,x,y);if(route_rebuild(c,r)){route_endpoints(c,r);*c->route_drag=k;}else *c->route_drag=-1;}else *c->route_drag=-1;}
                else if(route_inside(c)&&i<r->point_count){route_set_point(r,i,x,y);if(route_rebuild(c,r))route_endpoints(c,r);}
                *c->route_dirty=0;
            }else{
                for(int j=0;j<50;++j){int k=route_hit_local(c,&c->routes[j],x,y,&control);*c->route_drag=k;if(k>=0){*c->route_drag=-1;*c->route_selected=j;*c->redraw=1;break;}}
            }
        }else if(*c->left_04){
            int i=*c->route_drag;
            if(i>=0){if(route_inside(c)&&i<r->point_count){route_set_point(r,i,x,y);if(route_rebuild(c,r))route_endpoints(c,r);}*c->route_dirty=0;}
            *c->route_drag=-1;
        }else if(*c->left_00){
            int i=*c->route_drag;if(i>=0){if(route_inside(c)&&i<r->point_count){route_set_point(r,i,x,y);if(route_rebuild(c,r))route_endpoints(c,r);}*c->route_dirty=0;}
        }else if(*c->right_f8){
            uint8_t on=0;int i=o->route_hit(u,r,x,y,&on);if(i>=0&&on){o->route_remove(u,active_route(c),i);if(o->route_last(u,active_route(c))<=0){o->route_enable(u,active_route(c),0);o->route_clear(u,active_route(c));*c->route_dirty=0;}}
        }
        route_redraw_compare(c,first,last,true);return;
    }
    if(mode==14){
        r=active_route(c);int i=(int)r->point_count-1;
        if(*c->left_04){
            if(i<0){if(!route_inside(c))return;r->in_use=1;r=active_route(c);if(r->point_count<50){route_insert_point(r,r->point_count,x,y);if(route_rebuild(c,r))o->route_bind_cities(u,r);}}
            else if(route_inside(c)&&i<r->point_count){route_set_point(r,i,x,y);if(route_rebuild(c,r))o->route_bind_cities(u,r);}
            r=active_route(c);if(r->point_count<50){route_insert_point(r,r->point_count,x,y);if(route_rebuild(c,r))o->route_bind_cities(u,r);}
        }else if(*c->right_f8){*c->empire_edit_mode=15;route_redraw_compare(c,first,last,false);return;}
        else if(route_inside(c)&&i>=0&&i<r->point_count){route_set_point(r,i,x,y);if(route_rebuild(c,r))o->route_bind_cities(u,r);}
        *c->route_dirty=0;route_redraw_compare(c,first,last,false);return;
    }
    if(mode==1){
        if(!*c->empire_edit_add_kind&&o->square_buttons(u,223,add(*c->height,-114),c->route_square,5))return;
        if(route_buttons(c,3,3))return;
        o->object_edit_prepare(u,*c->empire_edit_filter,0);int i=o->object_edit_pick(u);if(i){*c->empire_edit_mode=2;*c->empire_edit_object=i-1;*c->empire_edit_image=c->empire_objects[i-1].image_id;}return;
    }
    if(mode==2){
        if(*c->empire_edit_delay>0){--*c->empire_edit_delay;return;}
        if(c->empire_objects[*c->empire_edit_object].kind==0&&o->square_buttons(u,223,add(*c->height,-114),c->route_square,5))return;
        int i=*c->empire_edit_object;const PharaohEmpireObjectRecord *b=&c->empire_objects[i];
        if(b->kind==1){if(route_buttons(c,4,6))return;if(b->city_type==0){if(route_buttons(c,5,14))return;}else if(route_buttons(c,6,16))return;o->object_trade_update(u,i);o->object_trade_refresh1(u);o->object_trade_refresh2(u);}
        else if(b->kind==3){if(route_buttons(c,7,2))return;}
        else if(b->kind==2){if(o->buttons(u,223,add(*c->height,-114),c->route_type2,1))return;}
        o->object_edit_prepare(u,*c->empire_edit_object,1);i=o->object_edit_pick(u);if(i){*c->empire_edit_object=i-1;*c->empire_edit_image=c->empire_objects[i-1].image_id;}return;
    }
    if(mode==4)(void)route_buttons(c,1,1);
}
