# Build 008 ? DARKZ HRZ STORE / R36S

- Corre??o do padr?o de caixa do teclado: min?sculas por padr?o, mai?sculas com Shift.
- HOME usa os hotspots e a geometria do layout original, removendo pain?is vazios duplicados.
- Normaliza??o do retorno de load_catalog() antes da renderiza??o, evitando falha ao abrir ROMS.
- Erros do runtime s?o encaminhados ao log do aplicativo.
- Idioma padr?o do frontend definido como PT-BR.
- Testes: 18 de login/controle e 19 de integra??o aprovados.
- Autoteste SDL, compila??o Python e verifica??o do pacote aprovados.

O teste f?sico final do LCD e dos controles permanece pendente.
