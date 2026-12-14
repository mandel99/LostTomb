#include "core/IntrusiveList.h"

/* Complete C translation of Pharaoh.exe 0x00540590. */
void IntrusiveListInsertBefore(
    IntrusiveListNode *node, IntrusiveListNode *position)
{
    node->next = position;
    node->previous = position->previous;
    position->previous->next = node;
    position->previous = node;
}

/* Complete C translation of Pharaoh.exe 0x005404B0. */
void IntrusiveListAppend(IntrusiveList *list,
    IntrusiveListNode *node)
{
    node->previous = list->last;
    if (list->last != 0) list->last->next = node;
    node->next = 0;
    IntrusiveListNode *const first = list->first;
    list->last = node;
    if (first == 0) list->first = node;
}

/* Complete C translation of Pharaoh.exe 0x00540540. */
void IntrusiveListPrepend(IntrusiveList *list,
    IntrusiveListNode *node)
{
    node->next = list->first;
    if (list->first != 0) list->first->previous = node;
    node->previous = 0;
    IntrusiveListNode *const last = list->last;
    list->first = node;
    if (last == 0) list->last = node;
}
