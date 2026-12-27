"""Authenticated DARK LOGIN social API client for the R36S."""
from __future__ import annotations
import json
import os
import urllib.parse
import urllib.request

API_BASE = os.environ.get(
    "DARKZ_API_URL",
    "https://darkz-hrz-store-auth.enzolas140.workers.dev"
).rstrip("/")

def validate_message(message: str) -> str:
    body = str(message or "").strip()
    if not body:
        raise ValueError("A mensagem não pode ficar vazia.")
    if len(body) > 300:
        raise ValueError("A mensagem deve ter no máximo 300 caracteres.")
    return body

def build_request(path: str, token: str, method: str = "GET",
                  payload: dict | None = None, query: dict | None = None) -> urllib.request.Request:
    if not token or not str(token).strip():
        raise ValueError("Sessão DARK LOGIN ausente.")
    if not path.startswith("/") or path.startswith("//"):
        raise ValueError("Rota DARKZ inválida.")
    url = API_BASE + path
    if query:
        url += "?" + urllib.parse.urlencode(query)
    data = None if payload is None else json.dumps(payload, ensure_ascii=False).encode("utf-8")
    headers = {
        "Authorization": "Bearer " + str(token),
        "Accept": "application/json",
        "User-Agent": "DARKZ-HRZ-STORE-R36S/1.0",
    }
    if data is not None:
        headers["Content-Type"] = "application/json"
    return urllib.request.Request(url, data=data, headers=headers, method=method)

def _read(request: urllib.request.Request, timeout: int = 12) -> dict:
    with urllib.request.urlopen(request, timeout=timeout) as response:
        data = json.loads(response.read().decode("utf-8"))
    if not isinstance(data, dict):
        raise RuntimeError("Resposta inválida do servidor DARKZ.")
    return data

def fetch_friends(token: str) -> dict:
    data = _read(build_request("/api/friends", token))
    return {
        "friends": [x for x in data.get("friends", []) if isinstance(x, dict)],
        "incoming_requests": [x for x in data.get("incoming_requests", []) if isinstance(x, dict)],
        "outgoing_requests": [x for x in data.get("outgoing_requests", []) if isinstance(x, dict)],
    }

def fetch_messages(token: str, username: str, after_id: int = 0) -> dict:
    name = str(username or "").strip()
    if not name or len(name) > 20:
        raise ValueError("Nome de amigo inválido.")
    data = _read(build_request(
        "/api/chat/messages", token,
        query={"with": name, "after": max(0, int(after_id))}
    ))
    return data

def send_message(token: str, username: str, body: str) -> dict:
    name = str(username or "").strip()
    if not name or len(name) > 20:
        raise ValueError("Nome de amigo inválido.")
    message = validate_message(body)
    return _read(build_request(
        "/api/chat/messages", token, method="POST",
        payload={"with": name, "message": message}
    ))


def add_friend(token: str, username: str) -> dict:
    name = str(username or "").strip()
    if not name or len(name) > 20:
        raise ValueError("Nome de amigo inválido.")
    return _read(build_request(
        "/api/friends/request", token, method="POST",
        payload={"username": name}
    ))


def respond_friend(token: str, username: str, action: str) -> dict:
    name = str(username or "").strip()
    choice = str(action or "").lower()
    if not name or len(name) > 20 or choice not in ("accept", "decline"):
        raise ValueError("Solicitação de amizade inválida.")
    return _read(build_request(
        "/api/friends/respond", token, method="POST",
        payload={"username": name, "action": choice}
    ))


def cancel_friend_request(token: str, username: str) -> dict:
    name = str(username or "").strip()
    if not name or len(name) > 20:
        raise ValueError("Nome de amigo inválido.")
    return _read(build_request(
        "/api/friends/cancel", token, method="POST",
        payload={"username": name}
    ))


def block_friend(token: str, username: str) -> dict:
    name = str(username or "").strip()
    if not name or len(name) > 20:
        raise ValueError("Nome de amigo inválido.")
    return _read(build_request(
        "/api/users/block", token, method="POST",
        payload={"username": name}
    ))


def report_message(token: str, message_id: int, reason: str = "other") -> dict:
    allowed = {"spam", "harassment", "inappropriate", "suspicious_link", "other"}
    message_id = int(message_id)
    if message_id < 1 or reason not in allowed:
        raise ValueError("Denúncia inválida.")
    return _read(build_request(
        "/api/chat/report", token, method="POST",
        payload={"message_id": message_id, "reason": reason}
    ))
