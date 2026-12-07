#include "pharaoh/core/intrusive_list.h"

/* Complete C translation of Pharaoh.exe 0x00540590. */
void pharaoh_intrusive_list_insert_before(
    PharaohIntrusiveListNode *node, PharaohIntrusiveListNode *position)
{
    node->next = position;
    node->previous = position->previous;
    position->previous->next = node;
    position->previous = node;
}

/* Complete C translation of Pharaoh.exe 0x005404B0. */
void pharaoh_intrusive_list_append(PharaohIntrusiveList *list,
    PharaohIntrusiveListNode *node)
{
    node->previous = list->last;
    if (list->last != 0) list->last->next = node;
    node->next = 0;
    PharaohIntrusiveListNode *const first = list->first;
    list->last = node;
    if (first == 0) list->first = node;
}

/* Complete C translation of Pharaoh.exe 0x00540540. */
void pharaoh_intrusive_list_prepend(PharaohIntrusiveList *list,
    PharaohIntrusiveListNode *node)
{
    node->next = list->first;
    if (list->first != 0) list->first->previous = node;
    node->previous = 0;
    PharaohIntrusiveListNode *const last = list->last;
    list->first = node;
    if (last == 0) list->last = node;
}
