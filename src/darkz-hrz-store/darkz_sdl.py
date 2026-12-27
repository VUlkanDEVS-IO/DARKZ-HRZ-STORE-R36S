#!/usr/bin/env python3
# DARKZ HRZ STORE Ã¢â‚¬â€ SDL2 renderer for the exact localhost Build 016 design.
import os, sys, json, re, time, ctypes, ctypes.util, threading, queue, traceback, urllib.request, urllib.error
from pathlib import Path
import subprocess
import shutil
import darkz_settings
import darkz_social
import darkz_emulators
from darkz_controls import StartSelectChord
from darkz_login import LoginController

APP = Path(__file__).resolve().parent
UI = APP / "ui"
MANIFEST = json.loads((UI / "manifest.json").read_text(encoding="utf-8"))
W, H = 640, 480
HEADER_H = int(MANIFEST.get("header_height", 118))
VIEW_H = H - HEADER_H
TILE_H = int(MANIFEST.get("tile_height", 2048))
PAGES = ["home", "roms", "retro", "streaming"]
NAV_PAGES = ["roms", "retro", "streaming"]
AUTH_API = "https://darkz-hrz-store-auth.enzolas140.workers.dev"
ACCOUNT_FILE = Path.home() / ".config" / "darkz-hrz-store" / "account.json"
LOG = Path.home() / ".config" / "darkz-hrz-store" / "sdl.log"

def log(msg):
    try:
        LOG.parent.mkdir(parents=True, exist_ok=True)
        with LOG.open("a", encoding="utf-8") as f:
            f.write(time.strftime("%Y-%m-%d %H:%M:%S ") + str(msg) + "\n")
    except Exception:
        pass

def normalize_catalog_result(result):
    """Normalize darkz_store.load_catalog() into (systems, source, warning)."""
    if isinstance(result, tuple):
        if len(result) != 3:
            raise ValueError("Formato de cat?logo inesperado.")
        systems, source, warning = result
    else:
        systems, source, warning = result, "", ""
    if not isinstance(systems, list):
        raise TypeError("O cat?logo n?o retornou uma lista de sistemas.")
    clean = [item for item in systems if isinstance(item, dict)]
    return clean, str(source or ""), str(warning or "")


class Rect(ctypes.Structure):
    _fields_ = [("x",ctypes.c_int),("y",ctypes.c_int),("w",ctypes.c_int),("h",ctypes.c_int)]
class Color(ctypes.Structure):
    _fields_ = [("r",ctypes.c_uint8),("g",ctypes.c_uint8),("b",ctypes.c_uint8),("a",ctypes.c_uint8)]
class Keysym(ctypes.Structure):
    _fields_ = [("scancode",ctypes.c_int),("sym",ctypes.c_int),("mod",ctypes.c_uint16),("unused",ctypes.c_uint32)]
class KeyEvent(ctypes.Structure):
    _fields_ = [("type",ctypes.c_uint32),("timestamp",ctypes.c_uint32),("windowID",ctypes.c_uint32),
                ("state",ctypes.c_uint8),("repeat",ctypes.c_uint8),("p2",ctypes.c_uint8),("p3",ctypes.c_uint8),
                ("keysym",Keysym)]
class ButtonEvent(ctypes.Structure):
    _fields_ = [("type",ctypes.c_uint32),("timestamp",ctypes.c_uint32),("which",ctypes.c_int32),
                ("button",ctypes.c_uint8),("state",ctypes.c_uint8),("p1",ctypes.c_uint8),("p2",ctypes.c_uint8)]
class AxisEvent(ctypes.Structure):
    _fields_ = [("type",ctypes.c_uint32),("timestamp",ctypes.c_uint32),("which",ctypes.c_int32),
                ("axis",ctypes.c_uint8),("p1",ctypes.c_uint8),("p2",ctypes.c_uint8),("p3",ctypes.c_uint8),
                ("value",ctypes.c_int16),("p4",ctypes.c_uint16)]
class HatEvent(ctypes.Structure):
    _fields_ = [("type",ctypes.c_uint32),("timestamp",ctypes.c_uint32),("which",ctypes.c_int32),
                ("hat",ctypes.c_uint8),("value",ctypes.c_uint8),("p1",ctypes.c_uint8),("p2",ctypes.c_uint8)]
class TextEvent(ctypes.Structure):
    _fields_ = [("type",ctypes.c_uint32),("timestamp",ctypes.c_uint32),("windowID",ctypes.c_uint32),
                ("text",ctypes.c_char*32)]
class Event(ctypes.Union):
    _fields_ = [("type",ctypes.c_uint32),("key",KeyEvent),("button",ButtonEvent),
                ("axis",AxisEvent),("hat",HatEvent),("text",TextEvent),("padding",ctypes.c_uint8*56)]

def load_library(names):
    for name in names:
        try:
            return ctypes.CDLL(name)
        except OSError:
            pass
    found = ctypes.util.find_library(names[0])
    if found:
        return ctypes.CDLL(found)
    raise RuntimeError("Biblioteca ausente: " + ", ".join(names))

class Graphics:
    def __init__(self):
        self.s = load_library(["SDL2-2.0","SDL2","libSDL2-2.0.so.0"])
        self.img = load_library(["SDL2_image-2.0","SDL2_image","libSDL2_image-2.0.so.0"])
        self.ttf = load_library(["SDL2_ttf-2.0","SDL2_ttf","libSDL2_ttf-2.0.so.0"])
        self._declare()
        self.textures, self.fonts, self.text_cache = {}, {}, {}
        self.controllers = []
        self.joysticks = []
        flags = 0x20 | 0x4000 | 0x200 | 0x2000
        self.s.SDL_SetHint(b"SDL_RENDER_SCALE_QUALITY",b"1")
        self.s.SDL_SetHint(b"SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS",b"1")
        error = ""
        for driver in [os.environ.get("SDL_VIDEODRIVER","kmsdrm"),"fbcon"]:
            os.environ["SDL_VIDEODRIVER"] = driver
            if self.s.SDL_Init(flags) == 0:
                error = ""
                break
            error = self.err()
            self.s.SDL_Quit()
        if error:
            raise RuntimeError("SDL_Init: "+error)
        self.img.IMG_Init(3)
        if self.ttf.TTF_Init() != 0:
            raise RuntimeError("SDL_ttf: "+self.err())
        self.window = self.s.SDL_CreateWindow(b"DARKZ HRZ STORE",0x2FFF0000,0x2FFF0000,W,H,5)
        if not self.window:
            raise RuntimeError("SDL_CreateWindow: "+self.err())
        # Prefer the accelerated renderer on Mali/KMSDRM; retain software fallback.
        self.renderer = self.s.SDL_CreateRenderer(self.window,-1,6)
        if not self.renderer:
            self.renderer = self.s.SDL_CreateRenderer(self.window,-1,1)
        if not self.renderer:
            raise RuntimeError("SDL_CreateRenderer: "+self.err())
        self.s.SDL_SetRenderDrawBlendMode(self.renderer,1)
        self.s.SDL_ShowCursor(0)
        for i in range(self.s.SDL_NumJoysticks()):
            if self.s.SDL_IsGameController(i):
                pad = self.s.SDL_GameControllerOpen(i)
                if pad:
                    self.controllers.append(pad)
            else:
                # Open devices even when this SDL build has no controller mapping.
                pad = self.s.SDL_JoystickOpen(i)
                if pad:
                    self.joysticks.append(pad)

    def _declare(self):
        s=self.s
        s.SDL_Init.argtypes=[ctypes.c_uint32]; s.SDL_Init.restype=ctypes.c_int
        s.SDL_Quit.argtypes=[]; s.SDL_GetError.restype=ctypes.c_char_p
        s.SDL_SetHint.argtypes=[ctypes.c_char_p,ctypes.c_char_p]
        s.SDL_CreateWindow.argtypes=[ctypes.c_char_p,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint32]
        s.SDL_CreateWindow.restype=ctypes.c_void_p
        s.SDL_CreateRenderer.argtypes=[ctypes.c_void_p,ctypes.c_int,ctypes.c_uint32]; s.SDL_CreateRenderer.restype=ctypes.c_void_p
        s.SDL_DestroyWindow.argtypes=[ctypes.c_void_p]; s.SDL_DestroyRenderer.argtypes=[ctypes.c_void_p]
        s.SDL_SetRenderDrawColor.argtypes=[ctypes.c_void_p,ctypes.c_uint8,ctypes.c_uint8,ctypes.c_uint8,ctypes.c_uint8]
        s.SDL_SetRenderDrawBlendMode.argtypes=[ctypes.c_void_p,ctypes.c_int]
        s.SDL_RenderClear.argtypes=[ctypes.c_void_p]; s.SDL_RenderPresent.argtypes=[ctypes.c_void_p]
        s.SDL_RenderFillRect.argtypes=[ctypes.c_void_p,ctypes.POINTER(Rect)]
        s.SDL_RenderDrawRect.argtypes=[ctypes.c_void_p,ctypes.POINTER(Rect)]
        s.SDL_RenderDrawLine.argtypes=[ctypes.c_void_p,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]
        s.SDL_RenderCopy.argtypes=[ctypes.c_void_p,ctypes.c_void_p,ctypes.POINTER(Rect),ctypes.POINTER(Rect)]
        s.SDL_CreateTextureFromSurface.argtypes=[ctypes.c_void_p,ctypes.c_void_p]; s.SDL_CreateTextureFromSurface.restype=ctypes.c_void_p
        s.SDL_DestroyTexture.argtypes=[ctypes.c_void_p]
        s.SDL_QueryTexture.argtypes=[ctypes.c_void_p,ctypes.POINTER(ctypes.c_uint32),ctypes.POINTER(ctypes.c_int),ctypes.POINTER(ctypes.c_int),ctypes.POINTER(ctypes.c_int)]
        s.SDL_PollEvent.argtypes=[ctypes.POINTER(Event)]; s.SDL_PollEvent.restype=ctypes.c_int
        s.SDL_Delay.argtypes=[ctypes.c_uint32]; s.SDL_ShowCursor.argtypes=[ctypes.c_int]
        s.SDL_StartTextInput.argtypes=[]; s.SDL_StopTextInput.argtypes=[]
        s.SDL_NumJoysticks.restype=ctypes.c_int
        s.SDL_IsGameController.argtypes=[ctypes.c_int]; s.SDL_IsGameController.restype=ctypes.c_int
        s.SDL_GameControllerOpen.argtypes=[ctypes.c_int]; s.SDL_GameControllerOpen.restype=ctypes.c_void_p
        s.SDL_GameControllerClose.argtypes=[ctypes.c_void_p]
        s.SDL_JoystickOpen.argtypes=[ctypes.c_int]; s.SDL_JoystickOpen.restype=ctypes.c_void_p
        s.SDL_JoystickClose.argtypes=[ctypes.c_void_p]
        self.img.IMG_Init.argtypes=[ctypes.c_int]; self.img.IMG_Init.restype=ctypes.c_int
        self.img.IMG_Load.argtypes=[ctypes.c_char_p]; self.img.IMG_Load.restype=ctypes.c_void_p
        self.img.IMG_Quit.argtypes=[]
        self.ttf.TTF_Init.argtypes=[]; self.ttf.TTF_Init.restype=ctypes.c_int
        self.ttf.TTF_Quit.argtypes=[]
        self.ttf.TTF_OpenFont.argtypes=[ctypes.c_char_p,ctypes.c_int]; self.ttf.TTF_OpenFont.restype=ctypes.c_void_p
        self.ttf.TTF_CloseFont.argtypes=[ctypes.c_void_p]
        self.ttf.TTF_RenderUTF8_Blended.argtypes=[ctypes.c_void_p,ctypes.c_char_p,Color]
        self.ttf.TTF_RenderUTF8_Blended.restype=ctypes.c_void_p
        self.ttf.TTF_SizeUTF8.argtypes=[ctypes.c_void_p,ctypes.c_char_p,ctypes.POINTER(ctypes.c_int),ctypes.POINTER(ctypes.c_int)]
        s.SDL_FreeSurface.argtypes=[ctypes.c_void_p]

    def err(self):
        try: return self.s.SDL_GetError().decode("utf-8","replace")
        except Exception: return "SDL error"

    def image(self,path):
        key=str(path)
        if key in self.textures: return self.textures[key]
        surface=self.img.IMG_Load(key.encode("utf-8"))
        if not surface: return None
        tex=self.s.SDL_CreateTextureFromSurface(self.renderer,surface)
        self.s.SDL_FreeSurface(surface)
        if tex: self.textures[key]=tex
        return tex

    def size(self,tex):
        w,h=ctypes.c_int(),ctypes.c_int()
        self.s.SDL_QueryTexture(tex,None,None,ctypes.byref(w),ctypes.byref(h))
        return w.value,h.value

    def copy(self,tex,src,dst):
        if tex:
            self.s.SDL_RenderCopy(self.renderer,tex,ctypes.byref(src) if src else None,
                                  ctypes.byref(dst) if dst else None)

    def fill(self,x,y,w,h,c):
        self.s.SDL_SetRenderDrawColor(self.renderer,*c)
        r=Rect(int(x),int(y),int(w),int(h))
        self.s.SDL_RenderFillRect(self.renderer,ctypes.byref(r))

    def border(self,x,y,w,h,c,t=1):
        self.s.SDL_SetRenderDrawColor(self.renderer,*c)
        for i in range(t):
            r=Rect(int(x+i),int(y+i),max(1,int(w-2*i)),max(1,int(h-2*i)))
            self.s.SDL_RenderDrawRect(self.renderer,ctypes.byref(r))

    def font(self,kind,size):
        key=(kind,int(size))
        if key in self.fonts: return self.fonts[key]
        names={"barlow":"barlow-condensed-900.ttf","manrope":"manrope-400.ttf",
               "bold":"manrope-800.ttf"}
        p=APP/"assets"/"fonts"/names[kind]
        f=self.ttf.TTF_OpenFont(str(p).encode("utf-8"),int(size))
        if f: self.fonts[key]=f
        return f

    def text(self,value,x,y,size=12,c=(238,234,224,255),kind="manrope",center=False):
        value=str(value); f=self.font(kind,size)
        if not f or not value: return
        key=(kind,int(size),value,tuple(c))
        item=self.text_cache.get(key)
        if item is None:
            surf=self.ttf.TTF_RenderUTF8_Blended(f,value.encode("utf-8","replace"),Color(*c))
            if not surf: return
            tex=self.s.SDL_CreateTextureFromSurface(self.renderer,surf)
            self.s.SDL_FreeSurface(surf)
            if not tex: return
            tw,th=self.size(tex); item=(tex,tw,th); self.text_cache[key]=item
        tex,tw,th=item
        dx=int(x-tw/2) if center else int(x)
        self.copy(tex,None,Rect(dx,int(y),tw,th))

    def width(self,value,size=12,kind="manrope"):
        f=self.font(kind,size)
        if not f: return 0
        w,h=ctypes.c_int(),ctypes.c_int()
        self.ttf.TTF_SizeUTF8(f,str(value).encode("utf-8","replace"),ctypes.byref(w),ctypes.byref(h))
        return w.value

    def wrap(self,value,x,y,maxw,size=11,c=(170,169,158,255),kind="manrope",gap=3,limit=7):
        lines=[]; cur=""
        for word in str(value).split():
            test=(cur+" "+word).strip()
            if cur and self.width(test,size,kind)>maxw:
                lines.append(cur); cur=word
            else: cur=test
        if cur: lines.append(cur)
        for i,line in enumerate(lines[:limit]):
            self.text(line,x,y+i*(size+gap),size,c,kind)

    def close(self):
        for t in self.textures.values(): self.s.SDL_DestroyTexture(t)
        for t,_,_ in self.text_cache.values(): self.s.SDL_DestroyTexture(t)
        for f in self.fonts.values(): self.ttf.TTF_CloseFont(f)
        for p in self.controllers: self.s.SDL_GameControllerClose(p)
        for p in self.joysticks: self.s.SDL_JoystickClose(p)
        self.ttf.TTF_Quit(); self.img.IMG_Quit()
        self.s.SDL_DestroyRenderer(self.renderer); self.s.SDL_DestroyWindow(self.window); self.s.SDL_Quit()

class DownloadUI:
    def __init__(self,q): self.q=q
    def confirm(self,*a): return True
    def progress(self,n,total): self.q.put(("progress",n,total))

class Store:
    def __init__(self):
        self.g=Graphics()
        self.page="home"; self.scroll=0; self.selected=-1
        self.modal=None; self.search=""; self.q=queue.Queue()
        self.catalog=[]; self.catalog_ready=False; self.catalog_source=""; self.catalog_warning=""; self.worker=None; self.rom=None
        self.axis_state=[0,0]; self.nav_focus=False
        self.stage="wifi"; self.net_ok=False; self.net_message="Checking your connection..."
        self.net_choice=0; self.net_mode="menu"; self.net_info={}
        self.net_ssids=[]; self.net_selected=0; self.net_iface=""
        self.net_busy=False; self.net_error=""; self.net_password_ssid=""
        self.auth_busy=False; self.auth_error=""
        self.login_ui=LoginController()
        # The social/Wi-Fi modal keyboard remains independent of DARK LOGIN.
        self.keyboard=list("1234567890QWERTYUIOPASDFGHJKLZXCVBNM")+["-","_","DEL","SPACE"]
        self.auth_user=None; self.auth_token=None
        self.pages=MANIFEST["pages"]; self.headers={}; self.tiles={}
        for name in PAGES:
            self.headers[name]=self.g.image(UI/(name+"-header.jpg"))
            self.tiles[name]=[self.g.image(UI/x) for x in self.pages[name]["tiles"]]
        self.account=self.g.image(UI/MANIFEST.get("account_image","account.png"))
        self.settings=darkz_settings.load_settings()
        self.language=self.settings.get("language","pt-BR")
        self.system_menu_index=0
        self.friends=[]
        self.incoming_requests=[]
        self.outgoing_requests=[]
        self.friends_loading=False
        self.chat_friend=""
        self.chat_messages=[]
        self.chat_after_id=0
        self.chat_next_poll=0.0
        self.chat_status=""
        self.social_busy=False
        self.social_pending=[]
        self.social_error=""
        self.virtual_keyboard=[]
        self.virtual_keyboard_index=10
        self.virtual_keyboard_lower=False
        self.virtual_keyboard_symbols=False
        self.virtual_input=""
        self.virtual_input_target=""
        self.keyboard_return_modal=None
        self.start_select=StartSelectChord(start_button=6,select_button=4)
        self.start_single_pending=False
        self.start_chord_fired=False
        self._last_button_event=None
        self._last_axis_event=None
        self._last_text_event=None
        self.launch_command=None

    @property
    def login_username(self):
        return self.login_ui.username

    @login_username.setter
    def login_username(self, value):
        self.login_ui.set_text("username", value)
        self.login_ui.carets["username"] = len(self.login_ui.username)

    @property
    def login_password(self):
        return self.login_ui.password

    @login_password.setter
    def login_password(self, value):
        self.login_ui.set_text("password", value)
        self.login_ui.carets["password"] = len(self.login_ui.password)

    @property
    def auth_mode(self):
        return self.login_ui.auth_mode

    @auth_mode.setter
    def auth_mode(self, value):
        self.login_ui.auth_mode = "register" if str(value) == "register" else "login"

    @property
    def login_field(self):
        mapping = {"username": 0, "password": 1, "keyboard": 2, "mode": 3, "submit": 4, "show": 5}
        return mapping.get(self.login_ui.focus, 0)

    @login_field.setter
    def login_field(self, value):
        mapping = {0: "username", 1: "password", 2: "keyboard", 3: "mode", 4: "submit", 5: "show"}
        focus = mapping.get(int(value), "username")
        self.login_ui.focus = focus
        if focus in ("username", "password"):
            self.login_ui.target = focus

    @property
    def active_input(self):
        return 0 if self.login_ui.target == "username" else 1

    @active_input.setter
    def active_input(self, value):
        target = "password" if int(value) else "username"
        self.login_ui.target = target
        if self.login_ui.focus != "keyboard":
            self.login_ui.focus = target

    @property
    def keyboard_index(self):
        return int(self.login_ui.key_row) * 10 + int(self.login_ui.key_col)

    @keyboard_index.setter
    def keyboard_index(self, value):
        value = max(0, min(49, int(value)))
        self.login_ui.key_row, self.login_ui.key_col = divmod(value, 10)

    @property
    def keyboard_lower(self):
        return bool(self.login_ui.shift)

    @keyboard_lower.setter
    def keyboard_lower(self, value):
        self.login_ui.shift = bool(value)

    @property
    def keyboard_symbols(self):
        return self.login_ui.keyboard_page == "symbols"

    @keyboard_symbols.setter
    def keyboard_symbols(self, value):
        self.login_ui.keyboard_page = "symbols" if value else "letters"

    def start_catalog_load(self):
        if self.catalog_ready or self.worker is not None: return
        def load():
            try:
                import darkz_store
                systems, source, warning = normalize_catalog_result(darkz_store.load_catalog())
                self.q.put(("catalog", systems, "", source, warning))
            except Exception as exc:
                self.q.put(("catalog", [], str(exc), "", ""))
        self.worker=threading.Thread(target=load,daemon=True); self.worker.start()

    def network_probe(self):
        try:
            result=subprocess.run(["/bin/sh",str(APP/"network-first-run.sh"),"--probe"],capture_output=True,text=True,timeout=5)
            if result.returncode==0 and result.stdout.strip():
                data=json.loads(result.stdout.strip().splitlines()[-1]); return data if isinstance(data,dict) else {}
        except Exception as exc: log("network probe: "+str(exc))
        return {}
    def start_network_check(self):
        self.net_busy=True; self.net_message="Checking internet access..."
        def check():
            probe=self.network_probe(); ok=False
            if self.net_mode=="cable":
                iface=str(probe.get("usb_iface") or "")
                if iface:
                    try:
                        subprocess.run(["ip","link","set",iface,"up"],capture_output=True,timeout=4)
                        if not probe.get("usb_addr"):
                            if shutil.which("dhclient"): subprocess.run(["dhclient","-1",iface],capture_output=True,timeout=12)
                            elif shutil.which("udhcpc"): subprocess.run(["udhcpc","-i",iface,"-n","-q","-t","5"],capture_output=True,timeout=12)
                        probe=self.network_probe()
                    except Exception as exc: log("USB cable setup: "+str(exc))
            try:
                req=urllib.request.Request(AUTH_API+"/api/health",headers={"User-Agent":"DARKZ-HRZ-STORE-R36S/1.0"})
                with urllib.request.urlopen(req,timeout=7) as response: data=json.loads(response.read().decode("utf-8"))
                ok=bool(data.get("ok"))
            except Exception as exc: log("network check: "+str(exc))
            if ok: message="Internet verified. DARK LOGIN is online."
            elif probe.get("usb_iface"): message="USB cable detected: "+str(probe.get("usb_iface"))+" "+str(probe.get("usb_addr") or "")+". Check PC internet sharing and press B to retry."
            elif probe.get("wifi_iface"): message="Wi-Fi adapter detected: "+str(probe.get("wifi_iface"))+". Connect in ArkOS, then press B to retry."
            else: message="No internet verified. Choose a connection method on the left."
            self.q.put(("network",ok,message,probe))
        threading.Thread(target=check,daemon=True).start()
    def start_wifi_scan(self):
        self.net_mode="dongle"; self.net_busy=True; self.net_error=""; self.net_message="Scanning for USB Wi-Fi adapters..."; self.net_ssids=[]
        def scan():
            probe=self.network_probe(); iface=str(probe.get("wifi_iface") or "")
            if not iface: self.q.put(("wifi_scan",[],"No Wi-Fi interface detected. Plug a supported USB Wi-Fi dongle into OTG, wait for ArkOS, then scan again.",probe)); return
            try:
                rows=[]
                if shutil.which("nmcli"):
                    r=subprocess.run(["nmcli","-t","-f","SSID,SIGNAL,SECURITY","dev","wifi","list","ifname",iface],capture_output=True,text=True,timeout=18)
                    if r.returncode: raise RuntimeError((r.stderr or "Wi-Fi scan failed").strip())
                    for line in r.stdout.splitlines():
                        parts=line.split(":"); ssid=parts[0].replace(r"\:",":").strip() if parts else ""
                        if ssid and all(x["ssid"]!=ssid for x in rows): rows.append({"ssid":ssid,"signal":parts[1] if len(parts)>1 else "","security":":".join(parts[2:]) if len(parts)>2 else ""})
                elif shutil.which("iwlist"):
                    r=subprocess.run(["iwlist",iface,"scan"],capture_output=True,text=True,timeout=20)
                    if r.returncode: raise RuntimeError((r.stderr or "iwlist scan failed").strip())
                    for ssid in re.findall(r'ESSID:"([^"\n]*)"',r.stdout):
                        if ssid and all(x["ssid"]!=ssid for x in rows): rows.append({"ssid":ssid,"signal":"","security":""})
                else: raise RuntimeError("ArkOS has no nmcli or iwlist scan utility. Use ArkOS Wi-Fi settings.")
                self.q.put(("wifi_scan",rows,"" if rows else "No networks found. Check the dongle and scan again.",probe))
            except Exception as exc: self.q.put(("wifi_scan",[],str(exc),probe))
        threading.Thread(target=scan,daemon=True).start()
    def connect_wifi(self,ssid,password):
        self.net_busy=True; self.net_message="Connecting to "+ssid+"..."
        def work():
            probe=self.network_probe(); iface=str(probe.get("wifi_iface") or "")
            if not iface: self.q.put(("wifi_connect",False,"Wi-Fi adapter disconnected.",probe)); return
            try:
                if shutil.which("nmcli"):
                    cmd=["nmcli","--wait","25","dev","wifi","connect",ssid,"ifname",iface]
                    if password: cmd.extend(["password",password])
                    r=subprocess.run(cmd,capture_output=True,text=True,timeout=30)
                    if r.returncode: raise RuntimeError((r.stderr or r.stdout or "Connection failed").strip())
                elif shutil.which("wpa_cli"):
                    def wp(*args): return subprocess.run(["wpa_cli","-i",iface,*args],capture_output=True,text=True,timeout=6)
                    nid=wp("add_network").stdout.strip().splitlines()[-1]
                    if not nid.isdigit(): raise RuntimeError("Could not create a Wi-Fi profile")
                    wp("set_network",nid,"ssid",json.dumps(ssid))
                    if password: wp("set_network",nid,"psk",json.dumps(password))
                    else: wp("set_network",nid,"key_mgmt","NONE")
                    if wp("enable_network",nid).returncode: raise RuntimeError("Could not enable Wi-Fi network")
                    wp("select_network",nid); wp("save_config")
                    if shutil.which("udhcpc"): subprocess.run(["udhcpc","-i",iface,"-n","-q","-t","5"],capture_output=True,timeout=12)
                    elif shutil.which("dhclient"): subprocess.run(["dhclient","-1",iface],capture_output=True,timeout=12)
                else: raise RuntimeError("No nmcli or wpa_cli. Connect using ArkOS Wi-Fi settings.")
                self.q.put(("wifi_connect",True,"Connected to "+ssid+". Checking internet...",probe))
            except Exception as exc: self.q.put(("wifi_connect",False,str(exc),probe))
        threading.Thread(target=work,daemon=True).start()
    def choose_network_option(self):
        if self.net_mode=="menu":
            if self.net_choice==0: self.net_mode="cable"; self.start_network_check()
            elif self.net_choice==1: self.start_wifi_scan()
            else: self.net_mode="arkos"; self.start_network_check()
        elif self.net_mode in ("cable","arkos"):
            if self.net_ok: self.stage="login"; self.g.s.SDL_StartTextInput()
            else: self.start_network_check()
        elif self.net_mode=="dongle":
            if self.net_ssids:
                item=self.net_ssids[self.net_selected%len(self.net_ssids)]; self.net_password_ssid=item["ssid"]; self.open_virtual_keyboard("wifi_password")
            else: self.start_wifi_scan()

    def auth_request(self,mode,username,password):
        def work():
            try:
                body=json.dumps({"username":username,"password":password}).encode("utf-8")
                req=urllib.request.Request(AUTH_API+"/api/auth/"+mode,data=body,headers={"Content-Type":"application/json","User-Agent":"Mozilla/5.0 DARKZ-HRZ-STORE-R36S/1.0"},method="POST")
                with urllib.request.urlopen(req,timeout=20) as response: result=json.loads(response.read().decode("utf-8"))
                token=str(result.get("token") or "")
                if not token: raise RuntimeError("O servidor não retornou uma sessão DARK LOGIN.")
                ACCOUNT_FILE.parent.mkdir(parents=True,exist_ok=True)
                ACCOUNT_FILE.write_text(json.dumps({"token":token,"username":username}),encoding="utf-8")
                try: ACCOUNT_FILE.chmod(0o600)
                except OSError: pass
                self.q.put(("auth",result,""))
            except urllib.error.HTTPError as exc:
                try: detail=json.loads(exc.read().decode("utf-8")).get("error","Falha no DARK LOGIN")
                except Exception: detail="Falha no DARK LOGIN (HTTP %s)"%exc.code
                self.q.put(("auth",None,str(detail)))
            except Exception as exc: self.q.put(("auth",None,str(exc)))
        self.auth_busy=True; self.auth_error=""
        threading.Thread(target=work,daemon=True).start()

    def keyboard_label(self,index):
        key=self.keyboard[index]
        if index>=36: return key
        if self.keyboard_symbols:
            symbols="!@#$%^&*()[]{}+=?.,:;<>~`'\\|/\""
            return symbols[index%len(symbols)]
        if self.keyboard_lower and key.isalpha(): return key.lower()
        return key

    def auth_submit(self):
        if self.auth_busy: return
        name=self.login_username.strip()
        invalid_name=len(name)<3
        invalid_password=(not self.login_password) or (self.auth_mode=="register" and len(self.login_password)<8)
        valid_name=(3<=len(name)<=20 and name.isascii() and all(ch.isalnum() or ch=="_" for ch in name))
        if not valid_name or invalid_password:
            self.auth_error="Use 3 a 20 letras, numeros ou sublinhados. No cadastro, a senha deve ter pelo menos 8 caracteres."; return
        self.auth_request(self.auth_mode,name,self.login_password)

    def logout(self):
        token=self.auth_token
        self.auth_token=None; self.auth_user=None; self.login_username=""; self.login_password=""
        self.login_field=0; self.active_input=0; self.modal=None; self.page="home"; self.selected=-1
        self.stage="login"; self.g.s.SDL_StartTextInput()
        try: ACCOUNT_FILE.unlink()
        except OSError: pass
        if token:
            def revoke():
                try:
                    req=urllib.request.Request(AUTH_API+"/api/auth/logout",data=b"{}",headers={"Authorization":"Bearer "+token,"Content-Type":"application/json","User-Agent":"Mozilla/5.0 DARKZ-HRZ-STORE-R36S/1.0"},method="POST")
                    urllib.request.urlopen(req,timeout=8).close()
                except Exception as exc: log("logout revoke: "+str(exc))
            threading.Thread(target=revoke,daemon=True).start()

    def set_page(self,name):
        if name not in PAGES: return
        self.page=name; self.scroll=0; self.selected=-1; self.modal=None; self.search=""
        if name=="roms" and not self.catalog_ready:
            self.start_catalog_load()

    def hotspots(self):
        if self.page=="roms" and not self.catalog_ready: return []
        hs=self.pages[self.page].get("hotspots",[])
        if self.search and self.page in ("roms","retro"):
            q=self.search.lower()
            hs=[h for h in hs if q in (h.get("title","")+" "+h.get("description","")+" "+h.get("meta","")).lower()]
        return hs

    def max_scroll(self):
        return max(0,int(self.pages[self.page].get("height",0))-VIEW_H)

    def keep_visible(self):
        hs=self.hotspots()
        if self.selected<0 or self.selected>=len(hs): return
        h=hs[self.selected]; top=float(h.get("y",0)); bottom=top+float(h.get("h",0))
        if top<self.scroll+8: self.scroll=max(0,int(top-8))
        elif bottom>self.scroll+VIEW_H-8: self.scroll=min(self.max_scroll(),int(bottom-VIEW_H+8))

    def move(self,step):
        if self.stage=="login":
            self.login_navigate(0,step)
            return
        if self.modal:
            typ=self.modal.get("type")
            if typ=="destination":
                opts=self.modal.get("options",[])
                if opts: self.modal["index"]=(int(self.modal.get("index",0))+step)%len(opts)
            elif typ in ("system","friends","installed"):
                count=5 if typ=="system" else len(getattr(self,"incoming_requests",[]))+len(self.friends)+len(getattr(self,"outgoing_requests",[]))+1 if typ=="friends" else 2
                self.modal["index"]=(int(self.modal.get("index",0))+step)%max(1,count)
            elif typ=="settings": self.modal["index"]=(int(self.modal.get("index",0))+step)%2
            elif typ=="keyboard": self.virtual_keyboard_index=(self.virtual_keyboard_index+step*10)%len(self.virtual_keyboard)
            return
        hs=self.hotspots()
        if not hs: self.selected=-1; return
        self.selected=0 if self.selected<0 and step>=0 else len(hs)-1 if self.selected<0 else (self.selected+step)%len(hs)
        self.keep_visible()

    def draw(self):
        if self.stage=="wifi": self.draw_wifi(); return
        if self.stage=="login": self.draw_login(); return
        g=self.g; g.fill(0,0,W,H,(16,17,15,255))
        g.copy(self.headers.get(self.page),None,Rect(0,0,W,HEADER_H))
        self.draw_nav()
        remaining=VIEW_H; dy=HEADER_H; offset=self.scroll
        idx=offset//TILE_H; sy=offset%TILE_H
        while remaining>0 and idx<len(self.tiles[self.page]):
            tex=self.tiles[self.page][idx]
            if not tex: break
            tw,th=g.size(tex); take=min(remaining,th-sy)
            if take<=0: idx+=1; sy=0; continue
            g.copy(tex,Rect(0,sy,W,take),Rect(0,dy,W,take))
            remaining-=take; dy+=take; idx+=1; sy=0
        hs=self.hotspots()
        if self.page=="roms" and not self.catalog_ready:
            g.fill(28,140,584,86,(20,22,18,245)); g.border(28,140,584,86,(220,75,54,255),1)
            g.text("CONECTANDO AO CATÃƒÂLOGO DARKZ",48,158,16,(238,234,224,255),"barlow")
            g.text("Carregando jogos GBA e PlayStation...",48,190,10,(170,174,158,255))
        elif self.page=="roms" and self.catalog_ready:
            count=sum(len(x.get("files",[])) for x in self.catalog if isinstance(x,dict))
            g.fill(430,120,198,22,(20,22,18,235)); g.text("CATÃƒÂLOGO: %d JOGOS"%count,440,125,9,(220,75,54,255),"bold")
        if 0<=self.selected<len(hs):
            h=hs[self.selected]; x=int(h["x"]); y=int(h["y"]-self.scroll+HEADER_H)
            w=int(h["w"]); hh=int(h["h"])
            if y+hh>HEADER_H and y<H:
                g.border(x,max(HEADER_H,y),w,min(hh,H-max(HEADER_H,y)),(220,75,54,230),2)

    def draw_nav(self):
        g=self.g
        for i,(label,page) in enumerate((("ROMS","roms"),("PORTS","retro"),("STREAM","streaming"))):
            x=210+i*116; active=self.page==page; focus=self.nav_focus and active
            g.fill(x,88,112,24,(220,75,54,255) if active else (20,22,18,220))
            if focus: g.border(x-2,86,116,28,(245,241,230,255),2)
            g.text(label,x+56,94,9,(255,255,255,255) if active else (180,184,170,255),"bold",True)

    def draw_wifi(self):
        g=self.g; g.fill(0,0,W,H,(15,17,15,255)); g.fill(0,0,W,6,(220,75,54,255))
        g.text("CONNECT TO THE INTERNET",32,22,25,(245,241,230,255),"barlow")
        g.text("CHOOSE HOW YOUR R36S WILL GET ONLINE",34,56,9,(220,75,54,255),"bold")
        opts=[("USB-C CABLE TO PC","Share your PC internet over the OTG data cable."),("USB WI-FI DONGLE","Scan for networks with a compatible USB adapter."),("ARKOS WI-FI MODE","Use a Wi-Fi connection already configured in ArkOS.")]
        for i,(title,desc) in enumerate(opts):
            y=92+i*76; active=self.net_mode=="menu" and i==self.net_choice
            g.fill(28,y,264,64,(220,75,54,255) if active else (27,30,25,255)); g.border(28,y,264,64,(245,241,230,255) if active else (67,74,61,255),2 if active else 1)
            ix,iy=43,y+15
            if i==0:
                g.fill(ix+5,iy+7,25,18,(230,232,220,255)); g.border(ix+5,iy+7,25,18,(12,14,12,255),1); g.fill(ix+12,iy+2,11,7,(230,232,220,255)); g.fill(ix+15,iy+24,5,13,(230,232,220,255)); g.s.SDL_SetRenderDrawColor(g.renderer,230,232,220,255); g.s.SDL_RenderDrawLine(g.renderer,ix+17,iy+37,ix+17,iy+43)
            elif i==1:
                g.fill(ix+2,iy+11,38,15,(230,232,220,255)); g.border(ix+2,iy+11,38,15,(12,14,12,255),1); g.fill(ix+34,iy+14,9,9,(220,75,54,255)); g.s.SDL_SetRenderDrawColor(g.renderer,230,232,220,255); g.s.SDL_RenderDrawLine(g.renderer,ix+18,iy+11,ix+18,iy+1); g.s.SDL_RenderDrawLine(g.renderer,ix+18,iy+1,ix+25,iy+1)
            else:
                g.s.SDL_SetRenderDrawColor(g.renderer,230,232,220,255); g.s.SDL_RenderDrawLine(g.renderer,ix+5,iy+30,ix+19,iy+16); g.s.SDL_RenderDrawLine(g.renderer,ix+19,iy+16,ix+33,iy+30); g.s.SDL_RenderDrawLine(g.renderer,ix+10,iy+30,ix+19,iy+22); g.s.SDL_RenderDrawLine(g.renderer,ix+19,iy+22,ix+28,iy+30); g.fill(ix+17,iy+33,5,5,(230,232,220,255))
            g.text(title,98,y+12,10,(255,255,255,255) if active else (225,228,216,255),"bold"); g.wrap(desc,98,y+31,178,8,(245,235,225,255) if active else (155,162,148,255),"manrope",2,2)
        g.fill(308,92,304,292,(23,26,22,255)); g.border(308,92,304,292,(69,76,63,255),1)
        if self.net_mode=="menu": title="CONNECTION GUIDE"; lines=["Select a connection on the left.","USB-C cable: connect the R36S OTG port to your PC.","USB Wi-Fi dongle: plug a supported adapter into OTG, then scan.","ArkOS Wi-Fi: use the network already configured in the system."]
        elif self.net_mode=="cable":
            title="USB-C CABLE SETUP"; lines=["1. Use a USB-C DATA cable (not charge-only).","2. Connect the R36S OTG port to your PC.","3. Keep the PC connected to Wi-Fi or Ethernet.","4. Enable internet sharing for the USB network adapter on Windows.","5. Press B to test the connection."]
            if self.net_info.get("usb_iface"): lines.append("Detected: "+str(self.net_info.get("usb_iface"))+" "+str(self.net_info.get("usb_addr") or ""))
            if self.net_message: lines.append(self.net_message)
        elif self.net_mode=="dongle":
            title="USB WI-FI DONGLE"; lines=["1. Plug a supported USB Wi-Fi dongle into the OTG adapter.","2. Wait for ArkOS to detect its wireless interface.","3. Press B to scan nearby networks.","4. Select a network and enter its password."]
            if self.net_busy: lines.append("Scanning...")
            elif self.net_ssids:
                lines.append("AVAILABLE NETWORKS:")
                for i,item in enumerate(self.net_ssids[:5]): lines.append(("> " if i==self.net_selected else "  ")+item["ssid"]+"  "+str(item.get("signal",""))+"%")
                lines.append("UP/DOWN: choose network. B: select.")
            elif self.net_error: lines.append(self.net_error)
            elif self.net_message: lines.append(self.net_message)
        else:
            title="ARKOS WI-FI MODE"; lines=["1. Open ArkOS network settings.","2. Connect to your Wi-Fi network there.","3. Return to DARKZ HRZ STORE.","4. Press B to test the connection."]
            if self.net_info.get("wifi_iface"): lines.append("Detected: "+str(self.net_info.get("wifi_iface"))+" / "+str(self.net_info.get("wifi_ssid") or "not connected"))
            if self.net_message: lines.append(self.net_message)
        g.text(title,326,110,16,(245,241,230,255),"barlow"); y=146
        for line in lines[:9]: g.wrap(line,326,y,266,9,(205,210,198,255),"manrope",2,2); y+=29
        if self.net_busy: g.text("CHECKING...",326,344,9,(220,75,54,255),"bold")
        elif self.net_ok: g.text("INTERNET VERIFIED",326,344,10,(120,220,130,255),"bold")
        else: g.text("NOT CONNECTED",326,344,9,(220,145,120,255),"bold")
        g.text("D-PAD: MOVE   B: SELECT / RETRY   A: BACK",32,414,9,(220,220,210,255),"bold"); g.text("USB-C DATA CABLE  /  USB WI-FI DONGLE  /  ARKOS WI-FI",32,438,8,(135,143,130,255))

    def draw_login(self):
        logo=self.g.image(APP/"assets"/"darkz-mark.png")
        self.login_ui.draw(self.g,Rect,logo,self.auth_busy,self.auth_error)

    def modal_box(self,title):
        g=self.g
        g.fill(0,0,W,H,(0,0,0,185))
        g.fill(28,84,584,312,(20,22,18,255))
        g.border(28,84,584,312,(70,78,62,255),1)
        g.fill(28,84,584,3,(220,75,54,255))
        g.text(title.upper(),48,104,25,(238,234,224,255),"barlow")


    def tr(self,key):
        return darkz_settings.translate(getattr(self,"language","en"),key)

    def open_system_menu(self):
        self.system_menu_index=0
        self.modal={"type":"system","index":0}

    def open_settings(self):
        self.modal={"type":"settings","index":0 if getattr(self,"language","en")=="en" else 1}

    def open_friends(self):
        self.friends=[]
        self.incoming_requests=[]
        self.outgoing_requests=[]
        self.friends_loading=True
        self.social_error=""
        self.modal={"type":"friends","index":0}
        self.social_request("friends")

    def open_chat(self,username):
        self.chat_friend=str(username)
        self.chat_messages=[]
        self.chat_after_id=0
        self.chat_status=""
        self.social_error=""
        self.modal={"type":"chat","index":0}
        self.social_request("chat_initial",self.chat_friend,0)

    def social_request(self,kind,username="",after=0,message=""):
        if not self.auth_token:
            self.social_error="DARK LOGIN session required."
            return
        if self.social_busy:
            pending=getattr(self,"social_pending",None)
            if pending is None: self.social_pending=[]; pending=self.social_pending
            if kind=="chat_poll" and any(item[0]=="chat_poll" for item in pending): return
            if len(pending)>=5:
                self.social_error="Social request queue is full. Please wait."
                return
            pending.append((kind,username,int(after or 0),message))
            return
        self.social_busy=True
        token=self.auth_token
        def work():
            try:
                if kind=="friends": result=darkz_social.fetch_friends(token)
                elif kind in ("chat_initial","chat_poll"): result=darkz_social.fetch_messages(token,username,after)
                elif kind=="send": result=darkz_social.send_message(token,username,message)
                elif kind=="add_friend": result=darkz_social.add_friend(token,username)
                elif kind=="friend_accept": result=darkz_social.respond_friend(token,username,"accept")
                elif kind=="friend_decline": result=darkz_social.respond_friend(token,username,"decline")
                elif kind=="friend_cancel": result=darkz_social.cancel_friend_request(token,username)
                elif kind=="block_friend": result=darkz_social.block_friend(token,username)
                elif kind=="report_message": result=darkz_social.report_message(token,after)
                else: raise ValueError("Unknown social operation.")
                self.q.put(("social",kind,result,""))
            except urllib.error.HTTPError as exc:
                try: detail=json.loads(exc.read().decode("utf-8")).get("error","HTTP "+str(exc.code))
                except Exception: detail="HTTP "+str(exc.code)
                self.q.put(("social",kind,None,str(detail)))
            except Exception as exc: self.q.put(("social",kind,None,str(exc)))
        threading.Thread(target=work,daemon=True).start()

    def open_virtual_keyboard(self,target):
        self.virtual_input_target=target
        self.virtual_input=""
        self.virtual_keyboard=list(self.keyboard)+["DONE"]
        self.virtual_keyboard_index=10
        self.virtual_keyboard_lower=False
        self.virtual_keyboard_symbols=False
        self.keyboard_return_modal=dict(self.modal or {})
        self.modal={"type":"keyboard","title":("WI-FI PASSWORD" if target=="wifi_password" else self.tr("friend_username") if target=="friend" else self.tr("message_hint"))}

    def virtual_key_label(self,index):
        if index>=len(self.keyboard): return "DONE"
        key=self.keyboard[index]
        if index>=36: return key
        if self.virtual_keyboard_symbols:
            symbols="!@#$%^&*()[]{}+=?.,:;<>~'\\|/\""
            return symbols[index%len(symbols)]
        if self.virtual_keyboard_lower and key.isalpha(): return key.lower()
        return key

    def virtual_key_select(self):
        key=self.virtual_key_label(self.virtual_keyboard_index)
        if key=="DEL": self.virtual_input=self.virtual_input[:-1]
        elif key=="SPACE": self.virtual_input+=" "
        elif key=="DONE":
            target=self.virtual_input_target
            value=self.virtual_input.strip()
            self.modal=self.keyboard_return_modal or {"type":"friends","index":0}
            self.keyboard_return_modal=None
            if target=="friend":
                if not value: self.social_error="Enter a username."
                else: self.social_request("add_friend",value)
            elif target=="chat":
                if not value: self.chat_status="Message is empty."
                else: self.social_request("send",self.chat_friend,message=value)
            elif target=="wifi_password":
                self.net_mode="dongle"; self.connect_wifi(self.net_password_ssid,value)
        elif self.virtual_input_target=="friend":
            if len(self.virtual_input)<20 and (key.isalnum() or key=="_"): self.virtual_input+=key
        elif len(self.virtual_input)<500: self.virtual_input+=key

    def draw_system_menu(self):
        g=self.g; self.modal_box(self.tr("system_menu"))
        rows=[self.tr("open_settings"),self.tr("open_friends"),self.tr("account"),self.tr("help"),self.tr("close")]
        for i,label in enumerate(rows):
            y=154+i*38; active=i==int(self.modal.get("index",0))
            g.fill(48,y,544,30,(220,75,54,255) if active else (30,32,27,255))
            g.text(label,62,y+7,11,(255,255,255,255) if active else (220,220,210,255),"bold")
        g.text(self.tr("exit_hint"),48,354,9,(150,155,143,255))

    def draw_settings(self):
        g=self.g; self.modal_box(self.tr("settings_title"))
        g.text(self.tr("language"),48,164,11,(220,75,54,255),"bold")
        choices=[("en",self.tr("english")),("pt-BR",self.tr("portuguese_br"))]
        for i,(code,label) in enumerate(choices):
            y=204+i*48; active=self.language==code
            g.fill(48,y,544,36,(220,75,54,255) if active else (30,32,27,255))
            g.text(("> " if active else "  ")+label,64,y+10,12,(255,255,255,255) if active else (220,220,210,255),"bold")
        g.text("B: SELECT    A: BACK",48,354,10,(150,155,143,255))

    def draw_friends(self):
        g=self.g; self.modal_box(self.tr("friends_title"))
        incoming=list(getattr(self,"incoming_requests",[]))
        friends=list(self.friends)
        outgoing=list(getattr(self,"outgoing_requests",[]))
        rows=([{"kind":"incoming","username":x.get("username","")} for x in incoming]
              +[{"kind":"friend","username":x.get("username","")} for x in friends]
              +[{"kind":"outgoing","username":x.get("username","")} for x in outgoing]
              +[{"kind":"add","username":"+ "+self.tr("add_friend")}])
        if self.friends_loading: g.text(self.tr("loading"),48,145,12,(220,220,210,255))
        elif not incoming and not friends and not outgoing: g.text(self.tr("no_friends"),48,145,11,(220,220,210,255))
        index=int(self.modal.get("index",0))
        start=max(0,min(index-3,max(0,len(rows)-6)))
        for row,item in enumerate(rows[start:start+6]):
            idx=start+row; y=166+row*29; active=idx==index
            kind=item["kind"]; name=str(item.get("username",""))
            if kind=="incoming": label="PEDIDO / "+name
            elif kind=="outgoing": label="ENVIADO / "+name
            elif kind=="add": label=name
            else: label=name
            g.fill(48,y,544,25,(220,75,54,255) if active else (30,32,27,255))
            g.text(label[:43],62,y+6,9,(255,255,255,255) if active else (220,220,210,255),"bold")
        g.text("B: ACCEPT / OPEN    X: DECLINE / CANCEL    ADD: B",48,350,8,(150,155,143,255))
        if self.social_error: g.wrap(self.social_error[:80],48,367,530,8,(255,130,110,255),max_lines=2)

    def draw_chat(self):
        g=self.g; self.modal_box(self.tr("chat_title")+" / "+self.chat_friend)
        g.text("PRIVATE CHAT / DO NOT SHARE PERSONAL DATA",48,128,8,(235,205,130,255),"bold")
        messages=self.chat_messages[-6:]
        if not messages: g.text(self.tr("loading") if self.social_busy else "No messages yet.",48,158,10,(180,184,170,255))
        for i,item in enumerate(messages):
            y=158+i*26
            sender=str(item.get("sender",""))
            own=sender.lower()==str((self.auth_user or {}).get("username","")).lower()
            g.text(("YOU" if own else sender.upper())[:18],48,y,8,(220,75,54,255) if own else (170,180,160,255),"bold")
            g.wrap(str(item.get("body",""))[:300],48,y+10,520,8,(238,234,224,255),"manrope",2,2)
        g.fill(48,322,544,31,(220,75,54,255))
        g.text(self.tr("compose")+"  /  B",64,332,9,(255,255,255,255),"bold")
        status=self.social_error or self.chat_status
        if status: g.wrap(status[:90],48,360,530,8,(255,130,110,255),max_lines=2)
        g.text("X: REPORT LAST MESSAGE    Y: BLOCK FRIEND    A: BACK",48,385,8,(150,155,143,255),"bold")

    def draw_virtual_keyboard(self):
        g=self.g
        g.fill(0,0,W,H,(0,0,0,190))
        g.fill(20,46,600,390,(20,22,18,255)); g.border(20,46,600,390,(70,78,62,255),1)
        g.fill(20,46,600,3,(220,75,54,255))
        g.text(self.modal.get("title","INPUT"),40,62,20,(238,234,224,255),"barlow")
        g.fill(40,100,560,56,(10,12,10,255)); g.border(40,100,560,56,(75,80,67,255),1)
        g.wrap(self.virtual_input[-90:] or self.tr("message_hint"),52,110,536,10,(238,234,224,255),"manrope",3,2)
        for idx,key in enumerate(self.virtual_keyboard):
            row,col=divmod(idx,10); x=40+col*56; y=174+row*35
            active=idx==self.virtual_keyboard_index
            width=108 if key=="DONE" else 52
            if key=="DONE": x=40+4*56
            g.fill(x,y,width,28,(220,75,54,255) if active else (31,34,28,255))
            g.border(x,y,width,28,(245,241,230,255) if active else (67,72,60,255),1)
            g.text(self.virtual_key_label(idx),x+width//2,y+7,8,(255,255,255,255) if active else (205,208,195,255),"bold",True)
        g.text("D-PAD/ANALOG: MOVE   B: SELECT   A: BACK   L1: CASE   R1: SYMBOLS",40,388,8,(150,155,143,255))

    def poll_chat_timer(self):
        if self.modal and self.modal.get("type")=="chat" and not self.social_busy and time.monotonic()>=self.chat_next_poll:
            self.social_request("chat_poll",self.chat_friend,self.chat_after_id)

    def draw_modal(self):
        if not self.modal: return
        g=self.g; m=self.modal; typ=m["type"]
        if typ=="system":
            self.draw_system_menu(); return
        elif typ=="settings":
            self.draw_settings(); return
        elif typ=="friends":
            self.draw_friends(); return
        elif typ=="chat":
            self.draw_chat(); return
        elif typ=="keyboard":
            self.draw_virtual_keyboard(); return
        elif typ=="installed":
            self.modal_box("INSTALLATION COMPLETE")
            for i,line in enumerate(m.get("lines",[])[:4]): g.wrap(line,48,146+i*24,530,9,(220,220,210,255),"manrope",2,2)
            for i,label in enumerate((self.tr("test_game"),self.tr("close"))):
                y=280+i*42; active=i==int(m.get("index",0))
                g.fill(48,y,544,34,(220,75,54,255) if active else (30,32,27,255))
                g.text(label,64,y+10,11,(255,255,255,255) if active else (220,220,210,255),"bold")
            return
        elif typ=="account":
            self.modal_box("DARK LOGIN")
            user=self.auth_user or {}
            g.text("CONNECTED ACCOUNT",48,150,11,(220,75,54,255),"bold")
            g.text(str(user.get("username") or "DARK PLAYER"),48,180,24,(245,241,230,255),"barlow")
            g.text("DARK POINTS: "+str(user.get("dark_points",0)),48,225,13,(238,234,224,255),"bold")
            g.text("LEVEL: "+str(user.get("level",1))+"   XP: "+str(user.get("xp",0)),48,255,11,(180,184,170,255))
            g.text("B: CLOSE     X: SIGN OUT",48,342,11,(220,75,54,255),"bold")
            return
        self.modal_box(m.get("title","DARKZ HRZ STORE"))
        if typ=="rom":
            item=m["item"]
            g.text(item.get("title","ROM"),48,146,17,(238,234,224,255),"bold")
            g.text("SYSTEM: "+str(item.get("system","")),48,176,11,(220,75,54,255),"bold")
            g.text("SIZE: "+self.bytes(item.get("size",0)),48,198,11)
            g.wrap("Source: Internet Archive. Download only content you own or are licensed to use.",48,224,530)
            g.text("Install checks file size and checksum when provided by the source.",48,274,9,(150,150,140,255))
            g.fill(48,338,185,38,(220,75,54,255)); g.text("DOWNLOAD ROM",140,349,12,(255,255,255,255),"bold",True)
            g.border(246,338,145,38,(90,91,80,255),1); g.text("CANCEL",318,349,11,(220,220,210,255),"bold",True)
        elif typ=="destination":
            g.text("CHOOSE WHERE TO SAVE THE FILE",48,150,11,(170,169,158,255))
            options=m["options"]; selected=int(m.get("index",0))
            start=max(0,min(selected-2,max(0,len(options)-5)))
            for row,opt in enumerate(options[start:start+5]):
                index=start+row; y=180+row*36; active=index==selected
                g.fill(48,y,544,30,(220,75,54,255) if active else (30,32,27,255))
                g.text(opt[0],60,y+7,10,(255,255,255,255) if active else (220,220,210,255),"bold")
        elif typ=="progress":
            g.text(m.get("amount",""),48,198,14,(238,234,224,255),"barlow")
            g.fill(48,248,544,10,(55,59,48,255))
            g.fill(48,248,int(544*m.get("percent",0)/100),10,(220,75,54,255))
            g.text(str(m.get("percent",0))+"%",48,274,12,(238,234,224,255),"bold")
            g.text("Não desligue o R36S durante a gravação.",48,318,10,(150,150,140,255))
        elif typ=="search":
            g.text("DIGITE PARA FILTRAR A LISTA",48,154,11,(170,169,158,255))
            g.fill(48,190,544,44,(10,12,10,255)); g.border(48,190,544,44,(75,80,67,255),1)
            g.text(self.search or "Pesquisar...",60,202,14)
            g.text("ENTER CONFIRMAR   ·   B VOLTAR",48,278,10,(150,150,140,255))
        else:
            for i,line in enumerate(m.get("lines",[m.get("description","")])[:7]):
                g.wrap(line,48,154+i*29,535)
            g.fill(440,338,152,38,(37,43,32,255)); g.text("FECHAR",516,349,11,(220,230,210,255),"bold",True)

    def bytes(self,n):
        try: n=max(0,int(n or 0))
        except Exception: n=0
        if n<1024: return str(n)+" B"
        if n<1024**2: return "%.1f KB"%(n/1024.0)
        if n<1024**3: return "%.1f MB"%(n/1024.0**2)
        return "%.2f GB"%(n/1024.0**3)

    def find_rom(self,h):
        title=str(h.get("title","")).strip().lower()
        meta=str(h.get("meta","")).strip()
        # The first metadata token is the platform (GBA/PS1), independent of
        # which typographic separator was used when the reference was captured.
        system=meta.split()[0].upper() if meta.split() else ""
        for source in self.catalog:
            if source.get("system")!=system: continue
            for item in source.get("files",[]):
                if str(item.get("title") or item.get("name") or "").strip().lower()==title:
                    return item
        return None

    def activate(self):
        if self.modal:
            typ=self.modal["type"]
            if typ=="system":
                actions=["open_settings","open_friends","account","help","close"]
                action=actions[int(self.modal.get("index",0))%len(actions)]
                if action=="open_settings": self.open_settings()
                elif action=="open_friends": self.open_friends()
                elif action=="account": self.modal={"type":"account"}
                elif action=="help": self.modal={"type":"message","title":self.tr("help"),"lines":[self.tr("exit_hint"),"B confirms. A goes back. D-pad and analog navigate."]}
                else: self.modal=None
            elif typ=="settings":
                self.language="en" if int(self.modal.get("index",0))==0 else "pt-BR"
                self.settings["language"]=self.language
                darkz_settings.save_settings(self.settings)
                self.modal={"type":"settings","index":0 if getattr(self,"language","en")=="en" else 1}
            elif typ=="friends":
                idx=int(self.modal.get("index",0))
                incoming=list(getattr(self,"incoming_requests",[]))
                friends=list(self.friends)
                outgoing=list(getattr(self,"outgoing_requests",[]))
                if idx<len(incoming):
                    self.social_request("friend_accept",incoming[idx].get("username",""))
                elif idx<len(incoming)+len(friends):
                    self.open_chat(friends[idx-len(incoming)].get("username",""))
                elif idx<len(incoming)+len(friends)+len(outgoing):
                    self.chat_status="This friend request is still pending."
                else:
                    self.open_virtual_keyboard("friend")
            elif typ=="chat": self.open_virtual_keyboard("chat")
            elif typ=="keyboard": self.virtual_key_select()
            elif typ=="installed":
                if int(self.modal.get("index",0))==0: self.test_game()
                else: self.modal=None
            elif typ=="rom": self.destination_menu()
            elif typ=="destination": self.start_download()
            elif typ=="search": self.submit_search()
            elif typ=="account": return
            else: self.modal=None
            return
        hs=self.hotspots()
        if self.selected<0 or self.selected>=len(hs): return
        h=hs[self.selected]
        if self.page=="home":
            name=h.get("title","").upper()
            self.set_page("roms" if name=="ROMS" else "retro" if name=="PORTS" else "streaming")
        elif self.page=="roms":
            item=self.find_rom(h)
            if item: self.rom=item; self.modal={"type":"rom","title":"CONFIRMAR DOWNLOAD","item":item}
            else: self.modal={"type":"message","title":"ITEM NÃO ENCONTRADO","lines":["O catálogo ainda está carregando. Aguarde e tente novamente."]}
        elif self.page=="retro":
            self.modal={"type":"message","title":h.get("title","PORT"),"lines":[h.get("description",""),h.get("status",""),"Este item ainda não possui ZIP publicado no catálogo DARKZ."]}
        else:
            self.modal={"type":"message","title":h.get("title","STREAMING"),"lines":[h.get("description",""),"INTEGRAÃƒâ€¡ÃƒÆ’O PENDENTE Ã¢â‚¬â€ nenhuma sessÃƒÂ£o falsa serÃƒÂ¡ exibida."]}

    def destination_menu(self):
        import darkz_store
        root=darkz_store.get_rom_root(); item=self.rom
        folder=darkz_store.SYSTEMS[str(item.get("system","GBA"))]["folder"]
        default=root/folder
        opts=[("AUTOMÃƒÂTICO  Ã¢â€ â€™  "+str(default),default),("RAIZ /roms  →  "+str(root),root)]
        for p in sorted([x for x in root.iterdir() if x.is_dir()],key=lambda x:x.name.lower()):
            if p not in (root,default): opts.append((str(p.relative_to(root))+"/",p))
        opts.append(("CANCELAR",None))
        self.modal={"type":"destination","title":"DESTINO DA INSTALAÇÃO","options":opts,"index":0,"root":root}

    def start_download(self):
        import darkz_store
        m=self.modal; folder=m["options"][m["index"]][1]
        if folder is None: self.modal=None; return
        try:
            folder=darkz_store.ensure_inside(m["root"],folder); folder.mkdir(parents=True,exist_ok=True)
            name=darkz_store.safe_filename(self.rom.get("name") or self.rom.get("title"))
            if (folder/name).exists():
                self.modal={"type":"message","title":"ARQUIVO EXISTENTE","lines":[name,"O arquivo já existe neste destino.","Não sobrescrevi o conteúdo existente."]}; return
        except Exception as e:
            self.modal={"type":"message","title":"ERRO DE DESTINO","lines":[str(e)]}; return
        item=self.rom
        self.modal={"type":"progress","title":"BAIXANDO / INSTALANDO","amount":"Preparando transferência…","percent":0}
        def work():
            try:
                result=darkz_store.download_rom(DownloadUI(self.q),item,folder)
                self.q.put(("done",result,""))
            except Exception as e: self.q.put(("done",None,str(e)))
        self.worker=threading.Thread(target=work,daemon=True); self.worker.start()

    def test_game(self):
        path=Path(self.modal.get("path",""))
        system=str(self.modal.get("system",""))
        command=darkz_emulators.resolve_launch_command(system,path)
        if not command:
            self.modal={"type":"message","title":"EMULATOR NOT FOUND","lines":[
                self.tr("no_emulator"),"Install a compatible ArkOS emulator/core and try again.",
                "The downloaded file remains installed."]}
            return
        self.launch_command=command
        self.modal=None

    def submit_search(self):
        self.g.s.SDL_StopTextInput()
        self.modal=None; q=self.search.strip().lower()
        hs=self.pages[self.page].get("hotspots",[])
        if not q: self.selected=-1; self.scroll=0; return
        for i,h in enumerate(hs):
            if q in (h.get("title","")+" "+h.get("description","")+" "+h.get("meta","")).lower():
                self.selected=i; self.keep_visible(); return
        self.modal={"type":"message","title":"NENHUM RESULTADO","lines":["Não encontrei itens com: "+q]}

    def open_search(self):
        if self.page not in ("roms","retro"): return
        self.search=""; self.modal={"type":"search","title":"BUSCAR NO CATÃƒÂLOGO"}
        self.g.s.SDL_StartTextInput()

    def poll(self):
        while True:
            try: ev=self.q.get_nowait()
            except queue.Empty: break
            if ev[0]=="network":
                self.net_ok=bool(ev[1]); self.net_message=str(ev[2]); self.net_busy=False
                self.net_info=ev[3] if len(ev)>3 and isinstance(ev[3],dict) else {}
                if self.net_ok: self.stage="login"; self.g.s.SDL_StartTextInput()
            elif ev[0]=="wifi_scan":
                self.net_ssids=ev[1] or []; self.net_error=str(ev[2] or ""); self.net_info=ev[3] if len(ev)>3 and isinstance(ev[3],dict) else {}
                self.net_iface=str(self.net_info.get("wifi_iface") or ""); self.net_selected=0; self.net_busy=False; self.net_message=self.net_error or "Select a Wi-Fi network."
            elif ev[0]=="wifi_connect":
                self.net_busy=False; self.net_error=str(ev[2] or ""); self.net_info=ev[3] if len(ev)>3 and isinstance(ev[3],dict) else {}
                if ev[1]: self.net_message=str(ev[2]); self.start_network_check()
                else: self.net_message=self.net_error
            elif ev[0]=="session":
                self.auth_token=ev[1]; self.auth_user=ev[2]
                self.stage="store"; self.page="home"; self.start_catalog_load()
            elif ev[0]=="auth":
                self.auth_busy=False
                if ev[2]: self.auth_error=str(ev[2])[:110]
                else:
                    self.auth_token=ev[1].get("token"); self.auth_user=ev[1].get("user") or {}
                    self.login_password=""; self.stage="store"; self.page="home"
                    self.g.s.SDL_StopTextInput(); self.start_catalog_load()
            elif ev[0]=="catalog":
                self.catalog=ev[1] if isinstance(ev[1],list) else []
                self.catalog_ready=True; self.worker=None
                self.catalog_source=str(ev[3] or "") if len(ev)>3 else ""
                self.catalog_warning=str(ev[4] or "") if len(ev)>4 else ""
                if ev[2]: self.modal={"type":"message","title":"CATALOGO INDISPONIVEL","lines":[str(ev[2])[:150],"Confira a conexão com o servidor DARKZ."]}
                elif not self.catalog: self.modal={"type":"message","title":"CATALOGO VAZIO","lines":["O servidor respondeu, mas não entregou jogos."]}
            elif ev[0]=="progress" and self.modal and self.modal.get("type")=="progress":
                n,total=int(ev[1]),int(ev[2] or 0)
                self.modal["percent"]=min(100,int(n*100/total)) if total else 0
                self.modal["amount"]=self.bytes(n)+(" / "+self.bytes(total) if total else "")
            elif ev[0]=="done":
                self.worker=None
                if ev[2]: self.modal={"type":"message","title":"DOWNLOAD FAILED","lines":[ev[2][:170],"Check network and free space."]}
                else:
                    p,n=ev[1]
                    self.modal={"type":"installed","title":"INSTALLATION COMPLETE","path":str(p),"system":str((self.rom or {}).get("system","GBA")),"index":0,
                                "lines":["File: "+p.name,"Location: "+str(p.parent),"Transferred: "+self.bytes(n),"gamelist.xml updated."]}
            elif ev[0]=="social":
                _,kind,data,error=ev
                self.social_busy=False
                self.social_error=str(error)[:100] if error else ""
                if kind=="friends":
                    self.friends_loading=False
                    if not error and isinstance(data,dict):
                        self.friends=data.get("friends",[]) or []
                        self.incoming_requests=data.get("incoming_requests",[]) or []
                        self.outgoing_requests=data.get("outgoing_requests",[]) or []
                    elif not error:
                        self.friends=data or []
                        self.incoming_requests=[]; self.outgoing_requests=[]
                elif kind in ("chat_initial","chat_poll"):
                    if error:
                        self.chat_next_poll=time.monotonic()+10.0
                    elif self.modal and self.modal.get("type")=="chat":
                        incoming=data.get("messages",[]) if isinstance(data,dict) else []
                        if kind=="chat_initial": self.chat_messages=incoming
                        else:
                            known={int(x.get("id",0)) for x in self.chat_messages}
                            self.chat_messages.extend(x for x in incoming if int(x.get("id",0)) not in known)
                        self.chat_after_id=max(self.chat_after_id,int(data.get("cursor",self.chat_after_id) or 0))
                        self.chat_next_poll=time.monotonic()+5.0
                elif kind=="send":
                    if not error and isinstance(data,dict) and data.get("message"):
                        self.chat_messages.append(data["message"])
                        self.chat_after_id=max(self.chat_after_id,int(data["message"].get("id",0)))
                        self.chat_status=self.tr("message_sent")
                elif kind=="add_friend":
                    if not error:
                        self.chat_status="Friend request sent. Waiting for acceptance."
                        self.open_friends()
                elif kind in ("friend_accept","friend_decline","friend_cancel"):
                    if not error:
                        self.social_error=""
                        self.open_friends()
                    else:
                        self.social_error=str(error)[:100]
                elif kind=="block_friend":
                    if not error:
                        self.chat_status="User blocked. Chat disabled."
                        self.open_friends()
                elif kind=="report_message":
                    if not error: self.chat_status="Message reported to moderation."
                    else: self.chat_status=str(error)[:100]
                pending=getattr(self,"social_pending",[])
                while pending and not self.social_busy:
                    next_request=pending.pop(0)
                    if next_request[0]=="chat_poll" and not (self.modal and self.modal.get("type")=="chat"):
                        continue
                    self.social_request(*next_request)

    def back(self):
        if self.stage=="wifi": return True
        if self.stage=="login": return self.login_back()
        if self.modal:
            typ=self.modal.get("type")
            if typ=="keyboard":
                self.modal=self.keyboard_return_modal
                self.keyboard_return_modal=None
            elif typ in ("settings","friends","account","message","system"): self.modal=None
            elif typ=="chat": self.modal={"type":"friends","index":0}
            else:
                self.modal=None; self.g.s.SDL_StopTextInput()
        elif self.page!="home": self.set_page("home")
        else: return False
        return True


    def _dedupe_sdl_input(self,e):
        """Collapse duplicate events emitted for the same physical SDL controller input."""
        now=time.monotonic()
        event_type=int(e.type)
        if event_type in (0x603,0x604,0x651,0x652):
            family=1 if event_type in (0x603,0x604) else 2
            identity=(int(e.button.which),int(e.button.button),int(e.button.state))
            previous=getattr(self,"_last_button_event",None)
            if previous and previous[0]==identity and previous[1]!=family and now-previous[2]<0.085:
                self._last_button_event=(identity,family,now)
                return True
            self._last_button_event=(identity,family,now)
        elif event_type in (0x600,0x650):
            family=1 if event_type==0x600 else 2
            raw=int(e.axis.value)
            direction=-1 if raw < -10000 else (1 if raw > 10000 else 0)
            identity=(int(e.axis.which),int(e.axis.axis),direction)
            previous=getattr(self,"_last_axis_event",None)
            if previous and previous[0]==identity and previous[1]!=family and now-previous[2]<0.065:
                self._last_axis_event=(identity,family,now)
                return True
            self._last_axis_event=(identity,family,now)
        elif event_type==0x303:
            value=bytes(e.text.text).split(b"\0",1)[0]
            stamp=int(getattr(e.text,"timestamp",0))
            previous=getattr(self,"_last_text_event",None)
            marker=(stamp,value)
            if stamp and value and previous==marker:
                return True
            self._last_text_event=marker
        return False

    def _start_single_action(self):
        if self.stage=="login":
            self.login_activate()
        elif self.stage=="store":
            self.open_system_menu()
        elif self.stage=="wifi":
            self.choose_network_option()

    def _select_single_action(self):
        # SELECT alone changes the active input. START+SELECT always wins.
        if self.stage=="login":
            self.login_ui.cycle_target()

    def _handle_start_select(self,e):
        if not hasattr(self,"start_select"):
            self.start_select=StartSelectChord(start_button=6,select_button=4)
        if not hasattr(self,"start_single_pending"):
            self.start_single_pending=False
        if not hasattr(self,"start_chord_fired"):
            self.start_chord_fired=False
        event_type=int(e.type)
        if event_type not in (0x603,0x604,0x651,0x652):
            return None
        button=int(e.button.button)
        if button not in (4,6):
            return None
        is_down=event_type in (0x603,0x651)
        if is_down:
            chord=self.start_select.button_down(button)
            if chord:
                self.start_chord_fired=True
                self.start_single_pending=False
                log("global START+SELECT exit chord")
                try:
                    self.g.s.SDL_StopTextInput()
                except Exception:
                    pass
                return False
            if button==6:
                if self.stage=="login":
                    self.start_single_pending=True
                else:
                    self._start_single_action()
            return True

        was_chord=self.start_chord_fired
        pending=button==6 and self.start_single_pending
        self.start_select.button_up(button)
        if pending:
            self.start_single_pending=False
            if not was_chord:
                self._start_single_action()
        elif button==4 and not was_chord:
            self._select_single_action()
        if not self.start_select.held:
            self.start_chord_fired=False
        return True

    def login_navigate(self,dx=0,dy=0):
        self.login_ui.navigate(dx,dy)

    def login_activate(self):
        action=self.login_ui.activate()
        if action=="submit":
            self.auth_submit()
        elif action=="mode_changed":
            self.auth_error=""

    def login_back(self):
        action=self.login_ui.back()
        if action=="network":
            self.stage="wifi"
            self.net_mode="menu"
            self.start_network_check()
        return True

    def handle_login_event(self,e):
        action=self.login_ui.handle_event(e)
        if action=="submit":
            self.auth_submit()
        elif action=="mode_changed":
            self.auth_error=""
        elif action=="network":
            self.stage="wifi"
            self.net_mode="menu"
            self.start_network_check()
        return True

    def handle_virtual_keyboard(self,e):
        if e.type in (0x600,0x650):
            axis=int(e.axis.axis); value=int(e.axis.value)
            current=-1 if value < -16000 else (1 if value > 16000 else 0)
            previous=self.axis_state[axis] if axis<2 else 0
            if axis<2: self.axis_state[axis]=current
            if current and current!=previous:
                self.virtual_keyboard_index=(self.virtual_keyboard_index+(current if axis==0 else current*10))%len(self.virtual_keyboard)
            return True
        if e.type==0x602:
            value=int(e.hat.value)
            if value&0x08: self.virtual_keyboard_index=(self.virtual_keyboard_index-1)%len(self.virtual_keyboard)
            elif value&0x02: self.virtual_keyboard_index=(self.virtual_keyboard_index+1)%len(self.virtual_keyboard)
            elif value&0x01: self.virtual_keyboard_index=(self.virtual_keyboard_index-10)%len(self.virtual_keyboard)
            elif value&0x04: self.virtual_keyboard_index=(self.virtual_keyboard_index+10)%len(self.virtual_keyboard)
            return True
        if e.type==0x300:
            key=e.key.keysym.sym
            if key==1073741904: self.virtual_keyboard_index=(self.virtual_keyboard_index-1)%len(self.virtual_keyboard)
            elif key==1073741903: self.virtual_keyboard_index=(self.virtual_keyboard_index+1)%len(self.virtual_keyboard)
            elif key==1073741906: self.virtual_keyboard_index=(self.virtual_keyboard_index-10)%len(self.virtual_keyboard)
            elif key==1073741905: self.virtual_keyboard_index=(self.virtual_keyboard_index+10)%len(self.virtual_keyboard)
            elif key in (13,10,32): self.virtual_key_select()
            elif key in (27,98): self.back()
            elif key==8: self.virtual_input=self.virtual_input[:-1]
            return True
        if e.type in (0x603,0x651):
            button=int(e.button.button)
            if button==1: self.virtual_key_select()
            elif button==0: self.back()
            elif button in (13,9): self.virtual_keyboard_lower=not self.virtual_keyboard_lower; self.virtual_keyboard_symbols=False
            elif button in (14,10): self.virtual_keyboard_symbols=not self.virtual_keyboard_symbols
            elif button==11: self.virtual_keyboard_index=(self.virtual_keyboard_index-1)%len(self.virtual_keyboard)
            elif button==12: self.virtual_keyboard_index=(self.virtual_keyboard_index+1)%len(self.virtual_keyboard)
            return True
        return True

    def handle(self,e):
        if int(e.type)==0x100:
            return False
        if not hasattr(self,"start_select"):
            self.start_select=StartSelectChord(start_button=6,select_button=4)
        if self._dedupe_sdl_input(e):
            return True
        chord_result=self._handle_start_select(e)
        if chord_result is not None:
            return chord_result
        if self.stage=="login":
            return self.handle_login_event(e)
        if self.modal and self.modal.get("type")=="keyboard":
            return self.handle_virtual_keyboard(e)
        if self.stage=="wifi":
            if e.type in (0x600,0x650):
                axis=int(e.axis.axis); value=int(e.axis.value); current=-1 if value < -16000 else (1 if value > 16000 else 0); previous=self.axis_state[axis] if axis<2 else 0
                if axis<2: self.axis_state[axis]=current
                if current and current!=previous and self.net_mode=="menu": self.net_choice=(self.net_choice+current)%3
                return True
            if e.type==0x602 and self.net_mode=="menu":
                value=int(e.hat.value)
                if value&0x01: self.net_choice=(self.net_choice-1)%3
                elif value&0x04: self.net_choice=(self.net_choice+1)%3
                return True
            if e.type in (0x651,0x603):
                b=int(e.button.button)
                if self.net_mode=="dongle" and self.net_ssids and b in (11,12): self.net_selected=(self.net_selected+(-1 if b==11 else 1))%len(self.net_ssids)
                elif b==1: self.choose_network_option()
                elif b==0:
                    if self.net_mode!="menu": self.net_mode="menu"; self.net_error=""; self.net_ssids=[]
                    else: return False
                elif b==11: self.net_choice=(self.net_choice-1)%3
                elif b==12: self.net_choice=(self.net_choice+1)%3
                return True
            if e.type==0x300:
                key=e.key.keysym.sym
                if key==1073741906: self.net_choice=(self.net_choice-1)%3
                elif key==1073741905: self.net_choice=(self.net_choice+1)%3
                elif key in (13,10,32): self.choose_network_option()
                elif key in (27,98):
                    if self.net_mode!="menu": self.net_mode="menu"
                    else: return False
                return True
            return True
        if e.type==0x100:
            return False
        if e.type==0x303 and self.modal and self.modal.get("type")=="search":
            self.search+=bytes(e.text.text).split(b"\0",1)[0].decode("utf-8","replace")
            return True
        if e.type in (0x600,0x650):
            axis=int(e.axis.axis)
            if axis<2:
                value=int(e.axis.value)
                current=-1 if value < -16000 else (1 if value > 16000 else 0)
                previous=self.axis_state[axis]
                self.axis_state[axis]=current
                if current and current!=previous and not self.modal:
                    if axis==1:
                        self.move(current)
                    elif self.nav_focus and self.page in NAV_PAGES:
                        idx=NAV_PAGES.index(self.page)
                        self.set_page(NAV_PAGES[(idx+current)%len(NAV_PAGES)]); self.nav_focus=True
                    elif self.page=="home": self.selected=0 if self.selected<0 else (self.selected+current)%3
            return True
        if e.type==0x602:
            value=int(e.hat.value)
            if not self.modal:
                if value & 0x01: self.move(-1)
                elif value & 0x04: self.move(1)
                elif value & 0x08:
                    if self.nav_focus and self.page in NAV_PAGES:
                        idx=NAV_PAGES.index(self.page); self.set_page(NAV_PAGES[(idx-1)%3]); self.nav_focus=True
                    elif self.page=="home": self.selected=0 if self.selected<0 else (self.selected-1)%3
                elif value & 0x02:
                    if self.nav_focus and self.page in NAV_PAGES:
                        idx=NAV_PAGES.index(self.page); self.set_page(NAV_PAGES[(idx+1)%3]); self.nav_focus=True
                    elif self.page=="home": self.selected=0 if self.selected<0 else (self.selected+1)%3
            return True
        if e.type==0x300:
            k=e.key.keysym.sym
            if k==1073741906:
                if self.page!="home" and self.selected in (0,1,2): self.nav_focus=True
                else: self.move(-1)
            elif k==1073741905:
                if self.nav_focus: self.nav_focus=False
                else: self.move(1)
            elif k==1073741904 and not self.modal:
                if self.nav_focus:
                    idx=NAV_PAGES.index(self.page) if self.page in NAV_PAGES else 0
                    self.set_page(NAV_PAGES[(idx-1)%3]); self.nav_focus=True
                elif self.page=="home": self.selected=0 if self.selected<0 else (self.selected-1)%3
            elif k==1073741903 and not self.modal:
                if self.nav_focus:
                    idx=NAV_PAGES.index(self.page) if self.page in NAV_PAGES else 0
                    self.set_page(NAV_PAGES[(idx+1)%3]); self.nav_focus=True
                elif self.page=="home": self.selected=0 if self.selected<0 else (self.selected+1)%3
            elif k in (13,10,32):
                if self.modal and self.modal.get("type")=="account": self.modal=None
                else: self.activate()
                if getattr(self,"launch_command",None): return False
            elif k in (27,98):
                return self.back()
            elif k==120 and self.modal and self.modal.get("type")=="account":
                self.logout()
            elif k==120 and not self.modal:
                self.open_search()
            elif k==121 and not self.modal:
                self.modal={"type":"account"}
            elif k==8 and self.modal and self.modal.get("type")=="search":
                self.search=self.search[:-1]
            elif k==113:
                return False
            return True
        if e.type in (0x603,0x651):
            b=int(e.button.button)
            if b==1:
                if self.modal and self.modal.get("type")=="account": self.modal=None
                else: self.activate()
                if getattr(self,"launch_command",None): return False
            elif b==0:
                return self.back()
            elif b==11:
                self.move(-1)
            elif b==12:
                self.move(1)
            elif b==2 and self.modal and self.modal.get("type")=="friends":
                idx=int(self.modal.get("index",0)); incoming=list(getattr(self,"incoming_requests",[]))
                friends=list(self.friends); outgoing=list(getattr(self,"outgoing_requests",[]))
                if idx<len(incoming): self.social_request("friend_decline",incoming[idx].get("username",""))
                elif idx>=len(incoming)+len(friends) and idx<len(incoming)+len(friends)+len(outgoing):
                    self.social_request("friend_cancel",outgoing[idx-len(incoming)-len(friends)].get("username",""))
            elif b==2 and self.modal and self.modal.get("type")=="chat":
                user=str((self.auth_user or {}).get("username","")).lower()
                target=next((x for x in reversed(self.chat_messages) if str(x.get("sender","")).lower()!=user),None)
                if target: self.social_request("report_message","",int(target.get("id",0)))
                else: self.chat_status="No received message to report."
            elif b==3 and self.modal and self.modal.get("type")=="chat":
                self.social_request("block_friend",self.chat_friend)
            elif b in (13,9) and not self.modal:
                if self.page=="home": self.selected=0 if self.selected<0 else (self.selected-1)%3
                else: self.set_page(NAV_PAGES[(NAV_PAGES.index(self.page)-1)%3] if self.page in NAV_PAGES else "streaming")
            elif b in (14,10) and not self.modal:
                if self.page=="home": self.selected=0 if self.selected<0 else (self.selected+1)%3
                else: self.set_page(NAV_PAGES[(NAV_PAGES.index(self.page)+1)%3] if self.page in NAV_PAGES else "roms")
            elif b==2 and self.modal and self.modal.get("type")=="account":
                self.logout()
            elif b==2 and not self.modal:
                self.open_search()
            elif b==3 and not self.modal:
                self.modal={"type":"account"}
            elif b in (5,6):
                self.open_system_menu()
            return True
        return True

    def run(self):
        self.start_network_check()
        try:
            running=True
            while running:
                e=Event()
                while self.g.s.SDL_PollEvent(ctypes.byref(e)):
                    running=self.handle(e)
                    if not running:
                        break
                if not running:
                    break
                self.poll(); self.poll_chat_timer(); self.draw(); self.draw_modal()
                self.g.s.SDL_RenderPresent(self.g.renderer); self.g.s.SDL_Delay(16)
        finally:
            try:
                self.g.s.SDL_StopTextInput()
            except Exception:
                pass
            try:
                self.start_select.reset()
            except Exception:
                pass
            self.g.close()
        return self.launch_command


def main():
    if "--self-test" in sys.argv:
        required=[
            UI/"manifest.json",UI/MANIFEST.get("account_image","account.png"),
            APP/"assets"/"darkz-mark.png",
            APP/"assets"/"fonts"/"barlow-condensed-900.ttf",
            APP/"assets"/"fonts"/"manrope-400.ttf",
            APP/"assets"/"fonts"/"manrope-800.ttf",
        ]
        for asset in required:
            if not asset.is_file(): raise SystemExit("Missing asset: "+str(asset))
        missing=[]
        for page in PAGES:
            info=MANIFEST.get("pages",{}).get(page)
            if not info or not info.get("tiles"): raise SystemExit("Missing page/tiles: "+page)
            if not (UI/(page+"-header.jpg")).is_file(): missing.append(page+"-header.jpg")
            for name in info["tiles"]:
                if not (UI/name).is_file(): missing.append(name)
            for hotspot in info.get("hotspots",[]):
                if not all(k in hotspot for k in ("x","y","w","h")):
                    raise SystemExit("Invalid hotspot geometry: "+page)
        if missing: raise SystemExit("Missing screenshots: "+", ".join(missing[:12]))
        print("DARKZ SDL SELF-TEST: PASS")
        print("Resolution:",MANIFEST.get("width"),"x",MANIFEST.get("height"))
        print("Pages:",", ".join(PAGES))
        print("Tiles:",sum(len(MANIFEST["pages"][p]["tiles"]) for p in PAGES))
        print("Hotspots:",sum(len(MANIFEST["pages"][p].get("hotspots",[])) for p in PAGES))
        print("Fonts, logo, account image and screenshot assets: OK")
        return
    try:
        while True:
            store=Store()
            command=store.run()
            if not command: break
            log("launching installed game: "+repr(command))
            try:
                subprocess.Popen(command,cwd=str(Path(command[-1]).resolve().parent),shell=False,close_fds=True).wait()
            except Exception as exc:
                log("game launch failed: "+repr(exc))
                continue
    except Exception as e:
        log("SDL frontend failed: "+repr(e)+"\n"+traceback.format_exc())
        raise

if __name__=="__main__":
    main()


