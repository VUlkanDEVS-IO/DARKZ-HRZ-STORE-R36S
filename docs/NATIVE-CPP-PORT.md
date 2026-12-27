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

As páginas principais reutilizam `ui/{home,roms,retro,streaming}-header.jpg` e os tiles capturados do site, com viewport lógico 640×480. A grade ROM é navegada em três colunas e a área PORTS em duas colunas.

## ROM downloads e destino

- `DARKZ_ROMS_ROOT` pode sobrescrever a raiz. Caso contrário, são testadas `/roms`, `/roms2` e `/storage/roms`.
- Padrão automático: GBA → `/roms/gba`; PS1 → `/roms/psx` (sempre dentro da raiz detectada).
- Alternativas: raiz ROMS, subpasta existente, criar subpasta ou cancelar.
- Não escreve se a partição ROMS não for detectada. Valida espaço livre, nome de arquivo, tamanho e SHA-1/MD5 quando fornecido; baixa em temporário e atualiza `gamelist.xml` após validação.

O input SDL normaliza GameController, joystick genérico, D-pad, analógico e teclado físico. A navegação direcional tem atraso inicial e repetição; eventos de texto são tratados por SDL_TEXTINPUT. O teclado virtual tem camadas de letras, shift, símbolos e acentos; DEL apaga codepoint UTF-8, CLEAR limpa, SPACE insere espaço, DONE/CANCEL fecha.

## USB Wi-Fi

O script usa `ip`, `iw`, `wpa_cli` e `wpa_passphrase` quando disponíveis. Status/scan não precisam expor senha. Connect requer root e grava configuração no arquivo wpa_supplicant com modo restrito; a senha é fornecida por stdin, não por argumento de processo. A compatibilidade depende do chipset do adaptador e do driver/kernel ArkOS.

## PowerShell

Execute `native/powershell/Setup-DARKZ-HRZ-STORE.ps1`. O menu mostra status de cada etapa e diferencia ações automatizadas de validações manuais. Build desktop não gera automaticamente um binário aarch64: use o R36S ou toolchain+sysroot da mesma base do sistema.

## Build ARM64

A CI mantém uma validação desktop x86_64 e uma tarefa separada `arm64-r36s` em Debian Buster/aarch64 para produzir o ZIP de instalação com baseline glibc 2.28. A saída é um artefato GitHub Actions. A validação em QEMU não substitui teste físico em RK3326/ArkOS.

## Limites da BUILD 002

É uma base executável em evolução, não substitui Build 008 ainda. A paridade completa ainda exige moderação, gestão de membros/saída de grupos, edição de avatares e preferências avançadas, instalador de pacotes de ports (quando o site publicar ZIPs), sincronização avançada de biblioteca e QA em hardware real. A CI atual compila/testa a versão desktop Linux x86_64; o binário ARM64 precisa de toolchain/sysroot compatível com a imagem ArkOS. Os cards de roadmap/comunidade permanecem identificados dessa forma.


## BUILD 002 — social, ROMs e instalação

O menu social inclui aceitar/recusar pedidos recebidos, cancelar pedidos enviados, abrir conversa, remover amigo e bloquear com confirmação; no chat privado, é possível denunciar a última mensagem recebida. Em grupos, o cliente consulta membros e permite sair com confirmação, respeitando a transferência de propriedade implementada pelo Worker. A lista de PORTS aplica uma política de exclusão para Cuphead, God of War Collection(s), Granny, NFAU2/NFSU2 e Quake (incluindo variantes como Quake II); o teste `port-policy-smoke` verifica essa regra. O ZIP contém `INSTALL TO PORTS.sh`, que substitui apenas `/roms/ports/darkz-hrz-store` e o launcher `DARKZ HRZ STORE.sh`, sem backups e sem remover outras pastas de ports.


## Build 003 — interface e navegação

- Shell SDL2 com cabeçalho e menu lateral persistente, alinhado à paleta carvão/vermelho do portal web.
- Tela de login e sua paleta original preservadas.
- Conteúdo do portal escalado para a área à direita do menu lateral; foco em ROMs/Ports acompanha a rolagem vertical.
- Mapeamento X/Y corrigido; o mapeamento físico A/B permanece inalterado. As dicas visuais seguem A confirma / B volta.
- Atalho Start + Select encerra o port.
