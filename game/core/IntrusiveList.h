#pragma once

typedef struct IntrusiveListNode {
    struct IntrusiveListNode *next;
    struct IntrusiveListNode *previous;
} IntrusiveListNode;

/* The native list object: first node at +0, last node at +4. */
typedef struct IntrusiveList {
    IntrusiveListNode *first;
    IntrusiveListNode *last;
} IntrusiveList;

void IntrusiveListInsertBefore(
    IntrusiveListNode *node, IntrusiveListNode *position);
/* Thiscall methods 0x005404B0 and 0x00540540 (ECX = list). */
void IntrusiveListAppend(IntrusiveList *list,
    IntrusiveListNode *node);
void IntrusiveListPrepend(IntrusiveList *list,
    IntrusiveListNode *node);
