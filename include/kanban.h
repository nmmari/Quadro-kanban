/**
 * @file kanban.h
 * @brief API pública do quadro Kanban com Desfazer (exportada pela biblioteca dinâmica).
 *
 * O quadro tem 5 colunas fixas. Cada coluna é um vetor dinâmico de ponteiros
 * para cartões. Toda alteração (inserir, deletar, mover) é empilhada no
 * histórico (stack.h), e kb_undo() desempilha e reverte a última.
 *
 * Posições: índice começando em 0. Ao inserir, pos < 0 ou pos > tamanho
 * significa "no fim"; pos = 0 é "no início".
 */
#ifndef KANBAN_H
#define KANBAN_H

#ifdef _WIN32
#define KB_API __declspec(dllexport)
#else
#define KB_API
#endif

/** Quantidade de colunas do quadro. */
#define KB_COLUMNS 5

/** Índices das colunas. */
enum { KB_BACKLOG = 0, KB_TODO = 1, KB_DOING = 2, KB_REVIEW = 3, KB_DONE = 4 };

/** Prioridades de um cartão. */
enum { KB_PRIO_LOW = 0, KB_PRIO_MEDIUM = 1, KB_PRIO_HIGH = 2 };

/** Tipo opaco: o Python só enxerga um ponteiro. */
typedef struct Board Board;

/** @brief Cria um quadro vazio. @return ponteiro ou NULL se faltar memória. */
KB_API Board *kb_create(void);

/** @brief Libera o quadro, todos os cartões e todo o histórico. Aceita NULL. */
KB_API void kb_destroy(Board *b);

/** @brief Nome da coluna ("Backlog", "A fazer", "Em progresso", "Em revisão", "Feito") ou NULL. */
KB_API const char *kb_column_name(int col);

/**
 * @brief Insere um cartão na coluna @p col na posição @p pos.
 * A data de criação é registrada automaticamente (time(NULL)).
 * @param priority KB_PRIO_LOW, KB_PRIO_MEDIUM ou KB_PRIO_HIGH.
 * @param due prazo em segundos desde 1970 (Unix, UTC); 0 = sem prazo.
 * @return id do novo cartão (>= 1) ou -1 em erro.
 */
KB_API int kb_add(Board *b, int col, int pos, const char *title, int priority, long long due);

/** @brief Remove o cartão em (@p col, @p pos). @return 0 ou -1. */
KB_API int kb_delete(Board *b, int col, int pos);

/**
 * @brief Move o cartão de (@p from_col, @p from_pos) para (@p to_col, @p to_pos).
 * Serve também para reordenar dentro da mesma coluna. @p to_pos é o índice
 * no destino depois de o cartão sair da origem; < 0 significa "no fim".
 * @return 0 ou -1.
 */
KB_API int kb_move(Board *b, int from_col, int from_pos, int to_col, int to_pos);

/**
 * @brief Desfaz a última ação (pop no histórico).
 * @return o ActionType desfeito (0 add, 1 delete, 2 move) ou -1 se não há o que desfazer.
 */
KB_API int kb_undo(Board *b);

/** @brief Quantidade de cartões na coluna, ou -1 se inválida. */
KB_API int kb_count(const Board *b, int col);

/** @brief Id do cartão em (@p col, @p pos), ou -1. */
KB_API int kb_card_id(const Board *b, int col, int pos);

/** @brief Título (UTF-8) do cartão em (@p col, @p pos), ou NULL. */
KB_API const char *kb_card_title(const Board *b, int col, int pos);

/** @brief Prioridade do cartão (KB_PRIO_*), ou -1. */
KB_API int kb_card_priority(const Board *b, int col, int pos);

/** @brief Criação do cartão em segundos Unix, ou -1. */
KB_API long long kb_card_created(const Board *b, int col, int pos);

/** @brief Prazo do cartão em segundos Unix (0 = sem prazo), ou -1. */
KB_API long long kb_card_due(const Board *b, int col, int pos);

/** @brief Quantidade de ações na pilha de histórico. */
KB_API int kb_history_size(const Board *b);

/**
 * @brief Lê a ação a @p depth posições do topo do histórico (0 = próxima a ser desfeita).
 * Os resultados saem pelos ponteiros de saída.
 * @return 0 ou -1 se @p depth não existe.
 */
KB_API int kb_history_get(const Board *b, int depth, int *type,
                          int *from_col, int *to_col, const char **title);

#endif /* KANBAN_H */
