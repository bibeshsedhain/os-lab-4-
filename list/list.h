#ifndef LIST_H
#define LIST_H

#include <stddef.h>

/* Linked-list node. */
typedef struct node {
    int value;
    struct node *next;
} node_t;

/* Linked-list structure. */
typedef struct {
    node_t *head;
} list_t;

/* Memory management. */
list_t *list_alloc(void);
void list_free(list_t *l);

/* List information. */
int list_length(list_t *l);

/* Insertion operations. */
void list_add_to_front(list_t *l, int value);
void list_add_to_back(list_t *l, int value);
void list_add_at_index(list_t *l, int value, int index);

/* Removal operations. */
int list_remove_at_index(list_t *l, int index);
int list_remove_from_front(list_t *l);
int list_remove_from_back(list_t *l);

/* Search operations. */
int list_get_elem_at(list_t *l, int index);
int list_get_index_of(list_t *l, int value);
int list_is_in(list_t *l, int value);

/* Format the list for transmission. */
void list_format(list_t *l, char *buf, size_t cap);

#endif