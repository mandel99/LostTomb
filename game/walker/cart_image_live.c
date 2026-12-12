#include "pharaoh/walker/cart_image_live.h"
#include "pharaoh/commerce/resource_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
static int special_resource(uint8_t resource)
{
    switch(resource){case ResourceBricks:case ResourcePlainStone:case ResourceLimestone:case ResourceGranite:case ResourceSandstone:case ResourceMarble:return 1;default:return 0;}
}
/* 0x0048B4A0 */
void pharaoh_walker_cart_image_live(const PharaohCartImageContext *c,int32_t walker_id)
{
    PharaohWalkerQueryRecord *w=&c->walkers[walker_id];
    const int16_t amount=(int16_t)w->destination_payload_074;
    const uint8_t resource=w->resource_id;
    int32_t offset=amount==0?-1:amount<=200?0:amount<=400?8:16;
    if(special_resource(resource) && offset!=-1)offset=0;
    if(w->type==WalkerTypeDocker){
        const uint8_t state=w->action_state;
        if(state==0x10 || state==0x0c || (state==7 && (w->action_state_before_6_7==0x10 || w->action_state_before_6_7==0x0c)))goto empty;
        offset=0;
    }else if(offset<0)goto empty;
    const int32_t group=pharaoh_cart_resource_sprite_group(resource);
    w->cart_image_id=(int32_t)((uint32_t)c->groups[group].base_image+(uint32_t)offset);
    return;
empty:
    w->cart_image_id=(special_resource(resource) || (resource==ResourceNone && special_resource(w->carrier_stock_index)))?*c->special_image:*c->default_image;
}
