# Cheats da Carreira: por onde continuar

`CUSA14209/` é uma **cópia** do save real do jogador, somente leitura. SHA-256 de `CAREERSAVE0/DATA`: `6c7f4374a332c746e3246599e2bf0ff4407d1fb910f18b410c0e30364697d708`.

## Regras
1. Nunca escreva em `CUSA14209/` daqui: copie `CAREERSAVE0` para `trabalho/CUSA14209/CAREERSAVE0` (com permissão de escrita) e trabalhe lá. A pasta precisa ter `CUSA14209` no caminho: a ferramenta lê dali o código do jogo.
2. Backup `.bak` antes de cada mudança, só modo Carreira offline.
3. O jogo recusa o save se os CRC não baterem: confira 8 de 8 antes de abrir.
4. Só devolva um save alterado ao jogador depois de abrir a Carreira com ele em um perfil de teste. Não envie o save a nenhum serviço externo.

## Pronto (`source/tools/ufc4_career_cheats.py`)
    python3 tools/ufc4_career_cheats.py trabalho/CUSA14209/CAREERSAVE0 --inspect
    python3 tools/ufc4_career_cheats.py trabalho/CUSA14209/CAREERSAVE0 --offline --set-evo 50000

- Lê e regrava `INDEX` e `DATA` com EA CRC-64/WE (polinômio `0x42f0e1eba9ea3693`, início e xor final `~0`).
- Pontos de Evolução (`FighterGrowthManager`, 14 bits) e dinheiro (`UserFighter`) no banco `fran_tk_active_data`,
  conferidos na tela do jogo com `tools/qa_career_cheats.py`. `AvailableRatingCash` e `Rating_*` são ignorados pelo jogo.
- Testes: `python3 -m unittest tests.test_career_cheats`.

## Falta: dinheiro
- A entrada `fran_tk_active_data` tem 24 bytes de cabeçalho (tamanho, data e hora, CRC-64) e um fluxo zlib em `0x20`. Aberto, tem 34.205.461 bytes, começa com `FrTk` e guarda 1.046 tabelas.
- Tabelas candidatas: `CareerFighter`, `FighterBookKeeping`, `TrainingCamp`, `CommonRoot`.
- O arquivo tem um nome exato `Cash` e textos `TXT_CASH_*` (`CONTRACT`, `MAINEVENT`, `ENDORSEMENT`). A anotação `CAREER_USER_FIGHTER_CASH = 7916` é uma pista ainda não confirmada.
- **O campo não foi identificado.** Caminho sugerido: anotar o dinheiro mostrado no jogo, gastar um valor conhecido, salvar e comparar as duas versões abertas do `FrTk`.
- Depois de achar: mudar o valor, comprimir de novo, corrigir tamanho e CRC da entrada e dos blocos, e conferir 8 de 8.
