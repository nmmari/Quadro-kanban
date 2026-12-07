"""Interface web (Flask) do quadro Kanban. Toda a lógica e o histórico ficam na biblioteca C.

Uso: python web/app.py  ->  http://127.0.0.1:5000
"""
import threading

from flask import Flask, jsonify, render_template, request

from kanban import Board

app = Flask(__name__)
# shortcut: um único quadro em memória para todos os visitantes; some ao reiniciar o servidor.
board = Board()
lock = threading.Lock()  # a biblioteca C não é thread-safe e o Flask atende em threads

MAX_TITLE = 200


def _int(data, key, default=None):
    """Lê um inteiro do JSON recebido ou lança ValueError."""
    value = data.get(key, default)
    if isinstance(value, bool) or not isinstance(value, int):
        raise ValueError(f"'{key}' deve ser inteiro")
    return value


def _reply(ok, error="Operação inválida"):
    """Responde com o estado atual do quadro (e erro 400 se a operação falhou)."""
    state = board.to_dict()
    if ok:
        return jsonify(state)
    state["error"] = error
    return jsonify(state), 400


@app.get("/")
def index():
    """Página do quadro."""
    return render_template("index.html")


@app.get("/api/board")
def get_board():
    """Estado atual: colunas, cartões e pilha de histórico."""
    with lock:
        return _reply(True)


@app.post("/api/cards")
def add_card():
    """Insere cartão. JSON: {col, pos (-1 = fim), title, priority (0-2), due (Unix s, 0 = sem prazo)}."""
    data = request.get_json(silent=True) or {}
    title = str(data.get("title", "")).strip()
    try:
        col, pos = _int(data, "col"), _int(data, "pos", -1)
        priority, due = _int(data, "priority", 1), _int(data, "due", 0)
    except ValueError as e:
        with lock:
            return _reply(False, str(e))
    with lock:
        if not title or len(title) > MAX_TITLE:
            return _reply(False, f"O título precisa ter de 1 a {MAX_TITLE} caracteres")
        if priority not in (0, 1, 2) or due < 0:
            return _reply(False, "Prioridade ou prazo inválido")
        return _reply(board.add(col, pos, title, priority, due) > 0)


@app.delete("/api/cards/<int:col>/<int:pos>")
def delete_card(col, pos):
    """Deleta o cartão em (col, pos)."""
    with lock:
        return _reply(board.delete(col, pos))


@app.post("/api/move")
def move_card():
    """Move/reordena. JSON: {from_col, from_pos, to_col, to_pos}."""
    data = request.get_json(silent=True) or {}
    try:
        args = [_int(data, k) for k in ("from_col", "from_pos", "to_col", "to_pos")]
    except ValueError as e:
        with lock:
            return _reply(False, str(e))
    with lock:
        return _reply(board.move(*args))


@app.post("/api/undo")
def undo():
    """Desfaz a última ação (pop na pilha em C)."""
    with lock:
        return _reply(board.undo(), "Nada para desfazer")


if __name__ == "__main__":
    app.run(debug=False)
