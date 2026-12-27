# Arquitetura

## Vis?o geral
O frontend nativo ? composto por um runtime Python/SDL2, um controlador dedicado ao DARK LOGIN e m?dulos separados para cat?logo, configura??es, social e resolu??o de emuladores.

## M?dulos
- darkz_sdl.py ? inicializa??o SDL2, loop de eventos, desenho, telas, cat?logo e integra??o de m?dulos.
- darkz_login.py ? estado de login, foco, teclado virtual, edi??o e apresenta??o da autentica??o.
- darkz_store.py ? leitura do cat?logo, caminhos seguros, downloads e instala??o.
- darkz_settings.py ? persist?ncia de prefer?ncias e tradu??es.
- darkz_social.py ? chamadas do sistema de amigos e mensagens privadas.
- darkz_emulators.py ? resolu??o de comandos configurados pelo EmulationStation / ArkOS.
- darkz_controls.py ? tratamento do atalho global Start + Select.

## Plataforma
O alvo ? o R36S com RK3326/aarch64, ArkOS e painel 640?480. O launcher integra a aplica??o ? categoria Ports do EmulationStation.
