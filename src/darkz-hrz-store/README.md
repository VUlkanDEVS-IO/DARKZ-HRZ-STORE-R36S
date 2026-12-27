# DARKZ HRZ STORE — SDL2 / R36S — Build 008

## Instalação
Extraia o ZIP diretamente em /roms/ports, preservando a estrutura. O EmulationStation mostrará DARKZ HRZ STORE. Mantenha o backup da Build 007 até confirmar o novo login no hardware.

## Interface original da loja
As páginas HOME, ROMS, PORTS/RETRO e STREAMING continuam usando os mesmos recursos capturados em 640×480, sem alterar cores, posições, fontes, imagens ou hotspots. A reformulação se limita ao DARK LOGIN e ao mecanismo de entrada de texto.

## Nova arquitetura do DARK LOGIN
- darkz_login.py contém o estado de autenticação, foco, cursor, edição de texto, navegação do controle e renderização da tela.
- darkz_sdl.py continua responsável pelo SDL, rede, chamadas de autenticação, loja e demais telas. Ele encaminha os eventos SDL ao controlador de login.
- O teclado do login é integrado permanentemente ao painel direito. Ele não abre uma janela separada nem muda a geometria da tela ao entrar/sair do modo de digitação.
- Os índices do teclado de chat/Wi-Fi são independentes do DARK LOGIN.

## Navegação e foco
A tela tem dois painéis fixos: formulário à esquerda e teclado virtual à direita. O foco fica limitado aos controles existentes, sem circular automaticamente:
- Formulário: usuário → senha → mostrar/ocultar senha → modo da conta → entrar/criar conta.
- B no campo usuário/senha transfere o foco ao teclado; A retorna ao campo editado.
- No teclado, esquerda/direita percorrem as teclas da linha e cima/baixo mudam de linha. Na primeira linha, cima retorna ao campo ativo; abaixo da última linha, o foco vai para o modo da conta.
- O foco atual recebe contorno e preenchimento contrastantes. O cursor do texto usa a posição real dentro do valor, não uma posição estimada na tela.

## Teclado virtual e entrada de texto
- Layout alfanumérico com números, letras, backspace, shift, símbolos, espaço, limpar e concluir.
- R1 alterna letras/símbolos; L1 alterna maiúsculas/minúsculas. SHIFT volta ao padrão após inserir uma letra.
- DEL apaga somente o caractere anterior ao cursor; CLEAR limpa o campo; DONE devolve o foco ao campo ativo sem recriar a tela.
- O usuário aceita 3–20 caracteres ASCII alfanuméricos ou _. A senha aceita até 64 caracteres imprimíveis.
- A entrada externa usa apenas SDL_TEXTINPUT para inserir caracteres. SDL_KEYDOWN trata navegação e edição, nunca insere a mesma letra em paralelo.
- Eventos duplicados de controle são filtrados por borda de pressionamento/soltura; eventos de texto só são descartados quando repetem o mesmo timestamp SDL.

## Controles R36S
- D-pad / hat / analógico esquerdo: navegação.
- B físico: confirmar / selecionar.
- A físico: voltar.
- X: mostrar/ocultar senha.
- Y: alternar Entrar / Criar conta.
- L1: Shift; R1: símbolos.
- L2: foco no usuário; R2: foco na senha.
- Clique do analógico esquerdo/direito: atalho para usuário/senha.
- START sozinho no DARK LOGIN: confirma o controle focado ao soltar.
- SELECT sozinho no DARK LOGIN: alterna o campo usuário/senha.
- START + SELECT pressionados juntos: encerra o port globalmente, inclusive com teclado aberto, e fecha o SDL antes de retornar ao EmulationStation.
- START na loja continua abrindo o menu do sistema; FN continua abrindo o menu do sistema.

## Rede, conta e chat
O DARK LOGIN usa o serviço próprio da DARKZ HRZ STORE. Não há login Google ou Microsoft. A sessão continua sendo salva em ~/.config/darkz-hrz-store/account.json. As funções de loja, amigos, mensagens privadas e configurações permanecem no runtime existente.

## QA e limitações
Build 008 inclui 15 testes de foco, cursor, filtros, teclado, botões, ombro, triggers, D-pad, analógico e saída, além das regressões da loja e chat. A compilação e os testes automatizados não substituem a confirmação física dos botões e da legibilidade no painel LCD do R36S.
