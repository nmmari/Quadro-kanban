"""Teste de integração Python <-> C pela API HTTP. Uso: python web/test_app.py"""
from app import app

c = app.test_client()
titles = lambda s, col: [card["title"] for card in s["columns"][col]["cards"]]

c.post("/api/cards", json={"col": 0, "pos": -1, "title": "Café"})
c.post("/api/cards", json={"col": 0, "pos": 0, "title": "Ação"})       # acentos via UTF-8
s = c.post("/api/cards", json={"col": 0, "pos": 1, "title": "Meio"}).json
assert titles(s, 0) == ["Ação", "Meio", "Café"], s

s = c.post("/api/move", json={"from_col": 0, "from_pos": 0, "to_col": 2, "to_pos": -1}).json
assert titles(s, 2) == ["Ação"] and s["history"][0]["action"] == "Moveu"
s = c.delete("/api/cards/0/1").json
assert titles(s, 0) == ["Meio"]

s = c.post("/api/undo").json                                            # desfaz o delete
assert titles(s, 0) == ["Meio", "Café"]
s = c.post("/api/undo").json                                            # desfaz o move
assert titles(s, 0) == ["Ação", "Meio", "Café"] and titles(s, 2) == []

s = c.post("/api/cards", json={"col": 4, "title": "Prazo", "priority": 2, "due": 1900000000}).json
card = s["columns"][4]["cards"][0]
assert card["priority"] == 2 and card["due"] == 1900000000 and card["created"] > 0, card
c.post("/api/undo")
assert c.post("/api/cards", json={"col": 0, "title": "x", "priority": 3}).status_code == 400
assert c.post("/api/cards", json={"col": 0, "title": "x", "due": -1}).status_code == 400
assert c.post("/api/cards", json={"col": 9, "title": "x"}).status_code == 400
assert c.post("/api/cards", json={"col": 0, "title": "  "}).status_code == 400
assert c.post("/api/move", json={"from_col": "0"}).status_code == 400
assert c.delete("/api/cards/0/99").status_code == 400
for _ in range(3):
    c.post("/api/undo")
assert c.post("/api/undo").status_code == 400                          # pilha vazia
print("OK")
