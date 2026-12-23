/* Nucleus PLUS v1.15 circular doubly-linked list helpers (0x0000A570..0x0000A64C). */

struct NuNode {
    struct NuNode *next;
    struct NuNode *prev;
};

void nu_llist_place(struct NuNode **head, struct NuNode *node)
{
    if (*head) {
        node->prev = *head;
        node->next = (*head)->next;
        (*head)->next->prev = node;
        (*head)->next = node;
    } else {
        *head = node;
        node->prev = node;
        node->next = node;
    }
}

void nu_llist_remove(struct NuNode **head, struct NuNode *node)
{
    if (node->next == node) {
        *head = 0;
    } else {
        node->next->prev = node->prev;
        node->prev->next = node->next;
        if (*head == node)
            *head = node->prev;
    }
}
