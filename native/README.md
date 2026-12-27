# DARKZ HRZ STORE — native C++17 / SDL2

Trilha separada de port nativo para R36S / ArkOS (RK3326 ARM64, 640×480). O portal GitHub Pages, o Worker Cloudflare e o runtime Python/SDL2 Build 008 permanecem intactos e servem como fallback.

## Arquitetura

- `src/app.cpp`: navegação de telas, renderização, estado da aplicação, modais e ações.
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

Compile no próprio R36S ou com toolchain + sysroot correspondente à imagem ArkOS. Não substitua bibliotecas SDL do sistema por cópias compiladas para desktop.

## Pacote e instalação

```sh
bash native/scripts/package.sh
```

O ZIP contém `DARKZ HRZ STORE.sh` e `darkz-hrz-store/` com binário, assets, fontes, catálogos e script de Wi-Fi. Extraia em `/roms/ports`; faça backup do diretório anterior antes de substituir arquivos. O script `install-r36s.sh` é opcional e preserva uma cópia anterior.

## Backend e segurança

Worker: `https://darkz-hrz-store-auth.enzolas140.workers.dev`. O port usa DARK LOGIN register/login/me/logout, profile/event, friends/request/respond, chat/messages e roms/catalog. Todos os requests autenticados usam Bearer token. Não grava senha local; o token da sessão é salvo em `~/.config/darkz-hrz-store-cpp/session.json` com permissão 0600.

O catálogo do portal inclui itens demonstrativos e estados de roadmap. Eles aparecem identificados como catálogo/roadmap; só ROMs com URL real do Worker são baixáveis nesta etapa. O índice de ports do site não publica ZIPs para a maioria dos itens, portanto o app não inventa links de download nem simula instalações.

## USB Wi-Fi

`scripts/usb-wifi.sh status`, `scan` e `connect`. Conectar requer root, wpa_supplicant/wpa_cli/wpa_passphrase e um driver compatível com o chipset do adaptador. A senha é lida por stdin, não por argumento de processo. O app chama sudo não interativo; configure sudoers de forma consciente ou faça a conexão manual pelo sistema ArkOS.

## Estado do port

Build 001 compila em Linux desktop e inclui menu/telas das áreas do portal, grade 2×3 navegável, DARK LOGIN, teclado virtual, edição básica de perfil, amigos/solicitações, chat privado 1:1, listagem/criação/mensagens de grupos, catálogo ROM e download real do Worker, favoritos/coleção local, rede USB Wi-Fi e guia PowerShell. Ainda não substitui Build 008: moderação, gestão de membros/saída de grupos, avatar/QR/device pairing, sincronização avançada da biblioteca, instalador de pacotes de ports e validação física no R36S permanecem pendentes. A CI valida o binário x86_64 desktop e não gera um executável ARM64.
