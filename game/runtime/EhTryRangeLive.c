#include "runtime/EhTryRangeLive.h"
#include <stddef.h>
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(CrtEhTryBlock)==20,"try table stride");
_Static_assert(offsetof(CrtEhFuncInfo,tryBlockCount)==12,"try count offset");
_Static_assert(offsetof(CrtEhFuncInfo,tryBlocks)==16,"try table offset");
#endif
/* 0056172C; no fs:[0] writes in this routine. */
const CrtEhTryBlock *CrtGetRangeOfTrys(const CrtEhControlLive *c,
    const CrtEhFuncInfo *info,int32_t depth,int32_t state,uint32_t *start,uint32_t *end){
    uint32_t i=info->tryBlockCount,bound=i,upper=i;
    const CrtEhTryBlock *table=info->tryBlocks;
    while(depth>=0){
        if(i==UINT32_MAX)CrtInconsistencyLive(c);
        --i;
        const CrtEhTryBlock *p=table+(i==UINT32_MAX?(ptrdiff_t)-1:(ptrdiff_t)i);
        /* Native reads the two interval fields before testing sentinel -1. */
        const volatile CrtEhTryBlock *observed=p;
        if((observed->tryHigh<state&&state<=observed->catchHigh)||i==UINT32_MAX){--depth;upper=bound;bound=i;}
    }
    ++i;*start=i;*end=upper;
    if(upper>info->tryBlockCount||i>upper)CrtInconsistencyLive(c);
    return table+i;
}
