#!/usr/bin/env python3
# DARKZ HRZ STORE / R36S BUILD 001
# Python 3.7+ / curses / standard library only.
import curses
import hashlib
import json
import os
import shutil
import time
import urllib.error
import urllib.parse
import urllib.request
import xml.etree.ElementTree as ET
from pathlib import Path

APP_VERSION = "001"
APP_DIR = Path(__file__).resolve().parent
SETTINGS_FILE = Path.home() / ".config" / "darkz-hrz-store" / "settings.json"
LOG_FILE = Path.home() / ".config" / "darkz-hrz-store" / "install.log"
DEFAULT_SERVER = "http://10.44.44.66:8767"
SYSTEMS = {
    "GBA": {"label": "Game Boy Advance", "folder": "gba", "extensions": {".gba", ".zip"}},
    "PS1": {"label": "PlayStation", "folder": "psx", "extensions": {".chd", ".pbp", ".iso", ".bin", ".cue"}},
}
COLORS = {}

def read_settings():
    try:
        return json.loads(SETTINGS_FILE.read_text(encoding="utf-8"))
    except Exception:
        return {}

def write_settings(data):
    SETTINGS_FILE.parent.mkdir(parents=True, exist_ok=True)
    tmp = SETTINGS_FILE.with_suffix(".tmp")
    tmp.write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding="utf-8")
    os.replace(str(tmp), str(SETTINGS_FILE))

def get_server():
    env = os.environ.get("DARKZ_SERVER_URL", "").strip()
    if env:
        return env.rstrip("/")
    try:
        for line in (APP_DIR / "config.sh").read_text(encoding="utf-8").splitlines():
            line = line.strip()
            if line.startswith("DARKZ_SERVER_URL="):
                return line.split("=", 1)[1].strip().strip('"').rstrip("/")
    except Exception:
        pass
    return DEFAULT_SERVER

def request_json(url, timeout=20):
    request = urllib.request.Request(url, headers={
        "User-Agent": "Mozilla/5.0 DARKZ-HRZ-STORE-R36S/1.0",
        "Accept": "application/json",
    })
    with urllib.request.urlopen(request, timeout=timeout) as response:
        return json.loads(response.read().decode("utf-8"))

def bytes_text(number):
    value = max(0, int(number or 0))
    if value < 1024: return str(value) + " B"
    if value < 1024 ** 2: return "%.1f KB" % (value / 1024.0)
    if value < 1024 ** 3: return "%.1f MB" % (value / (1024.0 ** 2))
    return "%.2f GB" % (value / (1024.0 ** 3))

def get_rom_root():
    override = os.environ.get("DARKZ_ROMS_ROOT", "").strip()
    candidates = [Path(override)] if override else []
    candidates += [Path("/roms"), Path("/roms2"), Path("/storage/roms")]
    for candidate in candidates:
        if candidate.is_dir():
            return candidate.resolve()
    return Path("/roms")

def safe_filename(value):
    filename = Path(str(value or "")).name.replace("\\", "_").replace("/", "_")
    if not filename or filename in (".", "..") or any(ord(ch) < 32 for ch in filename):
        raise ValueError("Nome de arquivo inválido.")
    return filename

def load_catalog():
    base = get_server()
    systems = []
    server_warning = ""
    try:
        health = request_json(base + "/api/health", timeout=4)
        if not health.get("ok"):
            raise RuntimeError("Servidor DARKZ não confirmou o serviço.")
        payload = request_json(base + "/api/roms/catalog", timeout=30)
        for source in payload.get("sources", []):
            system = str(source.get("system") or "").upper()
            if system not in SYSTEMS:
                continue
            records = []
            for item in source.get("files", []):
                name = str(item.get("name") or "")
                extension = Path(name).suffix.lower()
                if extension not in SYSTEMS[system]["extensions"] or "/" in name or "\\" in name:
                    continue
                entry = dict(item)
                entry["system"] = system
                entry["download_url"] = (
                    base + "/api/roms/r36s-download/" +
                    urllib.parse.quote(system.lower(), safe="") + "/" +
                    urllib.parse.quote(str(item.get("id") or ""), safe="")
                )
                entry["delivery"] = "USB / PC proxy"
                records.append(entry)
            systems.append({
                "system": system, "label": SYSTEMS[system]["label"],
                "folder": SYSTEMS[system]["folder"], "files": records,
            })
        if systems:
            try:
                cache_path=Path.home()/".config"/"darkz-hrz-store"/"catalog-cache.json"
                cache_path.parent.mkdir(parents=True,exist_ok=True)
                cache_path.write_text(json.dumps({"saved":int(time.time()),"systems":systems},ensure_ascii=False),encoding="utf-8")
            except Exception: pass
            return systems, "DARKZ CLOUD", server_warning
    except Exception as exc:
        server_warning = "Servidor PC indisponível: " + str(exc)[:100]

    # Wi-Fi direto como alternativa quando o PC não está ligado.
    try:
        cache_path=Path.home()/".config"/"darkz-hrz-store"/"catalog-cache.json"
        cached=json.loads(cache_path.read_text(encoding="utf-8"))
        cached_systems=cached.get("systems") or []
        if cached_systems: return cached_systems, "CACHE LOCAL", server_warning
    except Exception: pass

    for system, spec in SYSTEMS.items():
        identifier = "gba-collection" if system == "GBA" else "ps1-roms"
        url = "https://archive.org/metadata/" + urllib.parse.quote(identifier, safe="")
        payload = request_json(url, timeout=30)
        records = []
        for raw in payload.get("files", []):
            name = str(raw.get("name") or "")
            if Path(name).suffix.lower() not in spec["extensions"] or "/" in name or "\\" in name:
                continue
            entry_id = hashlib.sha256((system + "|" + name).encode("utf-8")).hexdigest()[:20]
            records.append({
                "id": entry_id, "system": system, "name": name,
                "title": Path(name).stem, "size": int(raw.get("size") or 0),
                "sha1": str(raw.get("sha1") or ""), "md5": str(raw.get("md5") or ""),
                "format": str(raw.get("format") or Path(name).suffix.lstrip(".").upper()),
                "download_url": "https://archive.org/download/" +
                    urllib.parse.quote(identifier, safe="") + "/" +
                    urllib.parse.quote(name, safe=""),
                "delivery": "Wi-Fi direto",
            })
        systems.append({
            "system": system, "label": spec["label"],
            "folder": spec["folder"], "files": records,
        })
    return systems, "INTERNET / WI-FI", server_warning

def ensure_inside(root, destination):
    root = root.resolve()
    destination = destination.resolve()
    try:
        if os.path.commonpath([str(root), str(destination)]) != str(root):
            raise ValueError("O destino precisa estar dentro de " + str(root))
    except ValueError:
        raise ValueError("O destino precisa estar dentro de " + str(root))
    return destination

def choose_destination(ui, system):
    root = get_rom_root()
    root.mkdir(parents=True, exist_ok=True)
    default = (root / SYSTEMS[system]["folder"]).resolve()
    options = [
        ("AUTOMÁTICO  →  " + str(default), ("path", str(default))),
        ("RAIZ /roms  →  " + str(root), ("path", str(root))),
        ("ESCOLHER UMA PASTA EXISTENTE", ("existing", None)),
        ("CRIAR NOVA PASTA", ("new", None)),
        ("CANCELAR", ("cancel", None)),
    ]
    selected = ui.menu("DESTINO DA INSTALAÇÃO", options, "O destino é limitado à partição ROMS.")
    if selected is None:
        return None
    kind, value = options[selected][1]
    if kind == "cancel":
        return None
    if kind == "path":
        return ensure_inside(root, Path(value))
    if kind == "existing":
        folders = sorted([p for p in root.iterdir() if p.is_dir()], key=lambda p: p.name.lower())
        choices = [(str(p.relative_to(root)) + "/", p) for p in folders]
        if not choices:
            ui.message("SEM PASTAS", ["Não há subpastas disponíveis em /roms."])
            return None
        index = ui.menu("PASTAS DISPONÍVEIS", choices, str(root))
        if index is None:
            return None
        return ensure_inside(root, choices[index][1])
    if kind == "new":
        name = ui.input("NOVA PASTA", "Nome da pasta dentro de /roms:")
        if not name:
            return None
        name = safe_filename(name)
        if name.startswith("."):
            raise ValueError("Escolha um nome de pasta visível.")
        return ensure_inside(root, root / name)
    return None

def update_gamelist(folder, filename, title):
    xml_path = folder / "gamelist.xml"
    try:
        tree = ET.parse(str(xml_path))
        root = tree.getroot()
        if root.tag != "gameList":
            raise ValueError("gamelist.xml inválido")
    except Exception:
        root = ET.Element("gameList")
        tree = ET.ElementTree(root)
    rel = "./" + filename
    node = None
    for existing in root.findall("game"):
        if existing.findtext("path", "") in (rel, filename):
            node = existing
            break
    if node is None:
        node = ET.SubElement(root, "game")
    for tag, value in (("path", rel), ("name", title)):
        child = node.find(tag)
        if child is None:
            child = ET.SubElement(node, tag)
        child.text = value
    tree.write(str(xml_path), encoding="utf-8", xml_declaration=True)

def download_rom(ui, item, folder):
    filename = safe_filename(item.get("name") or item.get("title"))
    target = folder / filename
    partial = folder / (filename + ".darkz-part")
    if target.exists() and not ui.confirm("ARQUIVO EXISTENTE", [
        filename, "Já existe nesta pasta.", "Deseja substituir após a nova cópia ser validada?"
    ]):
        return
    expected_size = int(item.get("size") or 0)
    sha1 = str(item.get("sha1") or "").lower()
    md5 = str(item.get("md5") or "").lower()
    digest = hashlib.sha1() if sha1 else (hashlib.md5() if md5 else None)
    url = str(item.get("download_url") or "")
    if not url.startswith("https://") and not url.startswith("http://"):
        raise ValueError("Endereço de download inválido.")
    free = shutil.disk_usage(str(folder)).free
    if expected_size and free < expected_size + 32 * 1024 * 1024:
        raise OSError("Espaço insuficiente. Livre: %s · necessário: %s + margem." %
                      (bytes_text(free), bytes_text(expected_size)))
    received = 0
    try:
        request = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 DARKZ-HRZ-STORE-R36S/1.0"})
        with urllib.request.urlopen(request, timeout=90) as response, open(str(partial), "wb") as output:
            total = int(response.headers.get("Content-Length") or expected_size or 0)
            while True:
                chunk = response.read(512 * 1024)
                if not chunk:
                    break
                output.write(chunk)
                received += len(chunk)
                if digest:
                    digest.update(chunk)
                ui.progress(received, total)
        if expected_size and received != expected_size:
            raise IOError("Tamanho divergente: esperado %s, recebido %s." %
                          (bytes_text(expected_size), bytes_text(received)))
        if digest:
            wanted = sha1 or md5
            if digest.hexdigest().lower() != wanted:
                raise IOError("Checksum %s divergente. Arquivo parcial descartado." %
                              ("SHA-1" if sha1 else "MD5"))
        os.replace(str(partial), str(target))
        title = str(item.get("title") or Path(filename).stem)
        update_gamelist(folder, filename, title)
        SETTINGS = read_settings()
        SETTINGS["last_installed"] = {"file": filename, "path": str(target), "system": item.get("system")}
        write_settings(SETTINGS)
        return target, received
    except Exception:
        try:
            partial.unlink()
        except OSError:
            pass
        raise

def log(message):
    try:
        LOG_FILE.parent.mkdir(parents=True, exist_ok=True)
        with LOG_FILE.open("a", encoding="utf-8") as stream:
            stream.write(time.strftime("%Y-%m-%d %H:%M:%S ") + str(message) + "\n")
    except Exception:
        pass

class UI:
    def __init__(self, screen):
        self.screen = screen
        screen.keypad(True)
        self.init_colors()

    def init_colors(self):
        try:
            curses.start_color()
            curses.use_default_colors()
            curses.init_pair(1, curses.COLOR_GREEN, -1)
            curses.init_pair(2, curses.COLOR_WHITE, -1)
            curses.init_pair(3, curses.COLOR_CYAN, -1)
            curses.init_pair(4, curses.COLOR_BLACK, curses.COLOR_GREEN)
            curses.init_pair(5, curses.COLOR_YELLOW, -1)
            curses.init_pair(6, curses.COLOR_RED, -1)
            COLORS.update({
                "green": curses.color_pair(1), "normal": curses.color_pair(2),
                "cyan": curses.color_pair(3), "selected": curses.color_pair(4),
                "yellow": curses.color_pair(5), "red": curses.color_pair(6),
            })
        except Exception:
            COLORS.update({
                "green": curses.A_BOLD, "normal": 0, "cyan": curses.A_BOLD,
                "selected": curses.A_REVERSE, "yellow": curses.A_BOLD, "red": curses.A_BOLD,
            })
        try:
            curses.curs_set(0)
        except curses.error:
            pass

    def draw(self, title, subtitle="", footer="↑/↓ navegar  ENTER selecionar  ESC voltar"):
        s = self.screen
        s.erase()
        height, width = s.getmaxyx()
        safe_width = max(1, width - 2)
        s.addstr(0, 1, "DARKZ HRZ STORE  /  R36S BUILD 001".ljust(safe_width)[:safe_width],
                 COLORS["green"] | curses.A_BOLD)
        if height > 1:
            s.hline(1, 1, curses.ACS_HLINE, max(1, width - 2))
        if height > 2:
            s.addstr(2, 2, str(title)[:max(1, width - 4)], curses.A_BOLD | COLORS["normal"])
        if subtitle and height > 3:
            s.addstr(3, 2, str(subtitle)[:max(1, width - 4)], COLORS["cyan"])
        if height > 5:
            s.hline(height - 2, 1, curses.ACS_HLINE, max(1, width - 2))
            s.addstr(height - 1, 1, str(footer)[:safe_width], COLORS["yellow"])
        s.refresh()

    def menu(self, title, options, subtitle="", footer=None):
        if not options:
            self.message("SEM OPÇÕES", ["Não há itens para mostrar."])
            return None
        selected, offset = 0, 0
        while True:
            self.draw(title, subtitle, footer or "↑/↓ navegar  ENTER selecionar  ESC voltar")
            height, width = self.screen.getmaxyx()
            visible = max(1, height - 7)
            if selected < offset: offset = selected
            if selected >= offset + visible: offset = selected - visible + 1
            for row, item in enumerate(options[offset:offset + visible]):
                y = 5 + row
                if y >= height - 2:
                    break
                label = str(item[0])
                attr = COLORS["selected"] | curses.A_BOLD if offset + row == selected else COLORS["normal"]
                self.screen.addstr(y, 3, label[:max(1, width - 6)].ljust(max(1, width - 6)), attr)
            self.screen.refresh()
            key = self.screen.getch()
            if key in (curses.KEY_UP, ord("k")):
                selected = (selected - 1) % len(options)
            elif key in (curses.KEY_DOWN, ord("j")):
                selected = (selected + 1) % len(options)
            elif key in (10, 13, curses.KEY_ENTER):
                return selected
            elif key in (27, ord("q")):
                return None

    def message(self, title, lines, error=False):
        self.draw(title, "", "Pressione qualquer tecla para continuar")
        height, width = self.screen.getmaxyx()
        for index, line in enumerate(lines):
            y = 5 + index
            if y >= height - 2:
                break
            self.screen.addstr(y, 3, str(line)[:max(1, width - 6)],
                               COLORS["red"] if error else COLORS["normal"])
        self.screen.refresh()
        self.screen.getch()

    def input(self, title, prompt, initial=""):
        self.draw(title, prompt, "ENTER confirmar  ESC cancelar")
        height, width = self.screen.getmaxyx()
        y = min(7, height - 3)
        self.screen.addstr(y, 3, str(initial)[:max(1, width - 8)])
        self.screen.move(y, min(width - 2, 3 + len(str(initial))))
        curses.echo()
        try:
            data = self.screen.getstr(y, 3, max(1, min(160, width - 7)))
        finally:
            curses.noecho()
        result = data.decode("utf-8", "replace").strip()
        return result or None

    def confirm(self, title, lines):
        result = self.menu(title, [("SIM — continuar", True), ("NÃO — cancelar", False)],
                           "  ·  ".join(str(x) for x in lines), "ENTER confirmar  ESC cancelar")
        return result == 0

    def progress(self, received, total):
        self.draw("BAIXANDO / INSTALANDO", "Gravando no cartão SD. Não desligue o R36S.",
                  "O arquivo só é colocado no destino após validar a transferência.")
        height, width = self.screen.getmaxyx()
        value = bytes_text(received)
        if total:
            value += " / " + bytes_text(total)
        if height > 7:
            self.screen.addstr(6, 3, value[:max(1, width - 6)], COLORS["cyan"])
        if total and height > 9 and width > 20:
            percent = min(100, int(received * 100 / total))
            bar_width = max(5, width - 16)
            filled = int(bar_width * percent / 100)
            self.screen.addstr(8, 3, "[" + "#" * filled + "-" * (bar_width - filled) + "] %d%%" % percent,
                               COLORS["green"])
        self.screen.refresh()

def browse(ui, catalog, system, search_query=""):
    source = next((s for s in catalog if s["system"] == system), None)
    if not source:
        ui.message("SISTEMA INDISPONÍVEL", ["Não encontrei a fonte " + system + "."])
        return
    items = source["files"]
    if search_query:
        query = search_query.lower()
        items = [x for x in items if query in (str(x.get("title", "")) + " " + str(x.get("name", ""))).lower()]
    items = sorted(items, key=lambda x: str(x.get("title") or x.get("name") or "").lower())
    options = []
    for item in items:
        title = str(item.get("title") or item.get("name") or "Arquivo")
        label = title + "  ·  " + bytes_text(item.get("size")) + "  ·  " + str(item.get("format") or "")
        options.append((label, item))
    if not options:
        ui.message("NENHUM RESULTADO", ["Não há arquivos para este filtro."])
        return
    page = 0
    while True:
        page_items = options[page:page + 1] if False else options
        index = ui.menu("BIBLIOTECA / " + source["label"], page_items,
                        "%d arquivos · fonte online · use BUSCAR para filtrar" % len(options))
        if index is None:
            break
        item = options[index][1]
        title = str(item.get("title") or item.get("name") or "ROM")
        detail = [
            title,
            "Sistema: " + system + "  ·  Formato: " + str(item.get("format") or "ROM"),
            "Tamanho informado: " + bytes_text(item.get("size")),
            "Fonte: Internet Archive (metadados sem licença declarada).",
            "Baixe somente conteúdo que você possui ou tem direito de usar.",
        ]
        if system == "PS1" and str(item.get("name", "")).lower().endswith(".cue"):
            detail.append("Para PS1, o .cue precisa dos arquivos .bin correspondentes.")
        if not ui.confirm("CONFIRMAR DOWNLOAD", detail):
            continue
        target = choose_destination(ui, system)
        if target is None:
            continue
        try:
            target.mkdir(parents=True, exist_ok=True)
            path, size = download_rom(ui, item, target)
            log("installed " + str(path) + " (" + str(size) + " bytes)")
            ui.message("INSTALAÇÃO CONCLUÍDA", [
                "Arquivo: " + path.name,
                "Destino: " + str(target),
                "Transferido: " + bytes_text(size),
                "gamelist.xml atualizado.",
            ])
        except Exception as exc:
            log("download error " + title + ": " + str(exc))
            ui.message("FALHA NO DOWNLOAD", [str(exc)[:180], "Confira a rede e o espaço livre."], error=True)

def main_ui(screen):
    ui = UI(screen)
    catalog = []
    origin = "não consultado"
    warning = ""
    root = get_rom_root()
    while True:
        options = [
            ("EXPLORAR CATÁLOGO GBA / PLAYSTATION", "browse"),
            ("BUSCAR UM JOGO", "search"),
            ("ATUALIZAR CATÁLOGO / REDE", "refresh"),
            ("PASTA ROMS / DESTINO", "folder"),
            ("INSTRUÇÕES USB-OTG / WI-FI", "help"),
            ("SOBRE / BUILD", "about"),
            ("SAIR", "exit"),
        ]
        index = ui.menu("CENTRAL DE JOGOS",
                        [(label, value) for label, value in options],
                        "Destino: " + str(root) + "  ·  Catálogo: " + origin)
        if index is None or options[index][1] == "exit":
            break
        action = options[index][1]
        if action in ("browse", "search", "refresh"):
            try:
                ui.draw("ATUALIZANDO CATÁLOGO", "Consultando os metadados...")
                catalog, origin, warning = load_catalog()
                if action == "refresh":
                    summary = [origin] + [x["system"] + ": " + str(len(x["files"])) + " arquivos" for x in catalog]
                    if warning: summary.append(warning)
                    ui.message("CATÁLOGO ATUALIZADO", summary)
                elif action == "search":
                    query = ui.input("BUSCAR JOGO", "Digite parte do nome:")
                    if query:
                        choices = []
                        for source in catalog:
                            count = len([x for x in source["files"] if query.lower() in
                                         (str(x.get("title", "")) + " " + str(x.get("name", ""))).lower()])
                            choices.append((source["label"] + "  ·  " + str(count) + " resultados", source["system"]))
                        which = ui.menu("RESULTADOS DA BUSCA", choices, "Busca: " + query)
                        if which is not None:
                            browse(ui, catalog, choices[which][1], query)
                else:
                    choices = [(x["label"] + "  ·  " + str(len(x["files"])) + " arquivos", x["system"])
                               for x in catalog]
                    which = ui.menu("ESCOLHER SISTEMA", choices, "Selecione a biblioteca.")
                    if which is not None:
                        browse(ui, catalog, choices[which][1])
            except Exception as exc:
                ui.message("ERRO DE REDE / CATÁLOGO", [
                    str(exc)[:180], "Conecte o R36S ao PC via USB ou use um dongle Wi-Fi."
                ], error=True)
        elif action == "folder":
            try:
                chosen = choose_destination(ui, "GBA")
                if chosen:
                    settings = read_settings()
                    settings["last_destination"] = str(chosen)
                    write_settings(settings)
                    ui.message("DESTINO SALVO", ["Pasta: " + str(chosen)])
            except Exception as exc:
                ui.message("ERRO DE DESTINO", [str(exc)], error=True)
        elif action == "help":
            ui.message("CONECTAR VIA USB-OTG", [
                "1. Use cabo USB-C de DADOS na porta OTG do R36S e no PC.",
                "2. Aguarde o adaptador de rede USB/RNDIS aparecer.",
                "3. O DARKZ usa a rede USB local para falar com o PC.",
                "4. O PC precisa estar conectado à internet (Wi-Fi ou Ethernet).",
                "Não é necessário ativar compartilhamento ICS no Windows.",
                "Alternativa: conecte um dongle Wi-Fi USB compatível.",
            ])
        elif action == "about":
            ui.message("DARKZ HRZ STORE / BUILD 001", [
                "Port instalável para ArkOS / R36S.",
                "Downloads pelo USB via PC proxy ou por Wi-Fi direto.",
                "Instala GBA em /roms/gba e PlayStation em /roms/psx.",
                "Permite escolher outro destino dentro de /roms.",
                "Confere tamanho e SHA-1/MD5 quando a fonte declara.",
                "A fonte atual não declara licenças; use apenas ROMs autorizadas.",
            ])

def text_mode():
    print("DARKZ HRZ STORE / R36S BUILD 001")
    print("Raiz ROMS:", get_rom_root())
    try:
        catalog, origin, warning = load_catalog()
        print("Catálogo:", origin)
        for source in catalog:
            print(source["label"], "-", len(source["files"]), "arquivos")
        if warning: print(warning)
        print("Abra pelo menu Ports no EmulationStation para usar a interface.")
    except Exception as exc:
        print("Rede/catálogo:", exc)


def self_test():
    import tempfile
    base = get_server()
    health = request_json(base + "/api/health", timeout=5)
    if not health.get("ok"):
        raise RuntimeError("Servidor local não confirmou saúde.")
    net = request_json(base + "/api/roms/network-status", timeout=10)
    catalog, origin, warning = load_catalog()
    total = sum(len(x["files"]) for x in catalog)
    if total <= 0:
        raise RuntimeError("Nenhum item retornado pelo catálogo.")
    root = get_rom_root()
    free = shutil.disk_usage(str(root)).free
    class FakeResponse:
        def __init__(self, payload):
            self.payload = payload
            self.done = False
            self.headers = {"Content-Length": str(len(payload))}
        def __enter__(self): return self
        def __exit__(self, *args): return False
        def read(self, size=-1):
            if self.done:
                return b""
            self.done = True
            return self.payload
    class FakeUI:
        def confirm(self, *args): return True
        def progress(self, *args): pass
    import urllib.request as urlrequest
    payload = b"DARKZ HRZ STORE BUILD001 DOWNLOAD TEST"
    old_open = urlrequest.urlopen
    try:
        urlrequest.urlopen = lambda *args, **kwargs: FakeResponse(payload)
        with tempfile.TemporaryDirectory(prefix="darkz-build001-") as tmp:
            item = {
                "name": "DARKZ-BUILD001-TEST.gba",
                "title": "DARKZ Build 001 Test",
                "system": "GBA",
                "size": len(payload),
                "md5": hashlib.md5(payload).hexdigest(),
                "download_url": "http://127.0.0.1/test",
            }
            target, size = download_rom(FakeUI(), item, Path(tmp))
            if target.read_bytes() != payload or size != len(payload):
                raise RuntimeError("Validação do download local falhou.")
            parsed = ET.parse(str(Path(tmp) / "gamelist.xml")).getroot()
            if parsed.findtext("game/name") != "DARKZ Build 001 Test":
                raise RuntimeError("Atualização de gamelist.xml falhou.")
    finally:
        urlrequest.urlopen = old_open
    print("SELF-TEST: PASS")
    print("SERVER:", base, "OK")
    print("PC INTERNET:", "OK" if net.get("internet") else "UNAVAILABLE")
    print("CATALOG:", origin, total, "items")
    print("ROM ROOT:", str(root))
    print("FREE SPACE:", bytes_text(free))
    print("DOWNLOAD / CHECKSUM / GAMELIST: OK")
    if warning:
        print("NETWORK NOTE:", warning)

def main():
    import sys
    if "--self-test" in sys.argv:
        self_test()
        return
    root = get_rom_root()
    try:
        root.mkdir(parents=True, exist_ok=True)
    except OSError:
        pass
    try:
        curses.wrapper(main_ui)
    except (curses.error, OSError, AttributeError) as exc:
        import sys
        log("Interactive UI failed: " + repr(exc) + " TERM=" + str(os.environ.get("TERM")) +
            " stdin_tty=" + str(sys.stdin.isatty()) + " stdout_tty=" + str(sys.stdout.isatty()))
        text_mode()
        try:
            if sys.stdin.isatty():
                input("\\nFalha ao abrir a interface. Consulte: " + str(LOG_FILE) +
                      "\\nPressione ENTER para sair...")
        except Exception:
            pass

if __name__ == "__main__":
    main()
