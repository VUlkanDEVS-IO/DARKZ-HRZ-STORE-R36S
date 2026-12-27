#!/bin/sh
set -eu
ACTION="${1:-status}"
find_iface() {
  IFACE=""
  if command -v iw >/dev/null 2>&1; then IFACE="$(iw dev 2>/dev/null | awk '$1=="Interface"{print $2;exit}' || true)"; fi
  if [ -z "$IFACE" ] && command -v ip >/dev/null 2>&1; then IFACE="$(ip -o link 2>/dev/null | awk -F': ' '$2 ~ /^wlan|^wl/{print $2;exit}' || true)"; fi
  [ -n "$IFACE" ] || IFACE=wlan0
}
find_iface
case "$ACTION" in
 status)
   echo "INTERFACE: $IFACE"
   if command -v ip >/dev/null 2>&1 && ip link show "$IFACE" >/dev/null 2>&1; then echo "DISPOSITIVO: detectado"; else echo "DISPOSITIVO: não detectado; confira adaptador, chipset e driver."; exit 3; fi
   ip -brief address show "$IFACE" 2>/dev/null || true
   if command -v iw >/dev/null 2>&1; then iw dev "$IFACE" link 2>/dev/null || true; fi
   if command -v wpa_cli >/dev/null 2>&1; then wpa_cli -i "$IFACE" status 2>/dev/null | grep -E '^(wpa_state|ssid|ip_address)=' || true; fi
   ;;
 scan)
   command -v ip >/dev/null 2>&1 || { echo "ERRO: comando ip ausente."; exit 4; }
   ip link set "$IFACE" up 2>/dev/null || true
   if command -v nmcli >/dev/null 2>&1; then nmcli -t -f SSID,SIGNAL,SECURITY dev wifi list ifname "$IFACE" 2>/dev/null || true
   elif command -v wpa_cli >/dev/null 2>&1; then wpa_cli -i "$IFACE" scan >/dev/null 2>&1 || true; sleep 2; wpa_cli -i "$IFACE" scan_results 2>/dev/null | tail -n +3 || true
   elif command -v iw >/dev/null 2>&1; then iw dev "$IFACE" scan 2>/dev/null | awk -F: '/SSID:/{sub(/^[ \t]+/,"",$2);print $2}' | sort -u || true
   else echo "ERRO: instale iw, wpa_cli ou NetworkManager."; exit 4
   fi
   ;;
 connect)
   [ "$(id -u)" -eq 0 ] || { echo "ERRO: requer root; use sudo."; exit 5; }
   IFS= read -r SSID || true
   IFS= read -r PASS || true
   [ -n "$SSID" ] || { echo "ERRO: SSID vazio."; exit 6; }
   [ "${#SSID}" -le 32 ] || { echo "ERRO: SSID excede 32 caracteres."; exit 6; }
   [ "${#PASS}" -ge 8 ] || { echo "ERRO: senha WPA deve ter pelo menos 8 caracteres."; exit 6; }
   command -v wpa_passphrase >/dev/null 2>&1 || { echo "ERRO: wpa_passphrase ausente."; exit 7; }
   command -v wpa_cli >/dev/null 2>&1 || { echo "ERRO: wpa_cli ausente."; exit 7; }
   if [ -f /etc/wpa_supplicant/wpa_supplicant.conf ]; then CONF=/etc/wpa_supplicant/wpa_supplicant.conf; else CONF=/etc/wpa_supplicant.conf; fi
   [ -f "$CONF" ] || { mkdir -p "$(dirname "$CONF")"; : > "$CONF"; }
   TMP="$(mktemp)"
   chmod 600 "$TMP"
   trap 'rm -f "$TMP"' EXIT HUP INT TERM
   cat "$CONF" > "$TMP"
   printf '\n' >> "$TMP"
   printf '%s\n' "$PASS" | wpa_passphrase "$SSID" 2>/dev/null | sed '/^[[:space:]]*#psk=/d' >> "$TMP"
   unset PASS
   chmod 600 "$TMP"
   cp "$TMP" "$CONF.new"
   chmod 600 "$CONF.new"
   mv "$CONF.new" "$CONF"
   wpa_cli -i "$IFACE" reconfigure >/dev/null 2>&1 || true
   echo "CONFIGURAÇÃO SALVA. Aguarde conexão e execute status para verificar."
   ;;
 *)
   echo "Uso: $0 status | scan | connect (SSID e senha por stdin)"
   exit 1
   ;;
esac
