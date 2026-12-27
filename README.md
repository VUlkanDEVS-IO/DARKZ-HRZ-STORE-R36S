<div align="center">

<img src="screenshots/darkz-mark.png" width="112" alt="DARKZ HRZ STORE">

# DARKZ HRZ STORE ? R36S Edition

**Sua biblioteca. Seus ports. Sua identidade DARK.**

Frontend nativo SDL2 para R36S / ArkOS, com DARK LOGIN, cat?logo de ROMs, biblioteca de ports e interface 640?480.

[![R36S](https://img.shields.io/badge/DEVICE-R36S-111827?style=for-the-badge)](#hardware-alvo)
[![ArkOS](https://img.shields.io/badge/OS-ArkOS-111827?style=for-the-badge)](#hardware-alvo)
[![SDL2](https://img.shields.io/badge/FRONTEND-SDL2-111827?style=for-the-badge)](#arquitetura)
[![Build](https://img.shields.io/badge/BUILD-008-c64f3d?style=for-the-badge)](https://github.com/VUlkanDEVS-IO/DARKZ-HRZ-STORE-R36S/releases/tag/r36s-build-008)

**[?? Abrir a vitrine](https://vulkandevs-io.github.io/DARKZ-HRZ-STORE-R36S/)** ?
**[?? Baixar Build 008](https://github.com/VUlkanDEVS-IO/DARKZ-HRZ-STORE-R36S/releases/tag/r36s-build-008)** ?
**[?? DARKZ HRZ STORE Web](https://github.com/VUlkanDEVS-IO/DARKZ-HRZ-STORE)**

</div>

---

## O projeto

DARKZ HRZ STORE ? uma plataforma de biblioteca e distribui??o de ports para o R36S. A edi??o nativa utiliza Python + SDL2 e foi dimensionada para o painel 640?480 do RK3326, integrando a interface ao fluxo de Ports do ArkOS ? n?o ? um sistema operacional separado.

A identidade da plataforma ? pr?pria: **DARK LOGIN**, contas DARK, perfil e progresso associados ? conta, al?m da estrutura social da loja. O objetivo ? reunir jogos, ports, experi?ncias locais e streaming numa interface ?nica.

## Galeria

> Estas s?o capturas existentes da interface p?blica/web do projeto, usadas para apresentar as ?reas e a dire??o visual. N?o s?o fotografias de um R36S ligado. As imagens de valida??o f?sica do LCD e dos bot?es ser?o adicionadas depois do pr?ximo teste com o port?til carregado.

| HOME ? entrada da biblioteca | ROMS ? cole??o |
|---|---|
| ![HOME](screenshots/home.png) | ![ROMS](screenshots/roms.png) |

| PORTS / RETRO ? cat?logo | STREAMING ? sess?es |
|---|---|
| ![PORTS](screenshots/ports.png) | ![STREAMING](screenshots/streaming.png) |

## Recursos

- **DARK LOGIN:** autentica??o pr?pria da plataforma, sem depender de login Google ou Microsoft.
- **Teclado virtual:** edi??o de usu?rio e senha, cursor no texto, camadas de letras/s?mbolos e Shift.
- **Biblioteca ROMS:** integra??o do cat?logo com os sistemas e arquivos dispon?veis.
- **PORTS / RETRO:** ?rea para explorar ports e conte?do da comunidade.
- **STREAMING:** ?rea dedicada ?s experi?ncias de jogo remoto.
- **Social:** estrutura de amigos e mensagens privadas integrada ao servi?o DARK LOGIN.
- **Configura??es:** idioma e prefer?ncias da interface.
- **Controles f?sicos:** navega??o por D-pad, anal?gico e bot?es do R36S.

## Hardware-alvo

| Item | Alvo |
|---|---|
| Dispositivo | R36S |
| SoC | Rockchip RK3326 |
| Arquitetura | ARM64 / aarch64 |
| Sistema | ArkOS / derivados compat?veis |
| Tela | 640 ? 480 |
| Interface | SDL2 |
| Runtime | Python 3 |

## Controles planejados para o layout do R36S

| Controle f?sico | A??o na tela de login |
|---|---|
| D-pad / anal?gico esquerdo | Navegar |
| B | Confirmar / selecionar |
| A | Voltar |
| X | Mostrar / ocultar senha |
| Y | Alternar Entrar / Criar conta |
| L1 | Shift / mai?sculas |
| R1 | Alternar s?mbolos |
| L2 / R2 | Foco em usu?rio / senha |
| Start | Confirmar |
| Start + Select | Sair do frontend |

O mapeamento passou por testes automatizados. A confirma??o f?sica de todos os bot?es no LCD do R36S continua pendente.

## Build 008

A Build 008 re?ne a corre??o do teclado, a reorganiza??o da HOME para usar as ?reas de sele??o do layout original e o tratamento correto do retorno do cat?logo.

**Valida??o automatizada registrada:**
- Autoteste SDL: aprovado em 640?480.
- Testes de login e controle: 18 aprovados.
- Testes de integra??o da loja/chat: 19 aprovados.
- Regress?es de cat?logo, assets, controles e onboarding: aprovadas.
- Compila??o Python dos m?dulos: aprovada.
- Pacote de instala??o: 33 arquivos, SHA-256 verificado.

**Valida??o f?sica:** o pacote foi implantado no R36S e o processo foi observado ativo na VT2. Como o port?til est? sem bateria neste momento, o teste visual do LCD e a confirma??o manual dos bot?es ainda n?o foram conclu?dos.

### Instala??o

1. Baixe DARKZ-HRZ-STORE-R36S-SDL-BUILD008.zip na p?gina de [Releases](https://github.com/VUlkanDEVS-IO/DARKZ-HRZ-STORE-R36S/releases/tag/r36s-build-008).
2. Extraia preservando a estrutura em /roms/ports.
3. Abra DARKZ HRZ STORE pelo EmulationStation / Ports.
4. Mantenha espa?o livre no cart?o e preserve backups antes de atualizar.

## Reposit?rios relacionados

- [DARKZ HRZ STORE ? interface web e portal](https://github.com/VUlkanDEVS-IO/DARKZ-HRZ-STORE)
- [DARKZ Porting Framework](https://github.com/VUlkanDEVS-IO/DARKZ-PORTING-FRAMEWORK)
- [ORBITA R36S Edition](https://github.com/VUlkanDEVS-IO/ORBITA-R36S-EDITION)

## Estrutura deste reposit?rio

- .github/workflows/ ? publica??o autom?tica do site.
- docs/ ? controles, arquitetura, testes e roadmap.
- screenshots/ ? capturas existentes da interface.
- src/ ? runtime SDL2 e launcher para ArkOS.
- releases/build-008/ ? informa??es e checksum do pacote.

## Cr?ditos e direitos

Projeto desenvolvido sob a identidade DARKZ HRZ STORE / VUlkanDEVS-IO. Nomes de jogos, marcas e artes de terceiros pertencem aos respectivos titulares; quando presentes nas capturas, s?o exibidos apenas para identificar visualmente ?reas da interface.

Este reposit?rio ? p?blico para consulta e acompanhamento do projeto. **A publica??o p?blica n?o concede, por si s?, licen?a de redistribui??o ou uso comercial do c?digo e dos assets.** Nenhuma licen?a aberta foi atribu?da nesta vers?o.

---

<div align="center">

**DARKZ HRZ STORE** ? R36S Edition ? Build 008

*Sua biblioteca. Seu progresso. Seu universo DARK.*

</div>
