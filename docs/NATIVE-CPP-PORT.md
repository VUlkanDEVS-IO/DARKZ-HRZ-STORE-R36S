# DARKZ HRZ STORE — trilha C++/SDL2

O port nativo usa a abstração das 14 áreas do portal (HOME, PORTS, ROMS, STREAMING, STORE, SEARCH, LIBRARY, DOWNLOADS, CHAT, FRIENDS, ACHIEVEMENTS, SETTINGS, ABOUT e DEVICE CENTER), além de REDE/USB WI-FI e ASSISTENTE DE INSTALAÇÃO como ferramentas do dispositivo.

## Contratos existentes reaproveitados

- DARK LOGIN: `POST /api/auth/register`, `POST /api/auth/login`, `GET /api/auth/me`, `POST /api/auth/logout`.
- Perfil: `GET /api/profile`, `POST /api/profile/event`.
- Social: `GET /api/friends`, `POST /api/friends/request`, `POST /api/friends/respond`.
- Chat privado 1:1: `GET/POST /api/chat/messages`.
- Grupos: `GET/POST /api/groups`, `GET/POST /api/groups/{id}/messages`.
- ROMs: `GET /api/roms/catalog`, com URL de download publicada pelo próprio Worker.

Todos os requests autenticados usam Bearer token. O token é salvo localmente com modo 0600; a senha não é persistida. O servidor valida amizade aceita, limites de chat e direitos de conta. A interface nativa permite listar/criar grupos e enviar/ler mensagens; gestão de membros, saída do grupo e moderação ainda não estão portadas.

## Navegação e teclado

O input SDL normaliza GameController, joystick genérico, D-pad, analógico e teclado físico. A navegação direcional tem atraso inicial e repetição; eventos de texto são tratados por SDL_TEXTINPUT. O teclado virtual tem camadas de letras, shift, símbolos e acentos; DEL apaga codepoint UTF-8, CLEAR limpa, SPACE insere espaço, DONE/CANCEL fecha.

## USB Wi-Fi

O script usa `ip`, `iw`, `wpa_cli` e `wpa_passphrase` quando disponíveis. Status/scan não precisam expor senha. Connect requer root e grava configuração no arquivo wpa_supplicant com modo restrito; a senha é fornecida por stdin, não por argumento de processo. A compatibilidade depende do chipset do adaptador e do driver/kernel ArkOS.

## PowerShell

Execute `native/powershell/Setup-DARKZ-HRZ-STORE.ps1`. O menu mostra status de cada etapa e diferencia ações automatizadas de validações manuais. Build desktop não gera automaticamente um binário aarch64: use o R36S ou toolchain+sysroot da mesma base do sistema.

## Limites da BUILD 001

É uma base executável em evolução, não substitui Build 008 ainda. A paridade completa ainda exige moderação, gestão de membros/saída de grupos, edição de avatares e preferências avançadas, instalador de pacotes de ports (quando o site publicar ZIPs), sincronização avançada de biblioteca e QA em hardware real. A CI atual compila/testa a versão desktop Linux x86_64; o binário ARM64 precisa de toolchain/sysroot compatível com a imagem ArkOS. Os cards de roadmap/comunidade permanecem identificados dessa forma.
