#!/bin/sh
# DARKZ HRZ STORE / Build 005 - network probe for the native SDL connection guide
set -u
if [ "$1" = "--probe" ]; then
 USB_IFACE="$(ip -o link show 2>/dev/null | awk -F': ' '$2 ~ /^(usb[0-9]+|enx[[:alnum:]]+|eth[0-9]+|enp[[:alnum:]._-]+)$/ {print $2; exit}')"
 USB_ADDR=""
 if [ -n "$USB_IFACE" ]; then USB_ADDR="$(ip -4 -o addr show dev "$USB_IFACE" 2>/dev/null | awk '{print $4; exit}')"; fi
 WIFI_IFACE=""; WIFI_SSID=""
 if command -v iw >/dev/null 2>&1; then WIFI_IFACE="$(iw dev 2>/dev/null | awk '$1=="Interface" {print $2; exit}')"; fi
 if [ -n "$WIFI_IFACE" ] && command -v iw >/dev/null 2>&1; then WIFI_SSID="$(iw dev "$WIFI_IFACE" link 2>/dev/null | awk -F': ' '/SSID:/ {print $2; exit}')"; fi
 WIFI_IFACE="$(printf '%s' "$WIFI_IFACE" | tr -cd 'A-Za-z0-9_.-')"; USB_IFACE="$(printf '%s' "$USB_IFACE" | tr -cd 'A-Za-z0-9_.-')"
 USB_ADDR="$(printf '%s' "$USB_ADDR" | tr -cd 'A-Za-z0-9_./-')"; WIFI_SSID="$(printf '%s' "$WIFI_SSID" | tr -cd 'A-Za-z0-9 _.-')"
 printf '{"usb_iface":"%s","usb_addr":"%s","wifi_iface":"%s","wifi_ssid":"%s"}\n' "$USB_IFACE" "$USB_ADDR" "$WIFI_IFACE" "$WIFI_SSID"
 exit 0
fi
HERE="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
[ -f "$HERE/config.sh" ] && . "$HERE/config.sh"
SERVER="$DARKZ_SERVER_URL"
DIALOG="$(command -v dialog 2>/dev/null || true)"
say(){ printf '%s\n' "$*"; }
has(){ command -v "$1" >/dev/null 2>&1; }
ui_msg(){
  if [ -n "$DIALOG" ]; then "$DIALOG" --title "DARKZ HRZ STORE / REDE" --msgbox "$1" 16 72; else say "$1"; printf "Pressione ENTER..."; IFS= read -r _ || true; fi
}
ui_menu(){
  prompt="$1"; shift
  if [ -n "$DIALOG" ]; then "$DIALOG" --stdout --title "DARKZ HRZ STORE / REDE" --menu "$prompt" 18 72 6 "$@"; else return 1; fi
}
server_ok(){
  has curl || return 1
  curl -fsS --connect-timeout 2 --max-time 4 "$SERVER/api/health" 2>/dev/null | grep -q '"ok":true'
}
server_internet(){
  has curl || return 1
  curl -fsS --connect-timeout 3 --max-time 7 "$SERVER/api/roms/network-status" 2>/dev/null | grep -q '"internet":true'
}
internet_direct(){
  if has curl; then curl -fsSI --connect-timeout 3 --max-time 6 https://archive.org/ >/dev/null 2>&1 && return 0; fi
  python3 - <<'PY' >/dev/null 2>&1
import urllib.request
r=urllib.request.urlopen("https://archive.org/",timeout=5)
r.close()
PY
}
usb_iface(){
  for p in /sys/class/net/*; do
    name="$(basename "$p")"
    case "$name" in usb[0-9]*|enx*|eth*|enp*) [ "$name" = "lo" ] || { echo "$name"; return 0; };; esac
  done
  return 1
}
try_usb(){
  iface="$(usb_iface || true)"
  if [ -z "$iface" ]; then
    say "Nenhuma interface USB/RNDIS encontrada."
    return 1
  fi
  ip link set "$iface" up >/dev/null 2>&1 || true
  if ! ip -4 addr show "$iface" 2>/dev/null | grep -q 'inet '; then
    if has dhclient; then dhclient -1 "$iface" >/dev/null 2>&1 || true
    elif has udhcpc; then udhcpc -i "$iface" -n -q -t 5 >/dev/null 2>&1 || true
    fi
  fi
  return 0
}
wifi_connect(){
  iface="$(iw dev 2>/dev/null | awk '$1=="Interface"{print $2;exit}')"
  [ -n "$iface" ] || { ui_msg "Nenhum adaptador Wi-Fi USB foi detectado. Conecte um dongle compatível com o driver do ArkOS."; return 1; }
  if has nmcli; then
    nmcli radio wifi on >/dev/null 2>&1 || true
    nmcli dev wifi rescan >/dev/null 2>&1 || true
    list="$(mktemp)"
    nmcli -f SSID,SIGNAL,SECURITY dev wifi list 2>/dev/null | head -22 > "$list"
    "$DIALOG" --title "REDES WI-FI" --textbox "$list" 18 72
    rm -f "$list"
    ssid="$("$DIALOG" --stdout --title "WI-FI USB" --inputbox "Nome exato da rede (SSID):" 9 62 2>/dev/null)" || return 1
    [ -n "$ssid" ] || return 1
    password="$("$DIALOG" --stdout --title "WI-FI USB" --passwordbox "Senha da rede:" 9 62 2>/dev/null)" || return 1
    nmcli dev wifi connect "$ssid" password "$password" ifname "$iface" >/dev/null 2>&1
    result=$?
    unset password
    return "$result"
  fi
  ui_msg "O ArkOS não encontrou nmcli. Conecte o Wi-Fi pelas configurações de rede do sistema."
  return 1
}
save_server(){
  new="$1"
  case "$new" in http://*|https://*) ;; *) new="http://$new:8767";; esac
  tmp="$HERE/config.sh.tmp"
  printf '#!/bin/sh\nDARKZ_SERVER_URL="%s"\nexport DARKZ_SERVER_URL\n' "$new" > "$tmp"
  mv "$tmp" "$HERE/config.sh"
  SERVER="$new"
  export DARKZ_SERVER_URL="$SERVER"
}
# If the PC is already reachable over USB, skip the first-run connection guide.
if server_ok; then
  if server_internet; then exit 0; fi
  ui_msg "CABO USB CONECTADO. O PC foi encontrado em:\n$SERVER\n\nA internet do PC não respondeu. Confira se o Windows está conectado ao Wi-Fi/Ethernet. Não é necessário ativar ICS: os downloads passam pelo PC."
  exit 0
fi
# If the R36S Wi-Fi already has internet, skip the guide.
if internet_direct; then exit 0; fi
ui_msg "PRIMEIRA CONEXÃO / USB-OTG\n\n1. Use um cabo USB-C DE DADOS (não apenas carga).\n2. Conecte a porta OTG do R36S ao PC.\n3. Aguarde o ArkOS detectar a rede USB/RNDIS.\n4. O PC deve estar conectado à internet.\n\nQuando o cabo e o servidor DARKZ estiverem acessíveis, esta etapa será ignorada nas próximas aberturas."
while :; do
  choice="$(ui_menu "Escolha como conectar:" 1 "Testar cabo USB-OTG novamente" 2 "Conectar dongle Wi-Fi USB" 3 "Alterar IP do servidor DARKZ" 4 "Abrir mesmo assim (offline)" 0 "Sair")" || exit 0
  case "$choice" in
    1)
      try_usb || true
      sleep 2
      if server_ok; then
        if server_internet; then exit 0; fi
        ui_msg "O PC respondeu pelo cabo USB, mas está sem acesso à internet. Verifique a conexão Wi-Fi/Ethernet do PC."
        exit 0
      fi
      ui_msg "Interface USB detectada, mas o servidor não respondeu. Confira se o DARKZ HRZ STORE está aberto no PC e o IP configurado em config.sh."
      ;;
    2)
      if wifi_connect && internet_direct; then exit 0; fi
      ui_msg "A conexão Wi-Fi não foi confirmada. Confira SSID, senha e compatibilidade do adaptador."
      ;;
    3)
      new="$("$DIALOG" --stdout --title "SERVIDOR DARKZ" --inputbox "IP ou URL do PC com DARKZ HRZ STORE:" 9 68 "$SERVER" 2>/dev/null)" || continue
      [ -n "$new" ] || continue
      save_server "$new"
      if server_ok; then exit 0; fi
      ui_msg "Ainda não foi possível alcançar o servidor: $SERVER"
      ;;
    4) exit 0 ;;
    0|"") exit 0 ;;
  esac
done
