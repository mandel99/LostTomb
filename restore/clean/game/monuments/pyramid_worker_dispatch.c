#include "pharaoh/monuments/pyramid_worker_dispatch.h"
/* 0x004F0190 */
int32_t pharaoh_pyramid_assign_worker_mode1(const PharaohPyramidWorkerDispatchContext *c,
    int32_t arg1, int32_t arg2, int32_t walker)
{
    if (*c->pyramid_style == 5) return 0;
    return c->assign_worker(c->user_data, arg1, arg2, walker, 1);
}
/* 0x004F01C0 */
int32_t pharaoh_pyramid_assign_worker_mode0(const PharaohPyramidWorkerDispatchContext *c,
    int32_t arg1, int32_t arg2, int32_t walker)
{
    return c->assign_worker(c->user_data, arg1, arg2, walker, 0);
}
/* 0x004BC480 */
int32_t pharaoh_pyramid_dispatch_worker_mode0(const PharaohPyramidWorkerDispatchContext *c,
    int32_t arg1, int32_t arg2, int32_t walker)
{
    return pharaoh_pyramid_assign_worker_mode0(c, arg1, arg2, walker);
}
