/**
 * @file main.c
 * @brief Demonstração e autoteste em linha de comando do quadro Kanban com Desfazer.
 *
 * Executa operações reais no quadro e confere cada resultado com assert.
 * Se tudo passar, imprime o quadro e "OK".
 */
#undef NDEBUG /* os asserts são o teste: nunca podem sumir em build otimizado */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "kanban.h"
#include "stack.h"

/** Imprime as três colunas do quadro. */
static void print_board(const Board *b)
{
    int c, i;
    for (c = 0; c < KB_COLUMNS; c++) {
        printf("[%s]\n", kb_column_name(c));
        for (i = 0; i < kb_count(b, c); i++)
            printf("  %d. %s\n", i + 1, kb_card_title(b, c, i));
    }
}

/** Testa a pilha isoladamente: push, top, pop e ordem LIFO. */
static void test_stack(void)
{
    Stack s;
    Action a = {ACTION_ADD, NULL, -1, -1, 0, 0}, out;
    stack_init(&s);
    assert(stack_is_empty(&s) && stack_top(&s) == NULL);
    assert(stack_pop(&s, &out) == -1);
    a.to_pos = 1; stack_push(&s, a);
    a.to_pos = 2; stack_push(&s, a);
    assert(s.size == 2 && stack_top(&s)->to_pos == 2);
    assert(stack_peek_at(&s, 1)->to_pos == 1 && stack_peek_at(&s, 2) == NULL);
    assert(stack_pop(&s, &out) == 0 && out.to_pos == 2); /* último a entrar, primeiro a sair */
    assert(stack_pop(&s, &out) == 0 && out.to_pos == 1);
    assert(stack_is_empty(&s));
}

/** Testa o quadro: inserir no início/meio/fim, mover, deletar e desfazer tudo. */
static void test_board(void)
{
    Board *b = kb_create();
    int type, from, to;
    const char *title;
    assert(b != NULL);

    kb_add(b, KB_TODO, -1, "B", KB_PRIO_MEDIUM, 0);          /* fim    -> B     */
    kb_add(b, KB_TODO, 0, "A", KB_PRIO_MEDIUM, 0);           /* início -> A B   */
    kb_add(b, KB_TODO, -1, "D", KB_PRIO_MEDIUM, 0);          /* fim    -> A B D */
    kb_add(b, KB_TODO, 2, "C", KB_PRIO_MEDIUM, 0);           /* meio   -> A B C D */
    assert(kb_count(b, KB_TODO) == 4);
    assert(strcmp(kb_card_title(b, KB_TODO, 2), "C") == 0);
    assert(kb_add(b, 7, 0, "x", KB_PRIO_MEDIUM, 0) == -1 && kb_add(b, 0, 0, "", KB_PRIO_MEDIUM, 0) == -1);
    assert(kb_add(b, 0, 0, "x", 3, 0) == -1 && kb_add(b, 0, 0, "x", KB_PRIO_LOW, -5) == -1);

    /* prioridade, criação e prazo ficam no cartão e sobrevivem a delete + undo */
    kb_add(b, KB_BACKLOG, 0, "Ideia", KB_PRIO_HIGH, 1900000000LL);
    assert(kb_card_priority(b, KB_BACKLOG, 0) == KB_PRIO_HIGH);
    assert(kb_card_due(b, KB_BACKLOG, 0) == 1900000000LL && kb_card_created(b, KB_BACKLOG, 0) > 0);
    kb_delete(b, KB_BACKLOG, 0);
    kb_undo(b);
    assert(kb_card_priority(b, KB_BACKLOG, 0) == KB_PRIO_HIGH && kb_card_due(b, KB_BACKLOG, 0) == 1900000000LL);
    assert(kb_undo(b) == ACTION_ADD && kb_count(b, KB_BACKLOG) == 0);

    assert(kb_move(b, KB_TODO, 0, KB_TODO, -1) == 0);     /* reordena -> B C D A */
    assert(strcmp(kb_card_title(b, KB_TODO, 3), "A") == 0);
    assert(kb_move(b, KB_TODO, 1, KB_DOING, 0) == 0);     /* C vai para Em progresso */
    assert(kb_delete(b, KB_TODO, 0) == 0);                /* apaga B */
    assert(kb_delete(b, KB_TODO, 99) == -1);
    assert(kb_count(b, KB_TODO) == 2 && kb_count(b, KB_DOING) == 1);
    assert(kb_history_size(b) == 7);

    assert(kb_history_get(b, 0, &type, &from, &to, &title) == 0);
    assert(type == ACTION_DELETE && strcmp(title, "B") == 0);

    print_board(b);

    assert(kb_undo(b) == ACTION_DELETE);  /* B volta para o topo de A fazer */
    assert(strcmp(kb_card_title(b, KB_TODO, 0), "B") == 0);
    assert(kb_undo(b) == ACTION_MOVE);    /* C volta de Em progresso */
    assert(kb_count(b, KB_DOING) == 0 && strcmp(kb_card_title(b, KB_TODO, 1), "C") == 0);
    assert(kb_undo(b) == ACTION_MOVE);    /* A volta para o início */
    assert(strcmp(kb_card_title(b, KB_TODO, 0), "A") == 0);
    while (kb_undo(b) == ACTION_ADD) {}   /* desfaz as 4 inserções */
    assert(kb_count(b, KB_TODO) == 0 && kb_history_size(b) == 0);
    assert(kb_undo(b) == -1);

    kb_add(b, KB_DONE, 0, "deletado e nunca desfeito", KB_PRIO_MEDIUM, 0);
    kb_delete(b, KB_DONE, 0);
    kb_destroy(b); /* deve liberar também o cartão que só existe no histórico */
}

int main(void)
{
    test_stack();
    test_board();
    printf("OK\n");
    return 0;
}
