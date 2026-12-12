#include "pharaoh/monuments/pyramid_block_work_live.h"
#include "pharaoh/walker/walker_type_ids.h"
static void finish(PharaohWalkerQueryRecord *w,uint8_t failed){w->action_state=failed;w->pyramid_walk_mode=0;}
static void travel(const PharaohPyramidBlockWorkContext *c,int32_t walker,uint8_t ready,uint8_t select)
{
    PharaohWalkerQueryRecord *w=&c->walkers[walker];
    w->action_state=ready;
    const int32_t dest=pharaoh_pyramid_next_work_piece(c->buildings,w->monument_to_building,c->work_segments);
    pharaoh_monument_worker_begin_travel(c->motion,walker,dest,(uint16_t)w->monument_to_position,select);
}
/* 0x004EEB60 */
void pharaoh_pyramid_block_work_tick_live(const PharaohPyramidBlockWorkContext *c,int32_t part,int32_t walker)
{
    PharaohBuildingTypeRecord *b=&c->buildings[part];
    PharaohWalkerQueryRecord *w=&c->walkers[walker];
    uint8_t failed=0,ready=0,travelling=0;
    if(w->type==WalkerTypeStoneMason){failed=12;ready=16;travelling=15;}
    else if(w->type==WalkerTypeBricklayer){failed=9;ready=9;travelling=15;}
    const int32_t root=part-b->subtype;
    PharaohBuildingTypeRecord *main=&c->buildings[root];
    const uint8_t kind=main->pyramid_size_variant;
    if(main->monument_remaining_blocks<1){finish(w,failed);return;}
    if(b->pyramid_worker_id_64!=walker && pharaoh_pyramid_worker_claim_active(c->summary,part)){
        if(ready==failed)finish(w,failed);
        else if(b->pyramid_work_phase==1)travel(c,walker,ready,0);
        else pharaoh_pyramid_worker_select_piece(c->selection,walker,1,failed,ready,travelling);
        return;
    }
    const int32_t delay=b->pyramid_work_phase==0?(int32_t)((uint32_t)*c->build_delay_a+(uint32_t)*c->build_delay_b):*c->remove_delay;
    w->wait_ticks=(int16_t)((uint16_t)w->wait_ticks+1u);
    if(w->wait_ticks<delay)return;
    b->pyramid_worker_id_64=0;
    main->monument_remaining_blocks=(int16_t)((uint16_t)main->monument_remaining_blocks-1u);
    w->wait_ticks=0;
    if(b->pyramid_work_phase==0){
        ++b->pyramid_work_column;
        int32_t count=6;
        if(*c->pyramid_style==1)count=c->style_one_layer_flags[kind*6+b->pyramid_work_row]?3:6;
        else if(*c->pyramid_style==5 && root==part)count=1;
        if(b->pyramid_work_column>=count){
            if(b->pyramid_work_row<b->pyramid_target_layers){
                if(b->pyramid_work_column>count){++b->pyramid_work_row;b->pyramid_work_column=1;}
            }else{b->pyramid_work_phase=1;b->pyramid_work_column=(uint8_t)count;}
        }
    }else{
        --b->pyramid_work_column;
        if(b->pyramid_work_column<b->pyramid_ramp1_height)b->pyramid_ramp1_height=0;
        if(b->pyramid_work_column<b->pyramid_ramp2_height)b->pyramid_ramp2_height=0;
    }
    const int32_t rotation=*c->view_orientation/2;
    pharaoh_pyramid_update_piece_image(c->image,part,rotation,kind);
    if(main->monument_remaining_blocks==0)pharaoh_pyramid_update_auxiliary_reservation(c->demolition,root,0);
    if(*c->pyramid_style==3 && main->monument_remaining_blocks==0){
        for(int32_t i=0;i<(*c->pyramid_style==5?c->mastaba_parts:c->pyramid_parts)[kind];++i){
            PharaohBuildingTypeRecord *piece=&c->buildings[root+i];
            if(piece->pyramid_ramp1_height!=0 || piece->pyramid_ramp2_height!=0){
                piece->pyramid_ramp1_height=0;piece->pyramid_ramp2_height=0;
                pharaoh_pyramid_update_piece_image(c->image,root+i,rotation,kind);
            }
        }
    }else if(b->pyramid_work_phase==1 && c->buildings[part-b->subtype].pyramid_work_phase!=0){
        if(ready==0)finish(w,failed);else travel(c,walker,ready,1);
    }else pharaoh_pyramid_worker_select_piece(c->selection,walker,0,failed,ready,travelling);
}
