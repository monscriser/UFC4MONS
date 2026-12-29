# UFC4MONS — kit para continuar no outro PC

Gerado em @DATA@, commit `@COMMIT@`, branch `ufc4mons/auditoria`. Leia primeiro o topo de `STATUS.md`.

## Onde parou
A primeira seção do `STATUS.md` diz o que está pronto, o que só compila e a ordem dos próximos passos; a seção "Pedidos do usuário" traz os 13 pedidos. Texto para a IA do PC: *"Leia LEIA_PRIMEIRO_NO_PC.md e o topo de STATUS.md e continue pelo primeiro item de Próximos."*

## Conteúdo
- `source.tar.gz`: código com histórico Git, bibliotecas de terceiros e arquivos auxiliares.
- `ufc4mons_novos_commits.bundle`: só os commits depois de `28d14e6`, para quem já tem o repositório.
- `app/UFC4MONS.AppImage`: versão Linux pronta. `medicoes/`: medições completas e a última partida do usuário (`*_jogo`), feitas no ROG Ally.
- `docs/`, `launcher_referencia/`: regras, matrizes de referência e as imagens do launcher.
- `pgo_ally_gcc.tar.gz`: perfil de otimização, só para GCC no Linux e na mesma pasta `/home/monscriser/UFC4MONS_WORK/source`.

- `save_PRIVADO/` (só se pedido com `--with-save`): cópia do save real e `LEIA_CHEATS.md`. Não publique nem envie este kit.

O jogo **não** está aqui: use a instalação que já existe nesse PC e nunca a duplique.

## Restaurar
**Já tem o repositório (Windows, `E:\UFC4MONS_WORK\source`):** guarde antes o que não foi commitado e, dentro dele:

    git fetch CAMINHO\ufc4mons_novos_commits.bundle ufc4mons/auditoria:ally
    git merge --ff-only ally

Se o `merge` recusar, há commits só nesse PC: não force, compare os dois ramos primeiro.

**Do zero:** `tar -xzf source.tar.gz` e trabalhe na pasta `source`.

## Compilar
- Windows: `docs/` e a seção "Build Windows x86-64 no WSL" do `STATUS.md`.
- Linux: `BB_PGO=use BB_MARCH=x86-64-v3 BB_OPT_FLAGS=-O2 BB_LTO=ON bash build.sh` (sem o perfil, tire `BB_PGO=use`) e `tools/safe_run.sh ninja -C out/gpu ufc4mons-launcher`.
- O que foi mudado no Ally ainda **não foi compilado no Windows**: compile e teste antes de qualquer mudança nova.

## Medir
`tools/measure_all.py --seconds 120 --tag nome` (Linux) traz tudo em uma corrida: FPS sem o medidor, por faixa de draws, GPU por passada e por shader, CPU, energia, relógios e memória, em `report.md` e `.tar.gz`. Em qualquer sistema, `BB_GPU_PROFILE=3` liga o mesmo medidor no jogo.

## Regras do usuário
1. Desempenho primeiro, meta de 100 FPS reais em 1080p nativo (`BB_NEO=1`); sem 900p e sem contar Frame Generation.
2. Melhoria medida, mesmo pequena, entra ligada por padrão.
3. Cheats só depois, sempre em cópia do save. Nunca alterar o save real.
4. Um jogo por vez, nunca junto de compilação. Limpar as sobras a cada etapa.
5. Atualizar `STATUS.md` a cada avanço. Não publicar nem enviar nada sem pedido.
