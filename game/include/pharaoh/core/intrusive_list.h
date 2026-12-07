#ifndef PHARAOH_CORE_INTRUSIVE_LIST_H
#define PHARAOH_CORE_INTRUSIVE_LIST_H

typedef struct PharaohIntrusiveListNode {
    struct PharaohIntrusiveListNode *next;
    struct PharaohIntrusiveListNode *previous;
} PharaohIntrusiveListNode;

/* The native list object: first node at +0, last node at +4. */
typedef struct PharaohIntrusiveList {
    PharaohIntrusiveListNode *first;
    PharaohIntrusiveListNode *last;
} PharaohIntrusiveList;

void pharaoh_intrusive_list_insert_before(
    PharaohIntrusiveListNode *node, PharaohIntrusiveListNode *position);
/* Thiscall methods 0x005404B0 and 0x00540540 (ECX = list). */
void pharaoh_intrusive_list_append(PharaohIntrusiveList *list,
    PharaohIntrusiveListNode *node);
void pharaoh_intrusive_list_prepend(PharaohIntrusiveList *list,
    PharaohIntrusiveListNode *node);

#endif
