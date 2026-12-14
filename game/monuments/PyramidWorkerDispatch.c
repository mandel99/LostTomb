#include "monuments/PyramidWorkerDispatch.h"
/* 0x004F0190 */
int32_t PyramidAssignWorkerMode1(const PyramidWorkerDispatchContext *c,
    int32_t arg1, int32_t arg2, int32_t walker)
{
    if (*c->pyramidStyle == 5) return 0;
    return c->assignWorker(c->userData, arg1, arg2, walker, 1);
}
/* 0x004F01C0 */
int32_t PyramidAssignWorkerMode0(const PyramidWorkerDispatchContext *c,
    int32_t arg1, int32_t arg2, int32_t walker)
{
    return c->assignWorker(c->userData, arg1, arg2, walker, 0);
}
/* 0x004BC480 */
int32_t PyramidDispatchWorkerMode0(const PyramidWorkerDispatchContext *c,
    int32_t arg1, int32_t arg2, int32_t walker)
{
    return PyramidAssignWorkerMode0(c, arg1, arg2, walker);
}
