#include "ui/EventTextFormat.h"

/* Complete old mixed Unit00674 algorithm with real clean C children. */
void EventTextFormat(const TextPointerTable *table,
    const TokenExpansionEntry *tokens,
    const TokenExpansionOperations *operations,
    int32_t textId,char *destination,int32_t capacity)
{
    if(capacity<1) return;
    destination[0]='\0';
    const char *const source=TextPointerTableGet(table,textId);
    if(source!=0)
        (void)TokenExpand(tokens,operations,source,destination,capacity);
}

void EventTextTokensStaticInit(const EventTextTokenInit *c)
{
    *c->tokenTable = (uintptr_t)c->entries;
}
