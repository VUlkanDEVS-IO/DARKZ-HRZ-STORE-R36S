"""Persistent settings and localization for DARKZ HRZ STORE Build 005."""
from __future__ import annotations
import json
import os
from pathlib import Path

DEFAULTS = {"language": "en"}
SUPPORTED_LANGUAGES = ("en", "pt-BR")
SETTINGS_KEY = "language"

TEXT = {
    "en": {
        "settings_title": "SETTINGS", "system_menu": "SYSTEM MENU",
        "friends_title": "FRIENDS", "chat_title": "PRIVATE CHAT",
        "language": "LANGUAGE", "english": "ENGLISH",
        "portuguese_br": "PORTUGUESE (BRAZIL)", "back": "BACK",
        "open_friends": "FRIENDS", "open_settings": "SETTINGS",
        "account": "ACCOUNT", "help": "HELP", "compose": "WRITE MESSAGE",
        "send": "SEND", "no_friends": "NO FRIENDS YET",
        "loading": "LOADING...", "offline": "SERVER UNAVAILABLE",
        "friend_username": "FRIEND USERNAME", "add_friend": "ADD FRIEND",
        "test_game": "TEST GAME", "close": "CLOSE",
        "message_hint": "TYPE A MESSAGE", "message_sent": "MESSAGE SENT",
        "no_emulator": "NO COMPATIBLE EMULATOR OR CORE WAS FOUND.",
        "exit_hint": "HOLD START + SELECT TO EXIT",
    },
    "pt-BR": {
        "settings_title": "CONFIGURAÇÕES", "system_menu": "MENU DO SISTEMA",
        "friends_title": "AMIGOS", "chat_title": "CHAT PRIVADO",
        "language": "IDIOMA", "english": "INGLÊS",
        "portuguese_br": "PORTUGUÊS (BRASIL)", "back": "VOLTAR",
        "open_friends": "AMIGOS", "open_settings": "CONFIGURAÇÕES",
        "account": "CONTA", "help": "AJUDA", "compose": "ESCREVER MENSAGEM",
        "send": "ENVIAR", "no_friends": "VOCÊ AINDA NÃO TEM AMIGOS",
        "loading": "CARREGANDO...", "offline": "SERVIDOR INDISPONÍVEL",
        "friend_username": "USUÁRIO DO AMIGO", "add_friend": "ADICIONAR AMIGO",
        "test_game": "TESTAR JOGO", "close": "FECHAR",
        "message_hint": "DIGITE UMA MENSAGEM", "message_sent": "MENSAGEM ENVIADA",
        "no_emulator": "NENHUM EMULADOR OU NÚCLEO COMPATÍVEL FOI ENCONTRADO.",
        "exit_hint": "SEGURE START + SELECT PARA SAIR",
    },
}

def _path() -> Path:
    override = os.environ.get("DARKZ_SETTINGS_FILE", "").strip()
    if override:
        return Path(override).expanduser()
    return Path.home() / ".config" / "darkz-hrz-store" / "settings.json"

def load_settings() -> dict:
    result = dict(DEFAULTS)
    try:
        data = json.loads(_path().read_text(encoding="utf-8"))
        if isinstance(data, dict):
            result.update(data)
    except (OSError, ValueError, TypeError):
        pass
    if result.get(SETTINGS_KEY) not in SUPPORTED_LANGUAGES:
        result[SETTINGS_KEY] = "en"
    return result

def save_settings(settings: dict) -> None:
    data = dict(DEFAULTS)
    if isinstance(settings, dict):
        data.update(settings)
    if data.get(SETTINGS_KEY) not in SUPPORTED_LANGUAGES:
        data[SETTINGS_KEY] = "en"
    path = _path()
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding="utf-8")
    os.replace(str(temporary), str(path))

def translate(language: str, key: str) -> str:
    language = language if language in SUPPORTED_LANGUAGES else "en"
    return TEXT.get(language, TEXT["en"]).get(key, TEXT["en"].get(key, key.upper()))

