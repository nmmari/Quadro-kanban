/**
 * @file stack.h
 * @brief Pilha encadeada (LIFO) de ações do usuário — a estrutura que alimenta o "Desfazer".
 *
 * Cada nó é alocado com malloc no push e liberado com free no pop.
 * A última ação feita é sempre a primeira a ser desfeita.
 */
#ifndef STACK_H
#define STACK_H

struct Card; /* definido em kanban.c; a pilha só guarda o ponteiro */

/** Tipos de ação registrados no histórico. */
typedef enum {
    ACTION_ADD = 0,    /**< cartão inserido */
    ACTION_DELETE = 1, /**< cartão removido */
    ACTION_MOVE = 2    /**< cartão movido/reordenado */
} ActionType;

/**
 * @brief Uma ação com tudo o que é preciso para revertê-la.
 *
 * "from" é onde o cartão estava antes da ação; "to" é onde ficou depois.
 * Campos sem sentido para o tipo valem -1 (ADD não tem from, DELETE não tem to).
 */
typedef struct {
    ActionType type;
    struct Card *card; /**< no DELETE a pilha passa a ser dona do cartão */
    int from_col, from_pos;
    int to_col, to_pos;
} Action;

/** Nó da lista encadeada que forma a pilha. */
typedef struct StackNode {
    Action action;
    struct StackNode *next; /**< nó logo abaixo no topo */
} StackNode;

/** Pilha: ponteiro para o topo e quantidade de elementos. */
typedef struct {
    StackNode *top;
    int size;
} Stack;

/** @brief Deixa a pilha vazia (não libera nada). */
void stack_init(Stack *s);

/**
 * @brief Empilha uma cópia de @p a.
 * @return 0 em sucesso, -1 se faltar memória.
 */
int stack_push(Stack *s, Action a);

/**
 * @brief Desempilha o topo, copiando-o para @p out (se não for NULL).
 * @return 0 em sucesso, -1 se a pilha estiver vazia.
 */
int stack_pop(Stack *s, Action *out);

/** @brief Topo da pilha sem removê-lo, ou NULL se vazia. */
const Action *stack_top(const Stack *s);

/** @brief 1 se a pilha está vazia, 0 caso contrário. */
int stack_is_empty(const Stack *s);

/**
 * @brief Lê o elemento a @p depth posições do topo (0 = topo), sem alterar a pilha.
 * Só para exibir o histórico na interface; o Desfazer usa apenas push/pop/top.
 * @return ponteiro para a ação ou NULL se @p depth estiver fora da pilha.
 */
const Action *stack_peek_at(const Stack *s, int depth);

#endif /* STACK_H */
