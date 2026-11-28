#include "list.h"
#include <stdlib.h>
#include <stdio.h>
#include <limits.h>

/*
 * Return the address of the pointer at a specified position.
 * Uses one-based indexing.
 *
 * For insertion, index length + 1 is valid.
 * Returns NULL for invalid positions or lists.
 */
static node_t **position(list_t *l, int index)
{
    if (l == NULL || index < 1)
        return NULL;

    node_t **current = &l->head;

    while (index > 1 && *current != NULL) {
        current = &(*current)->next;
        index--;
    }

    return index == 1 ? current : NULL;
}

/* Allocate and initialize an empty linked list. */
list_t *list_alloc(void)
{
    list_t *l = malloc(sizeof(list_t));

    if (l == NULL) {
        perror("Unable to allocate list");
        return NULL;
    }

    l->head = NULL;

    return l;
}

/* Free every node and the list structure. */
void list_free(list_t *l)
{
    if (l == NULL)
        return;

    node_t *current = l->head;

    while (current != NULL) {
        node_t *next = current->next;

        free(current);
        current = next;
    }

    l->head = NULL;
    free(l);
}

/* Return the number of elements in the list. */
int list_length(list_t *l)
{
    if (l == NULL)
        return 0;

    int length = 0;
    const node_t *current = l->head;

    while (current != NULL) {
        if (length == INT_MAX)
            return INT_MAX;

        length++;
        current = current->next;
    }

    return length;
}

/* Insert a value at a valid one-based position. */
void list_add_at_index(list_t *l, int value, int index)
{
    node_t **target = position(l, index);

    if (target == NULL)
        return;

    node_t *new_node = malloc(sizeof(node_t));

    if (new_node == NULL) {
        perror("Unable to allocate node");
        exit(EXIT_FAILURE);
    }

    new_node->value = value;
    new_node->next = *target;

    *target = new_node;
}

/* Insert an element at the beginning in O(1) time. */
void list_add_to_front(list_t *l, int value)
{
    if (l == NULL)
        return;

    list_add_at_index(l, value, 1);
}

/* Append an element using a single traversal. */
void list_add_to_back(list_t *l, int value)
{
    if (l == NULL)
        return;

    node_t *new_node = malloc(sizeof(node_t));

    if (new_node == NULL) {
        perror("Unable to allocate node");
        exit(EXIT_FAILURE);
    }

    new_node->value = value;
    new_node->next = NULL;

    node_t **current = &l->head;

    while (*current != NULL)
        current = &(*current)->next;

    *current = new_node;
}

/* Remove an element at a valid one-based position. */
int list_remove_at_index(list_t *l, int index)
{
    node_t **target = position(l, index);

    if (target == NULL || *target == NULL)
        return -1;

    node_t *removed = *target;
    int value = removed->value;

    *target = removed->next;

    free(removed);

    return value;
}

/* Remove the first element in O(1) time. */
int list_remove_from_front(list_t *l)
{
    if (l == NULL || l->head == NULL)
        return -1;

    return list_remove_at_index(l, 1);
}

/* Remove the last element using a single traversal. */
int list_remove_from_back(list_t *l)
{
    if (l == NULL || l->head == NULL)
        return -1;

    node_t **current = &l->head;

    while ((*current)->next != NULL)
        current = &(*current)->next;

    node_t *removed = *current;
    int value = removed->value;

    *current = NULL;

    free(removed);

    return value;
}

/* Return the element at a given one-based index. */
int list_get_elem_at(list_t *l, int index)
{
    node_t **target = position(l, index);

    if (target == NULL || *target == NULL)
        return -1;

    return (*target)->value;
}

/* Return the position of the first matching value. */
int list_get_index_of(list_t *l, int value)
{
    if (l == NULL)
        return -1;

    int index = 1;
    const node_t *current = l->head;

    while (current != NULL) {
        if (current->value == value)
            return index;

        if (index == INT_MAX)
            return -1;

        index++;
        current = current->next;
    }

    return -1;
}

/* Return 1 if the value exists, otherwise return 0. */
int list_is_in(list_t *l, int value)
{
    return list_get_index_of(l, value) != -1;
}

/*
 * Convert the list into a bounded, null-terminated string.
 *
 * Example: 10->20->30->NULL
 *
 * Reserve sufficient space for the terminating NULL text.
 * If the buffer cannot hold the entire list, include only
 * complete elements rather than partially formatted values.
 */
void list_format(list_t *l, char *buf, size_t cap)
{
    if (buf == NULL || cap == 0)
        return;

    buf[0] = '\0';

    if (cap < sizeof("NULL")) {
        snprintf(buf, cap, "%s", "NULL");
        return;
    }

    size_t used = 0;

    const node_t *current =
        l != NULL ? l->head : NULL;

    while (current != NULL) {
        char element[sizeof(int) * CHAR_BIT + 4];

        int written = snprintf(
            element,
            sizeof(element),
            "%d->",
            current->value
        );

        if (written < 0 ||
            (size_t)written >= sizeof(element))
            break;

        /*
         * Reserve room for "NULL" and the terminating
         * null character.
         */
        if ((size_t)written >
            cap - used - sizeof("NULL"))
            break;

        snprintf(
            buf + used,
            cap - used,
            "%s",
            element
        );

        used += (size_t)written;
        current = current->next;
    }

    snprintf(buf + used, cap - used, "%s", "NULL");
}