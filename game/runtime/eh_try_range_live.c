#include "pharaoh/runtime/eh_try_range_live.h"
#include <stddef.h>
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(PharaohCrtEhTryBlock)==20,"try table stride");
_Static_assert(offsetof(PharaohCrtEhFuncInfo,try_block_count)==12,"try count offset");
_Static_assert(offsetof(PharaohCrtEhFuncInfo,try_blocks)==16,"try table offset");
#endif
/* 0056172C; no fs:[0] writes in this routine. */
const PharaohCrtEhTryBlock *pharaoh_crt_get_range_of_trys(const PharaohCrtEhControlLive *c,
    const PharaohCrtEhFuncInfo *info,int32_t depth,int32_t state,uint32_t *start,uint32_t *end){
    uint32_t i=info->try_block_count,bound=i,upper=i;
    const PharaohCrtEhTryBlock *table=info->try_blocks;
    while(depth>=0){
        if(i==UINT32_MAX)pharaoh_crt_inconsistency_live(c);
        --i;
        const PharaohCrtEhTryBlock *p=table+(i==UINT32_MAX?(ptrdiff_t)-1:(ptrdiff_t)i);
        /* Native reads the two interval fields before testing sentinel -1. */
        const volatile PharaohCrtEhTryBlock *observed=p;
        if((observed->try_high<state&&state<=observed->catch_high)||i==UINT32_MAX){--depth;upper=bound;bound=i;}
    }
    ++i;*start=i;*end=upper;
    if(upper>info->try_block_count||i>upper)pharaoh_crt_inconsistency_live(c);
    return table+i;
}
