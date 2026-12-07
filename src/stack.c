/**
 * @file stack.c
 * @brief Implementação da pilha encadeada de ações (ver stack.h).
 */
#include <stdlib.h>
#include "stack.h"

void stack_init(Stack *s)
{
    s->top = NULL;
    s->size = 0;
}

int stack_push(Stack *s, Action a)
{
    StackNode *node = malloc(sizeof *node);
    if (node == NULL)
        return -1;
    node->action = a;
    node->next = s->top; /* o novo nó aponta para o antigo topo */
    s->top = node;
    s->size++;
    return 0;
}

int stack_pop(Stack *s, Action *out)
{
    StackNode *node = s->top;
    if (node == NULL)
        return -1;
    if (out != NULL)
        *out = node->action;
    s->top = node->next;
    s->size--;
    free(node);
    return 0;
}

const Action *stack_top(const Stack *s)
{
    return s->top ? &s->top->action : NULL;
}

int stack_is_empty(const Stack *s)
{
    return s->top == NULL;
}

const Action *stack_peek_at(const Stack *s, int depth)
{
    const StackNode *node = s->top;
    if (depth < 0)
        return NULL;
    while (node != NULL && depth-- > 0)
        node = node->next;
    return node ? &node->action : NULL;
}
