#include "pharaoh/commerce/trade_mode_live.h"
static uint32_t native_index(int32_t player,int32_t resource){return (uint32_t)player*0x24ecu+(uint32_t)resource;}
/* 0x005599C0 */
uint32_t pharaoh_trade_disable_unavailable_mode(const PharaohTradeModeContext *c,int32_t resource)
{
    int32_t player=*c->current_player;
    PharaohTradeModePlayer *p=&c->players[player];
    int16_t mode=p->trade_mode[resource];
    if(mode==1 || mode==3){
        if(!pharaoh_empire_can_import_resource(c->cities,c->route_limits,resource,p->ra_bonus,p->ra_penalty,p->ra_minor_penalty)){
            c->players[*c->current_player].trade_mode[resource]=0;
            return 1;
        }
        player=*c->current_player;
        p=&c->players[player];
    }
    mode=p->trade_mode[resource];
    uint32_t eax=(native_index(player,resource)&0xffff0000u)|(uint16_t)mode;
    if(mode==2 || mode==4){
        eax=pharaoh_empire_can_export_resource(c->cities,c->route_limits,resource,p->ra_bonus,p->ra_penalty,p->ra_minor_penalty);
        if(!eax){
            player=*c->current_player;
            c->players[player].trade_mode[resource]=0;
            return (native_index(player,resource)&0xffffff00u)|1u;
        }
    }
    return eax&0xffffff00u; /* native XOR AL,AL, not XOR EAX,EAX */
}
