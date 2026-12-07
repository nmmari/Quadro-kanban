"""Ponte ctypes entre Python e a biblioteca C do quadro Kanban (kanban.dll / libkanban.so)."""
import ctypes
import sys
from pathlib import Path

_BUILD = Path(__file__).resolve().parent.parent / "build"
_LIB_PATH = _BUILD / ("kanban.dll" if sys.platform == "win32" else "libkanban.so")

ACTION_NAMES = {0: "Inseriu", 1: "Deletou", 2: "Moveu"}


def _load():
    """Carrega a biblioteca e declara as assinaturas de cada função C."""
    if not _LIB_PATH.exists():
        sys.exit(f"Biblioteca não encontrada em {_LIB_PATH}. Rode antes: python build.py")
    lib = ctypes.CDLL(str(_LIB_PATH))
    p, i, s, ll = ctypes.c_void_p, ctypes.c_int, ctypes.c_char_p, ctypes.c_longlong
    pi = ctypes.POINTER(ctypes.c_int)
    signatures = {
        "kb_create": ([], p),
        "kb_destroy": ([p], None),
        "kb_column_name": ([i], s),
        "kb_add": ([p, i, i, s, i, ll], i),
        "kb_delete": ([p, i, i], i),
        "kb_move": ([p, i, i, i, i], i),
        "kb_undo": ([p], i),
        "kb_count": ([p, i], i),
        "kb_card_id": ([p, i, i], i),
        "kb_card_title": ([p, i, i], s),
        "kb_card_priority": ([p, i, i], i),
        "kb_card_created": ([p, i, i], ll),
        "kb_card_due": ([p, i, i], ll),
        "kb_history_size": ([p], i),
        "kb_history_get": ([p, i, pi, pi, pi, ctypes.POINTER(s)], i),
    }
    for name, (args, res) in signatures.items():
        fn = getattr(lib, name)
        fn.argtypes, fn.restype = args, res
    return lib


class Board:
    """Quadro Kanban cujo estado e histórico vivem na memória da biblioteca C."""

    COLUMNS = 5

    def __init__(self):
        """Cria o quadro em C (malloc) e guarda o ponteiro opaco."""
        self._lib = _load()
        self._ptr = self._lib.kb_create()
        if not self._ptr:
            raise MemoryError("kb_create falhou")
        self.column_names = [self._lib.kb_column_name(c).decode() for c in range(self.COLUMNS)]

    def __del__(self):
        """Libera toda a memória do quadro no lado C."""
        if getattr(self, "_ptr", None):
            self._lib.kb_destroy(self._ptr)
            self._ptr = None

    def add(self, col, pos, title, priority=1, due=0):
        """Insere um cartão em (col, pos); pos=-1 insere no fim.

        priority: 0 baixa, 1 média, 2 alta. due: prazo em segundos Unix (0 = sem prazo).
        Retorna o id ou -1.
        """
        return self._lib.kb_add(self._ptr, col, pos, title.encode("utf-8"), priority, due)

    def delete(self, col, pos):
        """Remove o cartão em (col, pos). Retorna True se removeu."""
        return self._lib.kb_delete(self._ptr, col, pos) == 0

    def move(self, from_col, from_pos, to_col, to_pos):
        """Move/reordena um cartão. to_pos é o índice no destino após a retirada."""
        return self._lib.kb_move(self._ptr, from_col, from_pos, to_col, to_pos) == 0

    def undo(self):
        """Desfaz a última ação (pop na pilha). Retorna True se havia o que desfazer."""
        return self._lib.kb_undo(self._ptr) >= 0

    def history(self):
        """Lista as ações da pilha, do topo (próxima a desfazer) para a base."""
        t, fc, tc, title = ctypes.c_int(), ctypes.c_int(), ctypes.c_int(), ctypes.c_char_p()
        name = lambda c: self.column_names[c] if c >= 0 else None  # -1 = sem coluna
        items = []
        for depth in range(self._lib.kb_history_size(self._ptr)):
            # ponteiros de saída: o C escreve direto nessas variáveis
            self._lib.kb_history_get(self._ptr, depth, ctypes.byref(t), ctypes.byref(fc),
                                     ctypes.byref(tc), ctypes.byref(title))
            items.append({"action": ACTION_NAMES[t.value], "title": title.value.decode("utf-8"),
                          "from": name(fc.value), "to": name(tc.value)})
        return items

    def to_dict(self):
        """Estado completo (colunas + pilha) para enviar como JSON à interface."""
        columns = []
        for c in range(self.COLUMNS):
            lib, b = self._lib, self._ptr
            cards = [{"id": lib.kb_card_id(b, c, i),
                      "title": lib.kb_card_title(b, c, i).decode("utf-8"),
                      "priority": lib.kb_card_priority(b, c, i),
                      "created": lib.kb_card_created(b, c, i),
                      "due": lib.kb_card_due(b, c, i)}
                     for i in range(lib.kb_count(b, c))]
            columns.append({"name": self.column_names[c], "cards": cards})
        return {"columns": columns, "history": self.history()}
