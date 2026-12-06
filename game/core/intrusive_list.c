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
void pharaoh_intrusive_list_append(
    PharaohIntrusiveListNode **first, PharaohIntrusiveListNode **last,
    PharaohIntrusiveListNode *node)
{
    node->previous = *last;
    if (*last != 0) (*last)->next = node;
    node->next = 0;
    *last = node;
    if (*first == 0) *first = node;
}

/* Complete C translation of Pharaoh.exe 0x00540540. */
void pharaoh_intrusive_list_prepend(
    PharaohIntrusiveListNode **first, PharaohIntrusiveListNode **last,
    PharaohIntrusiveListNode *node)
{
    node->next = *first;
    if (*first != 0) (*first)->previous = node;
    node->previous = 0;
    *first = node;
    if (*last == 0) *last = node;
}
