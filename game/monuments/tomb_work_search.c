#include "pharaoh/monuments/tomb_work_search.h"
#include <string.h>
#include "pharaoh/building/building_state_ids.h"

static int32_t find_work(PharaohMonumentLaborerContext *c, PharaohMonumentJobObject *tomb, int32_t walker_id, int16_t type, uint8_t check_stage)
{
    for (int32_t id=1; id<4000; ++id) {
        const PharaohBuildingTypeRecord *b=&c->buildings[id];
        if (b->state!=BuildingStateInUse || b->building_type!=type) continue;
        if (check_stage) {
            if (b->royal_tomb_progress>=4) continue;
        }
        if (pharaoh_royal_tomb_check_work_for_walker(c,tomb,id,walker_id,1)) return id;
    }
    return 0;
}

/* 0x00545BE0 */
int32_t pharaoh_tomb_find_work_e5(PharaohMonumentLaborerContext *c, PharaohMonumentJobObject *tomb, int32_t walker_id)
{
    return find_work(c,tomb,walker_id,0xe5,0);
}

/* 0x005590C0 */
int32_t pharaoh_tomb_find_work_ea(PharaohMonumentLaborerContext *c, PharaohMonumentJobObject *tomb, int32_t walker_id)
{
    return find_work(c,tomb,walker_id,0xea,0);
}

/* 0x00556430 */
int32_t pharaoh_tomb_find_work_eb(PharaohMonumentLaborerContext *c, PharaohMonumentJobObject *tomb, int32_t walker_id)
{
    return find_work(c,tomb,walker_id,0xeb,0);
}

/* 0x0054FB40 */
int32_t pharaoh_tomb_find_work_ec(PharaohMonumentLaborerContext *c, PharaohMonumentJobObject *tomb, int32_t walker_id)
{
    return find_work(c,tomb,walker_id,0xec,1);
}

