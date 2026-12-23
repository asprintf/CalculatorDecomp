/* Clean-room reconstruction of Nucleus PLUS circular doubly-linked list helpers
 * (csc.c equivalent, 0x0000A570..0x0000A64C). */

struct NuNode {
    struct NuNode *prev;
    struct NuNode *next;
    unsigned char priority;
};

void CSC_Place_On_List(struct NuNode **head, struct NuNode *node)
{
    struct NuNode *t = *head;

    if (t) {
        t = t->prev;
        t->next = node;
        node->prev = t;
        t = *head;
        t->prev = node;
        node->next = t;
    } else {
        *head = node;
        node->next = node;
        node->prev = node;
    }
}

void CSC_Priority_Place_On_List(struct NuNode **head, struct NuNode *node)
{
    struct NuNode *h = *head;
    struct NuNode *cur;

    if (!h) {
        *head = node;
        node->next = node;
        node->prev = node;
        return;
    }

    if (node->priority < h->priority) {
        *head = node;
        cur = h;
    } else {
        cur = h->next;
        while (cur->priority <= node->priority) {
            if (cur == h)
                break;
            cur = cur->next;
        }
        if (cur == h)
            cur = h;
    }

    cur->prev->next = node;
    node->prev = cur->prev;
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
