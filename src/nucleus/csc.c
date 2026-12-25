/* CFLAGS: -O2 -fno-tree-ter -fno-strict-aliasing */
/* Clean-room reconstruction of Nucleus PLUS circular doubly-linked list helpers
 * (csc.c equivalent, 0x0000A570..0x0000A64C). */

#include "nucleus.h"

void CSC_Place_On_List(struct NuNode **head, struct NuNode *node)
{
    struct NuNode *t = *head;

    if (t) {
        t = t->prev;
        node->prev = t;
        t->next = node;
        t = *head;
        node->next = t;
        t->prev = node;
    } else {
        *head = node;
        node->prev = node;
        node->next = node;
    }
}

void CSC_Priority_Place_On_List(struct NuNode **head, struct NuNode *node)
{
    struct NuNode *h = *head;
    struct NuNode *cur;

    if (!h) {
        *head = node;
        node->prev = node;
        node->next = node;
        return;
    }

    if (h->priority > node->priority) {
        *head = node;
        cur = h;
    } else {
        cur = h->next;
        while (cur->priority <= node->priority) {
            if (cur != h) {
                cur = cur->next;
            } else {
                cur = h;
                break;
            }
        }
    }

    node->prev = cur->prev;
    node->prev->next = node;
    node->next = cur;
    cur->prev = node;
}

void CSC_Remove_From_List(struct NuNode **head, struct NuNode *node)
{
    if (node->prev == node) {
        *head = 0;
    } else {
        node->prev->next = node->next;
        node->next->prev = node->prev;
        if (*head == node)
            *head = node->next;
    }
}
