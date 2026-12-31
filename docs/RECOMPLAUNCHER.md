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

- [ ] `launcher/ufc4mons/recipes.bin` está fora do Git (regra `*.bin`). Conferir de onde vem cada campo: se for só estado de pipeline e hashes, incluir; se levar código do jogo, publicar só o script que o gera (`tools/ufc4_recipes.py`).
- [ ] Capas e fundo do launcher (`cover_*.png`, `fight.png`, `steam_icon.png`) estão fora do Git: são arte do jogo ou do dono. Decidir, e a build tem de funcionar sem eles.
- [ ] `gpu/third_party/imgui`, `gpu/third_party/fsr-vulkan` e `third_party/LibAtrac9` estão em `.gitmodules`, mas sem commit registrado: um clone não os recebe. Registrar os submódulos no commit usado.
- [ ] Caminhos deste PC em `scripts/build-appimage-pgo.sh`, `packaging/linux/COMPILAR.sh`, `tools/bench_ally_20w.py`, `tools/qa_ufc4_career.py`, `tools/release_scanner.py`. O perfil PGO (`out/linux/pgo_ally_gcc.tar.gz`) também só existe aqui: publicar o perfil ou documentar a build sem ele.
- [ ] Um clone limpo tem de compilar Windows e Linux só com o que está no repositório, e isso tem de ser provado.
- [ ] Releases feitas pelo GitHub Actions a partir do repositório, não enviadas do PC. `tests.yml` e `windows-cross.yml` vêm do projeto de origem e não geram os pacotes do UFC4MONS.
- [ ] Nada do jogo no Git, nem no histórico: conferir o histórico inteiro antes do primeiro push.

Testes: `tests/test_recomplauncher.py` e `tests/test_recomplauncher_channel.c`.
