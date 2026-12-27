"""Safe runtime detection and launch helpers for installed ArkOS emulators."""
from __future__ import annotations
import os
import shutil
import subprocess
from pathlib import Path

EXTENSIONS = {
    "GBA": {".gba", ".zip"},
    "PS1": {".chd", ".pbp", ".iso", ".bin", ".cue"},
}
CORE_NAMES = {
    "GBA": ("mgba_libretro.so", "gpsp_libretro.so", "vba_next_libretro.so"),
    "PS1": ("pcsx_rearmed_libretro.so", "mednafen_psx_libretro.so", "swanstation_libretro.so"),
}
CORE_DIRS = (
    Path("/home/ark/.config/retroarch/cores"),
    Path("/opt/retroarch/cores"),
    Path("/usr/lib/libretro"),
    Path("/usr/lib/retroarch/cores"),
)

def _binary(env: dict) -> str | None:
    configured = str(env.get("DARKZ_RETROARCH_BIN", "")).strip()
    if configured:
        candidate = Path(configured).expanduser()
        if candidate.is_file():
            return str(candidate)
        found = shutil.which(configured)
        if found:
            return found
        return None
    found = shutil.which("retroarch")
    if found:
        return found
    for candidate in (Path("/usr/bin/retroarch"), Path("/opt/retroarch/bin/retroarch")):
        if candidate.is_file():
            return str(candidate)
    return None

def _core(system: str, env: dict) -> str | None:
    key = "DARKZ_" + system + "_CORE"
    configured = str(env.get(key, "")).strip()
    if configured:
        return str(Path(configured).expanduser()) if Path(configured).expanduser().is_file() else None
    for directory in CORE_DIRS:
        for name in CORE_NAMES[system]:
            candidate = directory / name
            if candidate.is_file():
                return str(candidate)
    return None

def _emulationstation_command(system: str, rom: Path, env: dict) -> list[str] | None:
    import shlex
    import xml.etree.ElementTree as ET
    configured = str(env.get("DARKZ_ES_SYSTEMS_CFG", "")).strip()
    candidates = [Path(configured)] if configured else [
        Path("/etc/emulationstation/es_systems.cfg"),
        Path("/home/ark/.emulationstation/es_systems.cfg"),
        Path("/home/ark/.config/emulationstation/es_systems.cfg"),
        Path("/opt/retropie/configs/all/emulationstation/es_systems.cfg"),
    ]
    aliases = {"GBA": {"gba", "gameboyadvance", "gameboy advance"},
               "PS1": {"psx", "ps1", "playstation"}}[system]
    for config in candidates:
        if not config.is_file():
            continue
        try:
            root = ET.parse(str(config)).getroot()
        except (OSError, ET.ParseError):
            continue
        for node in root.findall("system"):
            name = (node.findtext("name") or "").strip().lower()
            if name not in aliases:
                continue
            template = (node.findtext("command") or "").strip()
            if not template or "%ROM%" not in template:
                return None
            try:
                lexer = shlex.shlex(template, posix=False)
                lexer.whitespace_split = True
                lexer.commenters = ""
                tokens = [token.strip('"') for token in lexer]
            except ValueError:
                return None
            if not tokens or any(any(char in token for char in ";|&><$`") for token in tokens):
                return None
            if "-c" in tokens:
                return None
            if not any("%ROM%" in token for token in tokens):
                return None
            argv = [token.replace("%ROM%", str(rom.resolve())) for token in tokens]
            executable = Path(argv[0]).expanduser()
            if executable.is_file():
                argv[0] = str(executable)
            else:
                found = shutil.which(argv[0])
                if not found:
                    return None
                argv[0] = found
            return argv
    return None

def resolve_launch_command(system: str, rom_path: Path, env: dict | None = None) -> list[str] | None:
    system = str(system or "").upper()
    rom = Path(rom_path).expanduser()
    if system not in EXTENSIONS or rom.suffix.lower() not in EXTENSIONS[system] or not rom.is_file():
        return None
    source = os.environ if env is None else env
    configured = _emulationstation_command(system, rom, source)
    if configured:
        return configured
    binary = _binary(source)
    core = _core(system, source)
    if not binary or not core:
        return None
    return [binary, "-L", core, str(rom.resolve())]

def launch_installed_game(system: str, rom_path: Path) -> subprocess.Popen:
    command = resolve_launch_command(system, rom_path)
    if not command:
        raise RuntimeError("Nenhum emulador/núcleo compatível foi encontrado para este jogo.")
    return subprocess.Popen(command, cwd=str(Path(rom_path).resolve().parent), shell=False, close_fds=True)

