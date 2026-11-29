#ifndef PHARAOH_CORE_INTRUSIVE_LIST_H
#define PHARAOH_CORE_INTRUSIVE_LIST_H

typedef struct PharaohIntrusiveListNode {
    struct PharaohIntrusiveListNode *next;
    struct PharaohIntrusiveListNode *previous;
} PharaohIntrusiveListNode;

void pharaoh_intrusive_list_insert_before(
    PharaohIntrusiveListNode *node, PharaohIntrusiveListNode *position);
void pharaoh_intrusive_list_append(
    PharaohIntrusiveListNode **first, PharaohIntrusiveListNode **last,
    PharaohIntrusiveListNode *node);
void pharaoh_intrusive_list_prepend(
    PharaohIntrusiveListNode **first, PharaohIntrusiveListNode **last,
    PharaohIntrusiveListNode *node);

#endif
