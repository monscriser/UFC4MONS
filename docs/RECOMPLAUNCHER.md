# UFC4MONS no RecompLauncher

O RecompLauncher instala, atualiza e abre o jogo pelo arquivo [`recomplauncher.json`](../recomplauncher.json), que vai no topo do zip do Windows e na raiz do AppImage. Guia oficial: `docs/DEVELOPERS.md` de `elripalda/RecompLauncher`.

| Parte | Como funciona aqui |
|---|---|
| Cópia do jogador | pasta CUSA14209 ou CUSA14204, conferida por `eboot.bin` e pelo ID; só leitura |
| Preparo | `launcher.exe --prepare --game <pasta>`: linhas `progress`, `wrong-input game <motivo>`, marca `{data}/prepared.ok`. Repetido a cada versão: responde `Already built` |
| Jogar | `launcher.exe --play --game <pasta>`: direto no jogo, sem a janela do launcher |
| Ajustes | vídeo, efeitos, controles e jogo, nos mesmos arquivos do launcher (`ufc4mons_config.ini`, `ufc4.ini`) |
| Dados | tudo em `RECOMPLAUNCHER_DATA`; saves e troféus com cópia e nuvem |
| Conquistas | `src/runtime_recomplauncher.c`: eventos `trophy_01` a `trophy_25`. A lista está em [`packaging/recomplauncher/achievements.json`](../packaging/recomplauncher/achievements.json) |

Com `RECOMPLAUNCHER=1` o atualizador próprio fica desligado. Códigos de saída: 20 cópia não encontrada, 21 falha no preparo, 22 não abriu.

De fora de propósito: a platina (o RecompLauncher tem o "Mastered") e os troféus 26 e 27, que dependem dos servidores da EA e aqui vêm por equivalência. Save alterado no editor manda `casual`: as conquistas contam, mas não no ranking.

## Para publicar (só o dono do projeto)

1. Release com um arquivo por sistema: `UFC4MONS-Windows-x64.zip` e o AppImage com o nome `UFC4MONS-Linux-x64.AppImage`. `UFC4MONS-Linux.zip` é só do atualizador próprio: não vai junto.
2. Pedir a listagem em recomplauncher.com e, com o projeto reconhecido, enviar a lista de conquistas na área de desenvolvedor. Se o ID da página não for `ufc4mons`, trocá-lo em `runtime_recomplauncher.c` e na lista.

### O repositório precisa conter o código inteiro

O RecompLauncher só lista projeto com o código próprio público no Git e que compile a partir dele (pedido feito ao UFC3MONS em monscriser/UFC3MONS#52). Situação em 30/12/2026, a resolver **antes** de publicar o UFC4MONS:

- [x] `launcher/ufc4mons/recipes.bin` no Git: só hashes e registradores da placa, sem código de shader (`tests/test_ufc4_recipes.py`).
- [x] Capas e fundo do launcher (`cover_*.png`, `fight.png`, `steam_icon.png`) no Git por decisão do dono (30/12/2026). São arte do UFC 4, dos seus donos: a GPL do código não vale para elas.
- [x] Submódulos `imgui`, `fsr-vulkan` e `LibAtrac9` registrados no commit usado.
- [x] Sem caminhos deste PC nos scripts. A pasta `/home/monscriser/...` de `build-appimage-pgo.sh` é o nome gravado no perfil, criado só durante a build. Perfil em `packaging/linux/pgo_ally_gcc.tar.gz`; compilador por `scripts/build-gcc16.sh`.
- [x] Clone limpo compilando Windows e Linux: `release.yml`, execução 52917059317 (`ad57c48`, 31/12/2026).
- [x] Releases por `.github/workflows/release.yml` (etiqueta `v*` deixa um rascunho; à mão, só os artefatos). Pacotes provados à mão; o passo do rascunho ainda não rodou. `tests.yml` passa no WSL.
- [x] Histórico conferido (145 commits): nenhum arquivo do jogo; as imagens em `docs/images` são as do projeto de origem, já públicas.
- [x] Feito em 31/12/2026: copiar o site (`site-UFC4MONS`, com READMEs) para a raiz e ligar o GitHub Pages em `main`.

Testes: `tests/test_recomplauncher.py` e `tests/test_recomplauncher_channel.c`.
