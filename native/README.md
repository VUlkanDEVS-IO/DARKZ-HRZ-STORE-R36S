# DARKZ HRZ STORE — native C++17 / SDL2

Trilha separada de port nativo para R36S / ArkOS (RK3326 ARM64, 640×480). O portal GitHub Pages, o Worker Cloudflare e o runtime Python/SDL2 Build 008 permanecem intactos e servem como fallback. As páginas HOME, ROMS, PORTS/RETRO e STREAMING reutilizam os cabeçalhos, imagens de fundo e fontes capturados do layout original em `src/darkz-hrz-store/ui` e `src/darkz-hrz-store/assets`.

## Arquitetura

- `src/app.cpp`: navegação de telas, renderização, estado da aplicação, modais e ações; carregamento das páginas capturadas a 640×480 e fluxo de download com seletor de destino.
- `src/input.cpp`: SDL_GameController, SDL_Joystick, D-pad, analógico, eventos de borda e repetição.
- `src/keyboard.cpp`: teclado virtual com letras, maiúsculas, símbolos, acentos, cursor UTF-8, apagar, limpar, espaço e concluir.
- `src/api.cpp`: HTTPS com validação TLS, Bearer token, JSON e download com redirecionamentos HTTP.
- `include/darkz/json.hpp`: parser JSON pequeno, sem dependência externa.
- `scripts/usb-wifi.sh`: status, scan e conexão via wpa_supplicant.
- `powershell/Setup-DARKZ-HRZ-STORE.ps1`: assistente interativo de preparação/build/empacotamento.
- `data/`: catálogo local do portal e catálogo de ports; ROMs são consultadas ao Worker.

## Build Linux / ArkOS

Instale CMake, pkg-config, compilador C++17, SDL2, SDL2_image, SDL2_ttf e libcurl-dev.

```sh
cmake -S native -B native/build -DCMAKE_BUILD_TYPE=Release
cmake --build native/build -j2
ctest --test-dir native/build --output-on-failure
```

Compile no próprio R36S ou use a CI ARM64 em Debian Buster (glibc 2.28) para uma base antiga compatível com sistemas ArkOS. A CI cria artefato ARM64 separado do binário desktop x86_64. Não substitua bibliotecas SDL do sistema por cópias compiladas para desktop.

## ROMs: destino e segurança

Ao confirmar o download, o usuário escolhe o destino. A opção automática usa `/roms/gba` para GBA e `/roms/psx` para PS1. Também é possível escolher a raiz ROMS, uma subpasta existente, criar uma nova subpasta ou cancelar. O runtime procura a partição na ordem `DARKZ_ROMS_ROOT`, `/roms`, `/roms2`, `/storage/roms`; se não detectar uma partição, bloqueia a gravação em vez de gravar acidentalmente no sistema interno. Antes do download verifica espaço livre, baixa para `.darkz-part`, valida tamanho e SHA-1 (ou MD5) quando o Worker informa esses dados, e só então renomeia para o nome final. Um arquivo existente só é substituído após a nova cópia passar pela validação. O app atualiza `gamelist.xml` no destino.

## Pacote e instalação

```sh
bash native/scripts/package.sh
```

O ZIP ARM64 contém `DARKZ HRZ STORE.sh` e `darkz-hrz-store/` com binário ARM64, assets/fontes originais, imagens UI capturadas, catálogos e script de Wi-Fi. O empacotador recusa binários que não sejam aarch64. Extraia o ZIP e execute `INSTALL TO PORTS.sh` para substituir apenas `/roms/ports/darkz-hrz-store` e `DARKZ HRZ STORE.sh`; o instalador não cria backups e não remove outros ports.

## Backend e segurança

Worker: `https://darkz-hrz-store-auth.enzolas140.workers.dev`. O port usa DARK LOGIN register/login/me/logout, profile/event, friends/request/respond, chat/messages e roms/catalog. Todos os requests autenticados usam Bearer token. Não grava senha local; o token da sessão é salvo em `~/.config/darkz-hrz-store-cpp/session.json` com permissão 0600.

O catálogo do portal inclui itens demonstrativos e estados de roadmap. Eles aparecem identificados como catálogo/roadmap; só ROMs com URL real do Worker são baixáveis nesta etapa. O índice de ports do site não publica ZIPs para a maioria dos itens, portanto o app não inventa links de download nem simula instalações.

## USB Wi-Fi

`scripts/usb-wifi.sh status`, `scan` e `connect`. Conectar requer root, wpa_supplicant/wpa_cli/wpa_passphrase e um driver compatível com o chipset do adaptador. A senha é lida por stdin, não por argumento de processo. O app chama sudo não interativo; configure sudoers de forma consciente ou faça a conexão manual pelo sistema ArkOS.

## Estado do port

Build 002 inclui menu com hotspots capturados do portal, DARK LOGIN, teclado virtual, perfil básico, amigos/solicitações com aceitar/recusar/cancelar, remoção e bloqueio de amigos, denúncia de mensagem privada, grupos com lista de membros e saída, catálogo ROM do Worker, downloads assíncronos com seleção de pasta, checksum e `gamelist.xml`, favoritos/coleção local, rede USB Wi-Fi e instalador sem backups. A lista de ports filtra Cuphead, God of War Collection(s), Granny, NFAU2/NFSU2 e Quake. Ainda faltam avatar/QR/device pairing, sincronização avançada da biblioteca, instalador de pacotes de ports e validação física no R36S.
