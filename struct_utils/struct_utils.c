#include "struct_utils.h"

#include <stdio.h>
#include <malloc.h>

// SCREEN BUFFER STUFF //

screen_buffer* init_screen_buffer(uint16_t width, uint16_t height) {
    screen_buffer* buff = calloc(1, sizeof(screen_buffer));

    if (!buff) {
        perror("Error while allocating screen buffer.\n");
        return NULL;
    }

    buff->width = width;
    buff->height = height;
    buff->mem = calloc((buff->width * buff->height * 4), sizeof(uint8_t));
    buff->z_buffer = calloc((buff->width * buff->height), sizeof(float_t));

    if (!buff->mem || !buff->z_buffer) {
        perror("Error while allocating internal buffer.\n");
        free(buff);
        return NULL;
    }

    return buff;

}

void free_screen_buffer(screen_buffer* buff) {

    if (!buff) {
        perror("Error while freeing screen buffer.\n");
        return;
    }

    if (!buff->mem || !buff->z_buffer) {
        perror("Error while freeing internal screen buffer.\n");
        free(buff);
        return;
    }

    free(buff->mem);
    free(buff->z_buffer);
    free(buff);
}

// LIST STUFF //

list_f* init_list() {
    list_f* list = malloc(sizeof(list_f));

    list->size = 5;
    list->count = 0;
    list->data = calloc(list->size, sizeof(float_t));

    return list;

}

list_f* init_list_size(uint16_t size) {
    list_f* list = malloc(sizeof(list_f));

    list->size = size;
    list->count = 0;
    list->data = calloc(list->size, sizeof(float_t));

    return list;

}

void append_el(list_f* list, float_t el) {
    if (list->size <= list->count) {
        list->size *= 2;
        float_t* temp = realloc(list->data, sizeof(float_t) * list->size);

        if (!temp) {
            printf("Error while reallocating memory!\n");
            return;
        }

        list->data = temp;
    }

    list->data[list->count++] = el;

}

void pop_back(list_f* list) {
    if (list->count >= 0) {
        list->count--;
    }
    else {
        printf("No list lmao\n");
    }
}

void free_list(list_f* list) {
    free(list->data);
    free(list);
}

// QUEUE STUFF //

node_t* create_node(void* data, uint32_t el_size) {

    node_t* to_insert = (node_t*)malloc(sizeof(node_t));

    if (to_insert == NULL) {
        return NULL;
    }

    to_insert->data = malloc(el_size);

    if (to_insert->data == NULL) {
        free(to_insert);
        return NULL;
    }

    memcpy(to_insert->data, data, el_size);
    to_insert->next = NULL;

    return to_insert;

}

queue_t* queue_init(uint32_t el_size) {

    queue_t* q = (queue_t*)malloc(sizeof(queue_t));

    if (q == NULL) {
        return NULL;
    }

    q->el_size = el_size;
    q->size = 0;
    q->head = q->tail = NULL;

    return q;

}

void enqueue(queue_t* q, void* data) {

    if ((data == NULL) || (q == NULL)) {
        printf("Invalid input data!\n");
        return;
    }

    node_t* to_insert = create_node(data, q->el_size);

    if (to_insert == NULL) {
        printf("Failed to create node!\n");
        return;
    }

    if (q->size == 0) {
        q->head = q->tail = to_insert;
    }
    else {
        q->tail->next = to_insert;
        q->tail = to_insert;
    }

    q->size++;

}

void dequeue(queue_t* q) {
    if (q == NULL) {
        printf("Invalid input data!\n");
        return;
    }

    if (q->size == 0) {
        return;
    }

    node_t* to_del = q->head;

    if (q->size == 1) {
        free(to_del->data);
        free(to_del);
        q->head = q->tail = NULL;
        q->size--;
        return;
    }

    q->head = q->head->next;
    free(to_del->data);
    free(to_del);
    q->size--;

}

void queue_front(queue_t* q, void* data) {
    if ((q == NULL) || (data == NULL)) {
        printf("Invalid input data!\n");
        return;
    }

    if (q->size == 0) {
        return;
    }

    memcpy(data, q->head->data, q->el_size);

}

void queue_free(queue_t* q) {
    
    node_t* current = q->head;

    while(current != NULL) {
        node_t* next = current->next;
        free(current->data);
        free(current);
        current = next;
    }

    q->head = NULL;
    q->tail = NULL;
    q->size = 0;
    q->el_size = 0;

    free(q);

}