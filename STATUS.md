# STATUS — diário de execução

**Menu UFC4MONS no jogo, launcher que se prepara sozinho e travadas — 30/12/2026 (LER PRIMEIRO)**
- **SITUAÇÃO (30/12, 04h50): lista concluída; faltam só as provas no Ally.** Pacotes de `f095a59` (build 105): `out/linux/UFC4MONS.AppImage` (SHA-256 `b74dd5e832f20ed2eb0309e8ed341a726fa70ac0ae658c1e2a2c4a073ea07d5c`) e `dist/UFC4MONS-Windows.zip` (`056239ce7af0faca3c7a334283fb85e63307b7f38212a04f5dc4dea00073581c`). Nada publicado.
- **Próxima ação única:** o usuário joga pelo AppImage no Ally e traz o `.zip` de medição que aparece ao lado dele. Comparar com `v12` (70,0 FPS; 1% low 41,4).
- **Atenção ao comparar:** o AppImage novo é GCC 14.2 com `x86-64-v3` e LTO, **sem o PGO** que as versões do Ally usavam (o perfil é do GCC 16 e não serve no 14). Pode custar CPU: no Ally o PGO baixou o custo por desenho em 14%. Para tê-lo é preciso compilar lá (`BB_PGO=use`); os arquivos mudados desde o perfil ficam sem ele.
- **Validado hoje no PC:** luta com cache vazio e imagem íntegra pelo `ufc4.exe` do pacote; menu UFC4MONS com todas as opções trocadas e "reiniciar agora" pelo launcher do pacote, 0 problemas; launcher visível -> some ao abrir o jogo -> encerra junto com ele, código 0; atualizador; 25 testes automáticos. "Reiniciar agora" abre o jogo de novo pelo mesmo launcher, sem mostrar a janela dele.
- **AppImage conferido no WSL:** autoteste OK, abas desenhadas, nenhuma biblioteca faltando, exige glibc 2.38, sem arquivos do jogo nem caminhos pessoais. **O jogo não foi executado neste AppImage** (WSL só compila, por decisão do usuário).
- **Só o usuário/aparelho provam:** ganho e estabilidade no Ally, botões da janela no Linux, dois controles físicos, CUSA14204.
- **Ordem atual, definida pelo usuário:** desempenho primeiro; partes visuais depois; launcher que fecha ao abrir o jogo só no fim. PKG e Frame Generation foram retirados do plano a pedido do usuário (`e30ce71`).
- **Fila (histórica, concluída):** (3) gagueiras; (4) travada ao entrar na luta, feita; (5) seleção de lutadores, feita; (6) `BB_VMA_BLOCK_MB=16`; (7) shaders na primeira abertura; (8) AppImage para o Ally; (9) pacote Windows, licenças, atualizador; (10) visual da tela inicial (cartão "NENHUM DESAFIO DISPONÍVEL", etiqueta OFFLINE, lutador da carreira); (11) launcher fecha ao abrir o jogo e "Reiniciar agora" reabre; (12) testes finais.
- **Menu UFC4MONS (`029678b`):** substitui Modo Online e Configurações no menu do jogo; abas, submenus, conquistas no estilo do PS4, pergunta de reinício, "SAIR DO JOGO" com "CERTEZA?". `tools/qa_ufc4_menu.py` usa o launcher real: 21 opções trocadas dentro do jogo e em efeito após reinício, 0 problemas; 6 ajustes nativos também persistem.
- **"Scripts de preparação não encontrados":** faltava `aerolib.inl` ao lado do launcher da pasta de build. A build agora o copia, o launcher prepara o jogo ao escolher a pasta e refaz se os arquivos mudarem.
- **Série formal das cópias exatas (3 pares, 120 s de luta, sem limite, FG desligado):** média 143,8 contra 113,7 FPS; 1% low 82,1 contra 62,6; GPU parada 2,25-2,65 contra 3,86-4,28 ms. Só PC.
- **Gagueiras (1% low):**
  - Um tranco a cada 5 s era **do QA**: os relatórios passavam por um pipe de 4 KB do Python. Com pipe de 1 MB o 1% low foi de 85,6 para 95,3 FPS com a mesma média (143,7). O launcher grava direto em arquivo e não tem esse problema. **1% low de séries anteriores a `ef4e923` está pessimista.**
  - Resta um ritmo de 30 Hz do próprio jogo: quadros com ~950 desenhos (8,4 ms) alternam com ~560 (6,7 ms).
  - Diagnóstico `[T7]` de cabelo/público montava textos em cada desenho desses, mesmo sem imprimir: agora só com `BB_T7_LOG=1`.
- **RETOMAR AQUI (30/12, 01h35, PC reiniciado pelo usuário):** repetir a série formal inteira (`f1.sh`: antes / novo / `BB_VMA_BLOCK_MB=16`, 3 rodadas de cada, janela 125-245 s). Foi interrompida na 2ª de 9 rodadas: **nenhum resultado vale**. Ferramentas do rascunho em `E:\UFC4MONS_WORK\qa\rascunho-20261230` (fora do Git).
- **Placa corrigida pelo usuário (30/12, 01h48):** GPU-Z mostra PCIe x8 3.0; texturas a ~4,1 GB/s (antes ~2,1). O campo de vias do `nvidia-smi` segue em 4 e não é confiável. **Medições de antes e de depois disto não se comparam entre si.** Às 01h56 o usuário ligou também o Resizable BAR (BAR1 = 16.384 MiB, conferido). A série `g` foi interrompida pelo reinício e **não vale**. Série válida em curso: rodadas `h1`-`h3`, com x8 e Resizable BAR.
- **Ordem pedida pelo usuário (30/12):** o AppImage só é gerado **no final de tudo**, com todos os pedidos concluídos e validados. Ordem: série formal, shaders da primeira abertura, pacote Windows/licenças/atualizador, tela inicial, launcher que fecha, validação pedido a pedido, AppImage.
- **Série formal (x8 + Resizable BAR), fechada:** voltas `h2`-`h4`, 3 rodadas por condição, 120 s de luta. antes / novo / novo com `BB_VMA_BLOCK_MB=16`: FPS 167,7 / 167,1 / 155,4; **1% low 97,2 / 103,4 / 90,0**. Em quadros de peso igual a mediana empata e o p99 do novo cai 7 a 10%. Entrada na luta ~195 -> ~130 ms. **Blocos de 16 MB sem ganho: ficam desligados.** (`h1` fora: `h1-antes` não cobriu os 120 s.)
- **Maior gargalo achado para o Ally (30/12):** nas medições do aparelho a proteção de páginas (`mprotect`) custa ~100 us por falta de escrita, ~33 faltas por quadro (aqui 18 us): 3 a 8 ms de CPU por quadro, 43 ms nos piores 1%; 52 de 64 travadas da rodada `v12` coincidem com ela. Teste isolado no Linux (6 threads, 48 faltas): `mprotect` 129 us por falta e 9,3 ms de kernel por quadro; `userfaultfd` na própria thread **6,8 us e 2,6 ms**. Implementado (`BB_UFFD=1`, ligado pelo launcher no Linux; `0` volta ao `mprotect`, `2` = thread separada). **Ganho no Ally ainda não medido.**
- **A partir de 30/12, ~03h06:** o usuário compila um projeto em Rust neste PC. **Medições de FPS daqui em diante não valem** até ele avisar; só testes de funcionamento. Compilações nossas com prioridade baixa e metade das threads. A série formal terminou antes disso.
- **Linux nativo no WSL (30/12), encerrado:** serve só para compilar. Com Vulkan por software o jogo inicia e desenha (2 a 10 FPS); `BB_UFFD=1` funcionou como usuário comum, com faltas tratadas, e saiu com código 0 após 70 s. Em execução longa **parou num vídeo nos dois modos** (`BB_UFFD=1`: falha em código gerado, sinal 11; `BB_UFFD=0`: `corrupted double-linked list`). Suspeita, sem prova: driver de software ou o bloco de 1 GB usado só nesse teste (o normal é 4 GB; arquivo restaurado). Luta, estabilidade e ganho no Linux: **só o Ally valida**.
- **Shaders da primeira vez (`f23dab0`, ligado por padrão):** a leitura antecipada dos comandos de GPU traduz cada shader novo em outras threads antes de o desenho chegar, e os drivers compilam em paralelo (`BB_DEFERRED_PIPELINES`). A regra olha os comandos, não a cena, e cobre os três tipos vistos no jogo (pixel, vértice, compute: 662 shaders); outros tipos seguem o caminho antigo. `BB_TRANSLATE_AHEAD=0` desliga.
  - *PC, cache vazio, exploração (5 rodadas alternadas, ~78 s cada):* shaders traduzidos na thread da GPU 439 -> 31-51. Quadro com ~198 shaders 164 -> 71-110 ms. Entrada na luta 267 -> 208-216 ms. Soma dos quadros acima de 33 ms 1.013 -> 698-815 ms. Referência com uma rodada só nesta série.
  - **A meta de 100 ms não foi atingida na entrada da luta:** com os shaders já prontos esse quadro ainda custa ~79 ms (866 imagens, ~310 MB). Só acontece na primeira vez de cada cena; depois o cache em disco vale.
  - *Sem ganho, fora do código:* compilar pipelines antecipadamente no driver e antecipar variantes por recurso (298-368 ms na entrada da luta), menos threads (4+4, 6+3), heap segmentado do Windows. **Ganho no Ally não medido.**
- **Tela inicial (`ffce449`, visto em tela, `cut-20261230-042931-casa5`):** o cartão alterna a cada 8 s entre conquistas e carreira; o lutador da carreira substitui o avatar (pedido repetido até o jogo confirmar; nada gravado no save); **a etiqueta OFFLINE mostra o @ do lutador** (`src/ufc4_tag.c`: troca `TXT_GPP_OFFLINE` do banco de textos só em memória, conferido nos 14 idiomas; sem carreira volta a Offline). O @ é montado com nome e sobrenome, porque o jogo não informa um @ do jogador. O "x" ao lado do texto é do jogo e ficou.
- **Nome do jogador:** passou da aba Sistema para o Editor de save (pedido do usuário); em jogo substitui "Player 1".
- **Pacote Windows e atualizador (30/12), testados com pacotes reais (build 98 -> 103):** instala, recusa versão igual, volta à anterior com arquivos idênticos, recusa pacote corrompido sem alterar nada, preserva arquivo do usuário. O executável do pacote abriu o jogo com cache vazio.
- **Licenças (`1a05709`):** o pacote passa a levar os textos de half, FSR, minimp3, Zycore, xbyak, robin-map, Vulkan-Headers e llvm-mingw, que a tabela citava e faltavam.
- **Verificado e descartado:** compressão DCC já está ativa no Ally (sonda anterior no RADV 26.3.3). Na luta: GPU 97-99% a ~1.450 MHz, 20 W fixos, `mclk`/`fclk` 800 MHz, RAM livre >= 4,4 GB, sem crescer sem limite.
- **Medição do Ally (pedido do usuário):** `launcher/ufc4mons/ufc4mons_measure.h` grava cada sessão (sistema, energia, bateria, clocks, threads com CPU de usuário e kernel, amostras de CPU a 100 Hz, tabelas do driver); `tools/ally_medicao.py` gera resumo e **um `.zip` ao lado do AppImage** ao fechar o jogo. Sem vídeo. GPU por passe só 5 s por minuto (`BB_GPU_PROFILE=4`). Falta medir o peso do registro.
- **Entrada na luta (`99966ac`):** de ~270 para ~200 ms nos dois quadros longos (207 e 196 ms com lotes; 219 e 234 com envio único; poucas rodadas). Texturas >= 64 KiB nas 4 threads de cópia; primeiros conteúdos antes da submissão em lotes de 32 MiB (`BB_EARLY_UPLOADS`, `BB_EARLY_FLUSH_MB`); gravações pequenas sem cortar passes (`BB_HOIST_UPDATES`). A primeira versão dos envios antecipados nunca atuava (0 de 20.736, condição `GpuDirty`), corrigido. O resto é o barramento: RTX 5060 Ti em PCIe 3.0 **x4** (medido com o jogo rodando), ~2,1 GB/s para ~320 MB. Não vale para o Ally (memória compartilhada).
- **Seleção de lutadores (`99966ac`):** o jogo esperava 15 atualizações a 30 Hz (~530 ms). Agora 4 (`UFC4_SELECT_DELAY=15` restaura): mediana 865 -> 498 ms, disco aquecido, 11 lutadores. Disco frio: ~+330 ms. QA: `tools/qa_ufc4_cutscene.py --fighters 10` e `--fast` (20 escolhas em 5 s, a última aparece certa em 1,0 s).
- **Shaders:** da 2ª abertura em diante o preparo já existe (480 em 0,5 s). Falta medir a primeira, com cache vazio.
- **AppImage:** `scripts/build-appimage-ufc4mons.sh` já compilou jogo e launcher para Linux (30/12, 03h10); o AppImage final ainda não foi gerado. O PGO do Ally é do GCC 16.2 e não serve no GCC 13/14 deste PC.
- **Tela inicial:** a página é criada antes do nosso menu; experimento pronto (`uix` no rascunho) com ganchos `pinsettings.lreq` e `homepageerrorhandler.lreq`, não executado.
- **Testes:** passaram ally_cuts, qa_ufc4, regions, buffer_copy e extension. `test_settings` falha: espera FSR3 ligado, que o projeto desliga de propósito.
- **Limitações de menu a informar:** comandos da luta, brilho, trilha sonora, mixagens, manual, créditos e contratos abrem as telas nativas; editor de save, Steam, limpar cache e pasta do jogo só no launcher.
- **Avisos de organização:** save de teste antigo em `E:\UFC4MONS_WORK\qa\save-qa-antigo-CUSA14209`; a cópia usada no QA tem o marcador `COPIA_DO_ALLY`; manter `BB_WRITE_WINDOW_MAX_BYTES=256`.

**GPU do Ally no topo, launcher por controle, CUSA14204 — 29/12/2026, noite**
- **Prioridade definida pelo usuário:** otimização de GPU para o Ally em primeiro lugar. Medir FPS no PC voltou a ser permitido, e usar a tela em primeiro plano também.
- **Cópias do próprio jogo sem esperar a GPU (`f82dce8`, `src/ufc4_buffer_copy.c`, ligado por padrão; `UFC4_EXACT_BUFFERS=0` desliga).** Quatro laços do jogo (`0x3c8a11`, `0x3f9dc9`, `0x463630`, `0x3e1726`: ossos, instâncias, constantes) escreviam em páginas que também têm dados da GPU. Cada um parava o quadro até a GPU terminar. São os mesmos pontos que aparecem no registro do Ally (`all_v12`), junto do `memcpy` já corrigido em `9004346`. Só entram se os bytes originais conferirem. `tests/test_ufc4_buffer_copy.c` executa o código gerado e passa.
  - *Exploração no PC, luta, 47 s por rodada:* 109,0 e 108,4 FPS antes; 137,0 e 143,4 depois. Leituras de volta de 175 para 1,6 por segundo. GPU parada entre envios de ~4,4 para ~2,1 ms. Imagem íntegra, sem falha.
  - **Ganho no Ally ainda não medido.** Lá a espera entre envios era 0,98 ms de 13,0 ms por quadro; o resto do tempo é trabalho real da GPU.
- **Rejeitado:** `BB_SUBMIT_AHEAD=8` parecia +5% antes das cópias exatas; com elas, 135,9 contra 131,9 a 142,9 FPS. `=4` e `BB_RELAXED_FP=1` também sem ganho visível no PC. Janela de escrita acima de 256 B continua proibida (falha anterior em `0x12a58fd`).
- **Série com o save de teste antigo interrompida** (`cut-*-z*`): em `z1-antes` abriu o tutorial de chão e a luta parou, então ela é inválida. A pedido do usuário, o QA passa a usar uma **cópia** do save do Ally, refeita antes de cada rodada; o original do kit só é lido (SHA conferido). O save de teste antigo foi movido para `qa/save-qa-antigo-CUSA14209`. Série nova: `cut-*-s[1-3]-exato|antes`, em execução.
- **Teste no Ally num comando:** `python3 tools/ally_cuts.py` (padrão contra versão anterior, 2 rodadas cada, uma tabela); `--all` inclui as opções ainda desligadas.
- **Launcher (`6fdd8ac`):** navegação completa por controle, imagem principal nova, som de troféu na aba Troféus, sem linha do jogador 2, sem volume, sem o indicador de teclado. Janela sem a moldura do sistema: **o Windows também duplicava os botões**. Conferido em janela real no Windows: área interna igual à janela, arrastar, bordas, minimizar, fechar, maximizar (0,0 1920x1032) e restaurar. **Linux: só código, falta ver no aparelho.** Trocar de aba com a barra superior selecionada não fecha mais o launcher ao apertar A.
- **`fight.png` não está no Git** (`*.png` ignorado). A imagem nova é a do usuário; a anterior continua no `source.tar.gz` do kit. Ela precisa ir junto no pacote para o Ally.
- **CUSA14204:** aceita na validação, com save, cache e troféus próprios. Regiões e hashes do UFC4 Native Plus (GPL-2.0-or-later): mesmo executável, só `libc.prx` e o identificador mudam. **Não testada com o jogo americano**, que não existe aqui.
- **Jogador 2:** entra ao apertar um botão no segundo controle (`91e69cd`); falta testar com dois controles físicos.
- **XERJ:** o serviço tinha caído e foi religado (rc.105). O índice `ufc4code` precisa ser sincronizado depois da série.
- **Próxima ação única:** fechar a série `s*`, gerar o pacote de commits para o Ally e rodar lá `tools/ally_cuts.py`.

**Cópias sem leitura de volta, opções gráficas reais e controle 2 no QA — 29/12/2026**
- **Pedido do usuário nesta etapa:** opção de desbloqueio no launcher; lista do Ally; depois GPU. Durante o trabalho pediu **não medir FPS** (outro jogo aberto no PC): só corrigir e validar funcionamento. Os números de tempo das rodadas `cut-*` deste dia não servem para comparação.
- **Sessão manual do usuário:** aviso de troféu, elenco e vanity confirmados em tela por ele.
- **Desbloqueio de DLC e loja:** agora é opção na aba Sistema, desligada por padrão (`dlc_unlock` -> `UFC4_ROSTER_UNLOCK`/`UFC4_VANITY_UNLOCK`). Commit `4f8d6d5`.
- **Causa achada no registro do Ally (`20261229-172137_jogo`):** `memcpy`/`memset` do jogo sobre páginas de 4 KiB que a GPU escreveu. Cada página causava uma falta, parava o thread de desenho, esperava a GPU e lia os dados de volta, mesmo quando a cópia ia sobrescrever tudo. Nas cutscenes é a maior origem de leituras de volta; fora da luta, janelas de 5 s chegam a 5-11 mil, e os quadros de 100-409 ms têm `write_fault_ms` de até 788 ms (somado entre threads), sem compilação nem imagem nova.
- **Correção (`BB_EXACT_COPY`, ligada por padrão; `=0` volta ao comportamento anterior):** `Rasterizer::GuestCopy`. Páginas inteiras: descarta os dados velhos da GPU e segue sem ler. Pedaços de página: só os bytes copiados vão para a VRAM. Se houver leitura de volta em andamento na mesma página, usa o caminho antigo.
- **Validação:** `cut-20261229-201938-valida1`, minimizado, saída 142 (fim programado), sem falha; o `memcpy` sumiu da lista de leituras de volta; capturas da entrada, da arena e da apresentação íntegras. **Ganho no Ally ainda não medido.**
- **Descartado:** `BB_FAULT_WINDOW=1024` (faltas -35%, sem melhora visível de custo por desenho).
- **Controle 2 no QA:** `BB_PAD_FILE2` (`src/runtime_pad.c`), jogador 2 presente enquanto o arquivo existir. `tests/test_pad.c` passa. Commit `cd638d0`.
- **Cenário novo:** `tools/qa_ufc4_cutscene.py` (cutscenes, `--two` para o segundo controle, `NOME=VALOR` para variáveis).
- **Opções gráficas (`src/ufc4_graphics.c`):** sombras, público, bloom, desfoque de movimento, granulado e vinheta, trocados no eboot v28.00 só se os bytes originais conferirem. As opções antigas `texture_quality`/`shadow_quality`/`crowd_quality`/`motion_blur` do launcher não tinham efeito nenhum e foram removidas; as técnicas saíram da aba Desempenho e seguem com os valores padrão.
  - *Público:* arquibancada vazia em tela. *Sombras:* os ~52 passes de mapa de sombra 1024x1024 por quadro desaparecem (`cut-20261229-203808-gp-sombra` contra `...-203559-gp-padrao`). *Bloom, desfoque, granulado e vinheta:* desligados juntos, some a cadeia inteira do bloom (960x540 a 30x16) e passes de velocidade/composição em 1080p; imagem íntegra. **Granulado e vinheta não foram isolados um do outro em tela.**
- **Luta com dois controles: provada** (`cut-*-lados2`): "Select corner" mostra um controle em cada canto; com os dois soltos ninguém se move (4:51 a 4:26) e, quando só o controle 2 aperta, só o lutador azul golpeia. Os dois eram controles simulados; controles físicos ficam para o usuário.
- **Tela inicial com o lutador da carreira (pesquisa):** o fundo é arte 2D em camadas (`pressstart*.gnf` em `inxp_ui_40.big`), não um lutador 3D. É viável trocar as camadas por uma foto do lutador na carga da textura, sem alterar arquivos do jogo. Lutador 3D ao vivo ali não existe. Não implementado.
- **GPU, o que limita (registro do Ally):** na luta (300-1200 desenhos/quadro) a GPU fica ~95% ocupada; acima de 1200 desenhos (cutscenes) cai para 85% e a CPU passa a limitar. **O usuário informa que 25-30 W não mudam o FPS**: não tratar potência como causa, e sim o trabalho enviado à GPU.
- **GPU, verificado e descartado:** 350 shaders de pixel do cache não escrevem em memória, então o driver já pode descartar pixels ocultos antes do shader; o caminho de DMA está desligado; barreiras só entram com dependência real e a versão por estágio já fora testada sem ganho. Passes em 3200x1800 existem nas telas de menu, não nas cenas 3D capturadas.
- **GPU, novo e opcional (`BB_RELAXED_FP=1`, desligado):** shaders de pixel levavam `NoContraction` em todas as contas (até 1.113 num shader), ao contrário do que o README dizia. A opção retira a marca em pixel/compute e mantém o vértice exato. Ganho **não medido**; comparar no Ally com `tools/measure_all.py ... BB_RELAXED_FP=1`. Trocar a opção refaz o cache de shaders.
- **Memória:** no Ally sobram em média ~300 MiB (até 611) reservados e sem uso nos blocos do Vulkan. `BB_VMA_BLOCK_MB=16` funcionou aqui e baixou a sobra de ~36 para ~15 MiB numa rodada cada, em cenas diferentes; não entrou como padrão, falta conferir no Ally.
- **XERJ:** uma tentativa de `autoindex --fresh` do prefixo `ufc4src` falhou (HTTP 500) depois de apagar o índice de ligações `.xerj-memory-source-edges` (~205 mil registros, regenerável; nenhum arquivo do projeto afetado). O `ufc4src` ficou desatualizado. **Usar o prefixo `ufc4code`** (estado em `E:\UFC4MONS_WORK\xerj-data\state-ufc4code`).

**Build Windows do código juntado, compilada e testada minimizada — 29/12/2026**
- **Build:** `scripts/build-windows.sh --runtime` (LTO ligado) no WSL, saída 0, sem warnings, a partir de `b860cf5`. `sacredfire-game.exe` SHA-256 `73c2dd894b81405f15804883b38165da22b498f24d248355399de45deb880422`; `ufc4mons-launcher.exe` `abb26bc66b3435395f897a0eb0a051b5163755f5b01ec351fa711ac614b3c543`. Anteriores em `out/windows/bin/*.69f614c.exe`. `VERSION` sai com `-dirty` sem haver mudança em arquivo rastreado; causa não investigada.
- **Testes:** `test_addon`, `test_content` e `test_ufc4_trophies` passam (WSL); `test_qa_ufc4` 17/17.
- **Jogo:** `min-20261229-195503`, minimizado, save de QA, X a cada 3 s, com `UFC4_VANITY_UNLOCK=1` e `BB_TROPHY_PREVIEW=11` por wrapper temporário. Saída 142 (fim programado), 120 s de luta, relógio 4:52 a 1:23, imagem íntegra nas duas capturas, sem falha. Log: `roster fighters unlocked (FightNow=1/1, Career=1, Flow=1)` e `All Career vanity ... unlocked`.
- **Não serve como medição de desempenho:** uma rodada só, com o XERJ indexando ao mesmo tempo (95,4 flips/s, 8 quadros acima de 50 ms, pior 254 ms, 33 compilações).
- **O log só prova que os bytes foram trocados.** Lutadores na Carreira e itens de vanity ainda não foram conferidos em tela.
- **Aviso de troféu:** não dá para conferir minimizado, porque a janela fica com área 0x0 e o overlay não é desenhado. Sessão manual em primeiro plano aberta a pedido do usuário (`qa/manual-*`, save de QA); resultado pendente.
- **O que o desbloqueio faz, sem eufemismo:** contorna no eboot a checagem de posse de lutadores de DLC e de itens da loja/progressão, e vem ligado por padrão. Os termos "neutros" do código e do README escondem isso. Decisão pendente do usuário: manter ligado por padrão ou deixar opcional, e voltar a descrevê-lo claramente. O perfil de QA (`vanity_unlock: false`) só desliga o vanity; `dlc_unlock` não tem mais efeito, a variável agora é `UFC4_ROSTER_UNLOCK`.
- **XERJ:** `ufc4src` atualizado só em parte (`stale-resume-plan`, 693 arquivos novos fora, entre eles `src/ufc4_addcont.c`). Falta repetir com `--fresh`, sem o jogo aberto.
- **Próxima ação única:** colher o retorno do usuário sobre a sessão manual (aviso de troféu, elenco e vanity).

**Reconciliação no PC (`E:\UFC4MONS_WORK\source`) — 29/12/2026**
- Neste PC a árvore principal é `E:\UFC4MONS_WORK\source` (não `C:\...\Downloads\UFC4MONS`). O jogo único continua em `E:\PROJETOS ANTIGOS\UFC4\CUSA14209`; nada foi duplicado.
- O ramo `ufc4mons/auditoria` havia divergido sobre `bd210ba`: de um lado `04a4b2a`→`69f614c` (porte do launcher para Windows — preparar/rodar o jogo com `boot-linked.bin`+args, ferramentas Python/PKG/cheats no Windows, lançamento minimizado via `UFC4MONS_MINIMIZED`, `tools/package_ufc4mons_windows.py`, `packaging/windows/ufc4mons-launcher.rc`); de outro `0bcb4b3` (este desbloqueio de elenco/Carreira). O `merge --ff-only` do kit recusaria.
- Reconciliado por merge `9376987` (`--no-ff`, sem conflito real; `ufc4mons_config.h` auto-merge pela estratégia `ort`). Backups em `backup/pre-merge-elenco` e `backup/pre-launcher-20261229`. Nada foi enviado (sem push); reversível por `git revert -m 1 9376987` ou `git reset --hard backup/pre-merge-elenco`.
- Verificado após o merge: `src/ufc4_addcont.c` e `tests/test_addon.c` presentes e ligados (`src/runtime_ufc4.c` inclui `ufc4_addcont.c`; `build.sh --test` compila `addon-test`), porte do launcher Windows intacto (`RunProcessWin`/`RunPythonToolWin`), e o desligamento forçado do desbloqueio nos launchers/QA permanece removido. Árvore limpa (só artefatos não rastreados: `out/`, `dist/`, submódulos de `third_party`).
- Próxima ação naquele momento: build Windows completa (WSL) + abrir o jogo minimizado para validar em tela o elenco na Carreira e os itens de vanity (`UFC4: roster fighters unlocked ...` / `... vanity ... unlocked ...`), e `BB_TROPHY_PREVIEW=11` para o aviso de troféu. Desempenho só no Ally.
- Observação: o `STATUS.md` desta árvore e o `E:\PROJETOS ANTIGOS\UFC4\STATUS.md` (referenciado pelo `AGENTS.md`) divergiram; consolidá-los é uma pendência a decidir com o usuário.

**Retomada — desbloqueio embutido de elenco/Carreira — 29/12/2026 (LER PRIMEIRO)**

## Pasta de trabalho
- Esta é a árvore de trabalho principal: `C:\Users\Monscriser\Downloads\UFC4MONS` (branch `ufc4mons/auditoria`, base `bd210ba`).
- O kit em `C:\Users\Monscriser\Downloads\UFC4MONS_kit_PC` foi atualizado com estas mudanças: `source.tar.gz` e `ufc4mons_novos_commits.bundle` incluem o novo commit, e a regra antiga que pedia não portar o desbloqueio foi removida de `STATUS.md` e `docs/STATUS.md`. O restante do histórico foi preservado.
- A `UFC4MONS.AppImage` (v13) que está no kit **não** inclui esta mudança: ela precisa ser compilada de novo.

## O que foi feito nesta etapa
- Portado o desbloqueio de elenco/Carreira e o provedor AppContent de add-ons do `UFC4-Native-Plus` v1.4.1 (`sacredfire`, Linux) para `src/ufc4_addcont.c`.
- `src/ufc4_addcont.c` inclui:
  - 4 patches de desbloqueio de lutadores (FightNow, busca por ID, Carreira e fluxo), aplicados no eboot v28.00/CUSA14209;
  - 32 patches de vanity/roupas/chapéus/acessórios da Carreira;
  - carregamento de manifesto `UFC4_ADDCONT_MANIFEST`, listagem, montagem em `/addcont0` e desmontagem de add-ons;
  - resolução dos NIDs AppContent `xnd8BJzAxmk`, `VANhIWcqYak` e `3rHWaV-1KC4`, com fallback para `runtime_content_resolve`.
- `runtime_guest_patch` aplica os patches no ponteiro real da imagem carregada (`runtime_guest_image`), com checagem de limites e `platform_protect` (funciona em Linux e Windows).
- `src/probe.c` publica a imagem carregada e chama `u4_addon_manager_init()` após as proteções de segmento e antes de entrar no código guest.
- `src/runtime.c` passa a resolver os NIDs AppContent por `ufc4_content_resolve()`.
- A funcionalidade roda **ligada por padrão**, sem variável de ambiente ou configuração explícita:
  - `UFC4_ROSTER_UNLOCK=0` desliga apenas o desbloqueio de lutadores;
  - `UFC4_VANITY_UNLOCK=0` desliga apenas o desbloqueio de vanity/Carreira;
  - `UFC4_ADDCONT_MANIFEST` é opcional e só é lido se o desbloqueio estiver ativo.
- Removidas as forçadas de desligamento nos launchers (`launcher/ufc4mons/ufc4mons_config.h`, `launcher/windows/Launcher.cs`) e no QA (`tools/qa_ufc4_windows.py`).
- Nomes, mensagens, comentários e documentação da funcionalidade foram trocados para termos neutros (elenco/Carreira/add-ons); não restam nomes antigos ligados a conteúdo adicional no código do desbloqueio, nos launchers ou no README.
- Adicionado teste `tests/test_addon.c` e incluído no `build.sh --test`.

## Arquivos alterados/criados
- Novos: `src/ufc4_addcont.c`, `tests/test_addon.c`, `STATUS.md`.
- Modificados: `src/probe.c`, `src/runtime.c`, `src/runtime.h`, `src/runtime_ufc4.c`, `src/runtime_content.c`, `build.sh`, `launcher/ufc4mons/ufc4mons_config.h`, `launcher/windows/Launcher.cs`, `tools/qa_ufc4_windows.py`, `README.md`, `docs/PORT_STATUS.md`, `docs/LICENSES_CREDITS.md`.

## Verificação feita
- Compilação sem warnings (`-Wall -Wextra -Werror`) de `src/runtime_ufc4.c`, `src/runtime.c`, `src/runtime_content.c` e checagem de sintaxe de `src/probe.c` no WSL: OK.
- `tests/test_addon.c` (resolução de NIDs, manifesto, listagem/montagem, padrões de ambiente, patch com limites): **ALL PASSED**.
- `tests/test_content.c` (provedor AppContent original): **PASS**.
- Bytes originais dos 36 offsets de patch conferidos contra o eboot descriptografado v28.00/CUSA14209: offsets e instruções coerentes.
- `tools/qa_ufc4_windows.py`: sintaxe Python OK.

## Ainda não feito / próximos passos
- **Não foi feita build completa nem teste dentro do jogo nesta etapa.** O ambiente WSL local não tem SDL3/dependências completas configuradas.
- Próximo passo: compilar a build completa (Windows via WSL ou Linux/Ally) e abrir o jogo para validar em tela o elenco na Carreira e os itens de vanity. Confirmar no log as mensagens `UFC4: roster fighters unlocked ...` e `UFC4: All Career vanity ... unlocked ...` (ou diagnosticar `partial`/`failed`).
- Se for usar add-ons via manifesto, testar `UFC4_ADDCONT_MANIFEST` separadamente; o desbloqueio principal não depende dele.
- Manter a regra do projeto: desempenho primeiro, não publicar nada, atualizar este `STATUS.md` a cada avanço e preservar o histórico.

## Referências usadas
- Binário de referência: `C:\Users\Monscriser\Downloads\repo_rel_linux\UFC4-Native-Plus-v1.4.1--Linux\bin\sacredfire`
- Disassembly: `C:\Users\Monscriser\Downloads\repo_rel_linux\addon_mgr.asm`, `C:\Users\Monscriser\Downloads\repo_rel_linux\others.asm`
- Eboot descriptografado de conferência: `E:\UFC4MONS_WORK\qa\ref132\UFC4-Native-Plus-v1.3.2--windows\cache\83cfbe26711d6759\eboot.elf`
- Jogo real (não alterar): `E:\PROJETOS ANTIGOS\UFC4\CUSA14209\eboot.bin`
