# Kanban com Desfazer — Pilha em C + Web em Python

Editor de quadro Kanban com cinco colunas (**Backlog** (ideias), **A fazer**, **Em progresso**,
**Em revisão**, **Feito**). Cada cartão tem prioridade (Baixa, Média, Alta), data/hora de criação
e um prazo opcional. Toda ação do usuário (inserir, mover/reordenar, deletar) é guardada numa **pilha** escrita
em C. O botão **Desfazer** e o atalho **Ctrl+Z** fazem `pop` dessa pilha e revertem a última
ação, inclusive trazendo de volta um cartão deletado sem querer.

A lógica e os dados vivem numa biblioteca dinâmica em C (`.dll` no Windows, `.so` no
Linux/macOS). A interface web é feita em Python com **Flask**, que chama a biblioteca via
**ctypes** (CPython).

## Por que uma pilha?

Desfazer é naturalmente **LIFO**: a última coisa feita é a primeira a ser desfeita.

| Operação | Onde | O que faz |
|---|---|---|
| `push` | `stack_push` | cada inserção, movimento ou deleção empilha uma `Action` com tudo o que é preciso para revertê-la |
| `pop` | `stack_pop` | `kb_undo` desempilha a última ação e aplica o inverso |
| `top` | `stack_top` | consulta a próxima ação a ser desfeita sem remover |
| `is_empty` | `stack_is_empty` | habilita/desabilita o Desfazer |

Como a pilha é estritamente LIFO, quando uma ação é desfeita o quadro está exatamente como
estava logo depois dela, então as posições gravadas continuam válidas.

O botão *Histórico* revela a pilha ao vivo na lateral (o topo é a próxima ação a ser desfeita).

## Estrutura

```
Quadro-kanban/
├── include/
│   ├── stack.h        # pilha encadeada: Action, StackNode, push/pop/top
│   └── kanban.h       # API pública exportada pela biblioteca (kb_*)
├── src/
│   ├── stack.c        # implementação da pilha (malloc/free por nó)
│   ├── kanban.c       # quadro: colunas como vetores dinâmicos de Card*
│   └── main.c         # demonstração + autoteste em C (asserts)
├── web/
│   ├── kanban.py      # ponte ctypes: carrega a .dll/.so e declara as assinaturas
│   ├── app.py         # servidor Flask e API REST
│   ├── test_app.py    # teste de integração Python <-> C
│   └── templates/
│       └── index.html # interface (arrastar e soltar, Ctrl+Z, histórico recolhível)
├── build.py           # compila a biblioteca e o autoteste
└── requirements.txt
```

## Estruturas em C

- **Pilha** (`stack.h`): lista encadeada. Cada `push` faz `malloc` de um `StackNode` cujo
  `next` aponta para o antigo topo; cada `pop` faz `free` do nó.
- **Coluna** (`kanban.c`): vetor dinâmico `Card **items` que dobra de capacidade com
  `realloc`. Inserir no início/meio usa `memmove` para abrir espaço; remover fecha o buraco.
- **Cartão**: `struct Card { int id; char *title; int priority; long long created, due; }`.
  O título é copiado para o heap; `created` é gravado em C com `time(NULL)` e `due` vem em
  segundos Unix (0 = sem prazo). Como o cartão inteiro vai para a pilha, desfazer uma deleção
  devolve também prioridade e datas.
- **Posse de memória**: um cartão deletado sai da coluna mas **não** é liberado. O ponteiro
  passa a pertencer à `Action` na pilha, para o Desfazer poder devolvê-lo. `kb_destroy`
  libera tanto os cartões das colunas quanto os que só existem no histórico.
- O Python só enxerga um ponteiro opaco (`Board *`). `kb_history_get` devolve dados por
  **ponteiros de saída** (`int *type`, `const char **title`, ...).

## Instalação em outro computador

### 1. Pré-requisitos

| Programa | Onde baixar | Observação |
|---|---|---|
| **Python 3.10+** | https://www.python.org/downloads/ | No Windows, marque **"Add Python to PATH"** ao instalar |
| **Git** | https://git-scm.com/downloads | Só para baixar o código (ou use *Code → Download ZIP* no GitHub) |

Não é preciso instalar compilador C: se a máquina não tiver `gcc` ou `clang`, o `build.py`
usa o pacote `ziglang`, que o `pip` instala junto com o Flask.

No **Ubuntu/Debian**, instale também o módulo de ambientes virtuais (sem ele o
`python3 -m venv` falha com *ensurepip is not available*):

```bash
sudo apt install python3-venv
```

Confira no terminal:

```bash
python --version   # Windows (ou: py --version)
python3 --version  # Linux / macOS
git --version
```

### 2. Baixar, instalar e rodar

**Windows (PowerShell)**

```powershell
git clone https://github.com/nmmari/Quadro-kanban.git
cd Quadro-kanban
python -m venv .venv
.venv\Scripts\python.exe -m pip install -r requirements.txt
.venv\Scripts\python.exe build.py
.venv\Scripts\python.exe web\app.py
```

**Linux / macOS (Terminal)**

```bash
git clone https://github.com/nmmari/Quadro-kanban.git
cd Quadro-kanban
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements.txt
.venv/bin/python build.py
.venv/bin/python web/app.py
```

Abra **http://127.0.0.1:5000** no navegador. O servidor fica ligado enquanto o terminal
estiver aberto; para parar, pressione **Ctrl+C**.

### 3. O que cada passo faz

| Comando | Para quê |
|---|---|
| `git clone` | Baixa o código do GitHub |
| `python -m venv .venv` | Cria um ambiente Python isolado só para este projeto |
| `pip install -r requirements.txt` | Instala Flask e `ziglang` (compilador C de reserva) |
| `build.py` | Compila o C em `build/kanban.dll` (Windows) ou `build/libkanban.so` (Linux/macOS) e roda o autoteste, que termina com `OK` |
| `web/app.py` | Liga o servidor web |

A pasta `build/` não vai para o GitHub: a biblioteca é compilada em cada máquina, para o
sistema dela. Para forçar um compilador no Linux/macOS: `CC=clang .venv/bin/python build.py`.

### 4. Para rodar de novo depois

Basta entrar na pasta e ligar o servidor (o `build.py` só precisa rodar de novo se o código C mudar).

**Windows (PowerShell)**

```powershell
cd Quadro-kanban
.venv\Scripts\python.exe web\app.py
```

**Linux / macOS (Terminal)**

```bash
cd Quadro-kanban
.venv/bin/python web/app.py
```

### 5. Problemas comuns

| Sintoma | Solução |
|---|---|
| `python não é reconhecido` | Reinstale o Python marcando "Add Python to PATH", ou use `py` no lugar de `python` |
| `python: command not found` (Linux) | No Linux o comando é `python3`; depois de criar o `.venv`, use sempre `.venv/bin/python` |
| `ensurepip is not available` ao criar o `.venv` | Ubuntu/Debian: `sudo apt install python3-venv`, apague a pasta `.venv` e crie de novo |
| `ModuleNotFoundError: No module named 'flask'` | O comando foi rodado com o Python do sistema; use `.venv/bin/python` (Linux/macOS) ou `.venv\Scripts\python.exe` (Windows) |
| `Repository not found` no `git clone` | Confira o endereço: o repositório é `Quadro-kanban`, com hífen |
| `Biblioteca não encontrada em build/...` | Rode `build.py` e leia o erro que ele mostrar |
| `Nenhum compilador C encontrado` | Rode de novo `pip install -r requirements.txt` (instala o `ziglang`) |
| `TemplateNotFound: index.html` / erro 500 ao abrir a página | O arquivo da interface precisa se chamar exatamente `web/templates/index.html` (com `.html`). Ao subir pelo site do GitHub, confira a extensão |
| A página não abre | O terminal com `app.py` precisa continuar aberto; use `http://127.0.0.1:5000` |
| `Address already in use` / porta 5000 ocupada | Feche o outro servidor (Ctrl+C) ou outro programa que use a porta 5000 |
| No macOS, a porta 5000 já está em uso | Desligue *Receptor AirPlay* em Ajustes do Sistema → Geral → AirDrop e Handoff |

O servidor só aceita acessos do próprio computador. Cada pessoa roda a sua cópia e tem o
seu próprio quadro, que começa vazio e é apagado quando o servidor é desligado.

### Testes

Rode com o Python do `.venv` (é ele que tem o Flask instalado):

**Windows (PowerShell)**

```powershell
.venv\Scripts\python.exe build.py          # autoteste em C (src/main.c) -> imprime o quadro e "OK"
.venv\Scripts\python.exe web\test_app.py   # integração Flask -> ctypes -> C -> "OK"
```

**Linux / macOS (Terminal)**

```bash
.venv/bin/python build.py          # autoteste em C (src/main.c) -> imprime o quadro e "OK"
.venv/bin/python web/test_app.py   # integração Flask -> ctypes -> C -> "OK"
```

## Como usar

Colunas por cor: **Backlog** em ardósia, **A fazer** em vermelho, **Em progresso** em laranja,
**Em revisão** em azul, **Feito** em verde.

- **Adicionar**: clique *Adicionar tarefa* na coluna, escreva o título, escolha a prioridade e,
  se quiser, um prazo. *Enter* salva, *Esc* cancela. O cartão entra no fim da coluna.
- **No cartão**: etiqueta de prioridade, data/hora de criação e prazo. Prazo vencido aparece
  como *Atrasada*; prazo nas próximas 24 h, como *Vence* (exceto na coluna Feito).
- **Reordenar (início, meio ou fim)**: arraste o cartão para cima ou para baixo na coluna;
  soltar sobre um cartão insere antes dele, soltar na área vazia leva ao fim.
- **Trocar de coluna**: arraste para outra coluna ou use ◀ ▶.
- **Deletar**: ícone de lixeira. Um aviso com o botão *Desfazer* aparece por alguns segundos.
- **Desfazer**: botão *Desfazer* ou **Ctrl+Z** (fora do campo de texto).
- **Ver a pilha**: o botão *Histórico (n)* mostra/esconde a pilha de ações.

## API REST

Todas as rotas respondem com o estado completo `{columns, history}`; erro → HTTP 400 com `error`.

| Método | Rota | Corpo | Função C |
|---|---|---|---|
| GET | `/api/board` | — | `kb_count`, `kb_card_*`, `kb_history_get` |
| POST | `/api/cards` | `{col, pos, title, priority, due}` (`pos = -1` → fim; `priority` 0–2; `due` em segundos Unix, 0 = sem prazo) | `kb_add` |
| DELETE | `/api/cards/<col>/<pos>` | — | `kb_delete` |
| POST | `/api/move` | `{from_col, from_pos, to_col, to_pos}` | `kb_move` |
| POST | `/api/undo` | — | `kb_undo` |
