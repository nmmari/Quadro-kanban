/**
 * @file kanban.c
 * @brief Quadro Kanban: colunas como vetores dinâmicos de Card* + pilha de Desfazer.
 */
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "kanban.h"
#include "stack.h"

/** Cartão de tarefa. O título é uma cópia alocada no heap. */
typedef struct Card {
    int id;
    char *title;
    int priority;       /**< KB_PRIO_* */
    long long created;  /**< segundos Unix */
    long long due;      /**< segundos Unix; 0 = sem prazo */
} Card;

/** Coluna: vetor dinâmico de ponteiros para cartões (cresce com realloc). */
typedef struct {
    Card **items;
    int count;
    int cap;
} Column;

/** Quadro: 3 colunas, histórico de ações e próximo id livre. */
struct Board {
    Column cols[KB_COLUMNS];
    Stack history;
    int next_id;
};

static const char *const COLUMN_NAMES[KB_COLUMNS] = {
    "Backlog", "A fazer", "Em progresso", "Em revisão", "Feito"};

static int valid_col(int col) { return col >= 0 && col < KB_COLUMNS; }

/** Aloca um cartão copiando o título. @return NULL se faltar memória. */
static Card *card_new(int id, const char *title, int priority, long long due)
{
    size_t len = strlen(title) + 1;
    Card *c = malloc(sizeof *c);
    if (c == NULL)
        return NULL;
    c->title = malloc(len);
    if (c->title == NULL) {
        free(c);
        return NULL;
    }
    memcpy(c->title, title, len);
    c->id = id;
    c->priority = priority;
    c->created = (long long)time(NULL);
    c->due = due;
    return c;
}

static void card_free(Card *c)
{
    if (c != NULL) {
        free(c->title);
        free(c);
    }
}

/**
 * Insere @p card em @p pos (fora de [0,count] vira "no fim"), deslocando os seguintes.
 * @return posição real em que entrou, ou -1 se o realloc falhar.
 */
static int column_insert(Column *col, int pos, Card *card)
{
    if (col->count == col->cap) {
        int cap = col->cap ? col->cap * 2 : 4;
        Card **grown = realloc(col->items, (size_t)cap * sizeof *grown);
        if (grown == NULL)
            return -1;
        col->items = grown;
        col->cap = cap;
    }
    if (pos < 0 || pos > col->count)
        pos = col->count;
    memmove(col->items + pos + 1, col->items + pos,
            (size_t)(col->count - pos) * sizeof *col->items);
    col->items[pos] = card;
    col->count++;
    return pos;
}

/** Tira o cartão de @p pos, fechando o buraco. @return o cartão ou NULL se pos inválida. */
static Card *column_remove(Column *col, int pos)
{
    Card *card;
    if (pos < 0 || pos >= col->count)
        return NULL;
    card = col->items[pos];
    memmove(col->items + pos, col->items + pos + 1,
            (size_t)(col->count - pos - 1) * sizeof *col->items);
    col->count--;
    return card;
}

Board *kb_create(void)
{
    Board *b = calloc(1, sizeof *b); /* zera colunas: items=NULL, count=cap=0 */
    if (b == NULL)
        return NULL;
    stack_init(&b->history);
    b->next_id = 1;
    return b;
}

void kb_destroy(Board *b)
{
    Action a;
    int c, i;
    if (b == NULL)
        return;
    /* cartões deletados só existem no histórico: liberá-los aqui */
    while (stack_pop(&b->history, &a) == 0)
        if (a.type == ACTION_DELETE)
            card_free(a.card);
    for (c = 0; c < KB_COLUMNS; c++) {
        for (i = 0; i < b->cols[c].count; i++)
            card_free(b->cols[c].items[i]);
        free(b->cols[c].items);
    }
    free(b);
}

const char *kb_column_name(int col)
{
    return valid_col(col) ? COLUMN_NAMES[col] : NULL;
}

int kb_add(Board *b, int col, int pos, const char *title, int priority, long long due)
{
    Card *card;
    Action a;
    int at;
    if (b == NULL || !valid_col(col) || title == NULL || title[0] == '\0'
        || priority < KB_PRIO_LOW || priority > KB_PRIO_HIGH || due < 0)
        return -1;
    card = card_new(b->next_id, title, priority, due);
    if (card == NULL)
        return -1;
    at = column_insert(&b->cols[col], pos, card);
    if (at < 0) {
        card_free(card);
        return -1;
    }
    a.type = ACTION_ADD;
    a.card = card;
    a.from_col = a.from_pos = -1;
    a.to_col = col;
    a.to_pos = at;
    if (stack_push(&b->history, a) != 0) { /* sem histórico não há como desfazer: reverte */
        column_remove(&b->cols[col], at);
        card_free(card);
        return -1;
    }
    return b->next_id++;
}

int kb_delete(Board *b, int col, int pos)
{
    Card *card;
    Action a;
    if (b == NULL || !valid_col(col))
        return -1;
    card = column_remove(&b->cols[col], pos);
    if (card == NULL)
        return -1;
    a.type = ACTION_DELETE;
    a.card = card; /* não liberamos: o Desfazer precisa dele de volta */
    a.from_col = col;
    a.from_pos = pos;
    a.to_col = a.to_pos = -1;
    if (stack_push(&b->history, a) != 0) {
        column_insert(&b->cols[col], pos, card); /* cabe: a capacidade não diminuiu */
        return -1;
    }
    return 0;
}

int kb_move(Board *b, int from_col, int from_pos, int to_col, int to_pos)
{
    Card *card;
    Action a;
    int at;
    if (b == NULL || !valid_col(from_col) || !valid_col(to_col))
        return -1;
    card = column_remove(&b->cols[from_col], from_pos);
    if (card == NULL)
        return -1;
    at = column_insert(&b->cols[to_col], to_pos, card);
    if (at < 0) {
        column_insert(&b->cols[from_col], from_pos, card);
        return -1;
    }
    if (from_col == to_col && from_pos == at)
        return 0; /* nada mudou: não polui o histórico */
    a.type = ACTION_MOVE;
    a.card = card;
    a.from_col = from_col;
    a.from_pos = from_pos;
    a.to_col = to_col;
    a.to_pos = at;
    if (stack_push(&b->history, a) != 0) {
        column_remove(&b->cols[to_col], at);
        column_insert(&b->cols[from_col], from_pos, card);
        return -1;
    }
    return 0;
}

int kb_undo(Board *b)
{
    Action a;
    if (b == NULL || stack_pop(&b->history, &a) != 0)
        return -1;
    /* LIFO garante que o quadro está exatamente como logo após a ação,
       então as posições gravadas continuam válidas. */
    switch (a.type) {
    case ACTION_ADD:
        card_free(column_remove(&b->cols[a.to_col], a.to_pos));
        break;
    case ACTION_DELETE:
        column_insert(&b->cols[a.from_col], a.from_pos, a.card);
        break;
    case ACTION_MOVE:
        column_remove(&b->cols[a.to_col], a.to_pos);
        column_insert(&b->cols[a.from_col], a.from_pos, a.card);
        break;
    }
    return (int)a.type;
}

int kb_count(const Board *b, int col)
{
    return (b != NULL && valid_col(col)) ? b->cols[col].count : -1;
}

/** Ponteiro para o cartão em (col, pos), ou NULL. */
static const Card *card_at(const Board *b, int col, int pos)
{
    if (b == NULL || !valid_col(col) || pos < 0 || pos >= b->cols[col].count)
        return NULL;
    return b->cols[col].items[pos];
}

int kb_card_id(const Board *b, int col, int pos)
{
    const Card *c = card_at(b, col, pos);
    return c ? c->id : -1;
}

const char *kb_card_title(const Board *b, int col, int pos)
{
    const Card *c = card_at(b, col, pos);
    return c ? c->title : NULL;
}

int kb_card_priority(const Board *b, int col, int pos)
{
    const Card *c = card_at(b, col, pos);
    return c ? c->priority : -1;
}

long long kb_card_created(const Board *b, int col, int pos)
{
    const Card *c = card_at(b, col, pos);
    return c ? c->created : -1;
}

long long kb_card_due(const Board *b, int col, int pos)
{
    const Card *c = card_at(b, col, pos);
    return c ? c->due : -1;
}

int kb_history_size(const Board *b)
{
    return b ? b->history.size : 0;
}

int kb_history_get(const Board *b, int depth, int *type,
                   int *from_col, int *to_col, const char **title)
{
    const Action *a = b ? stack_peek_at(&b->history, depth) : NULL;
    if (a == NULL)
        return -1;
    if (type) *type = (int)a->type;
    if (from_col) *from_col = a->from_col;
    if (to_col) *to_col = a->to_col;
    if (title) *title = a->card->title;
    return 0;
}
