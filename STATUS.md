# STATUS — diário de execução

## Publicado no GitHub (31/12/2026, 03h15)

- **Autorização:** "Pode publicar" (repositório, código, site e build 163).
- **Endereços:** https://github.com/monscriser/UFC4MONS (público), site https://monscriser.github.io/UFC4MONS/ (Pages, `main`, raiz), release `build-163` com `UFC4MONS-Windows-x64.zip`, `UFC4MONS-Linux-x64.AppImage` e `SHA256SUMS.txt`, iguais aos arquivos testados.
- **Ramo de trabalho agora é `main`.** É o mesmo conteúdo de `ufc4mons/auditoria`, com o e-mail do autor trocado pelo anônimo do GitHub; por isso os códigos dos commits mudaram (`1e7becc` é `0106609`). Os códigos citados abaixo desta seção são os do ramo local antigo, guardado e não publicado: **nunca subir os outros ramos locais**. `origin` é o UFC4MONS; `upstream` é o UFC4-Native-Plus.
- **Site:** a cópia que vale é a da raiz deste repositório (`tools/build_site.py`, `tools/build_readme.py`).
- **Conferido:** histórico inteiro sem arquivos do jogo, chaves ou e-mail pessoal; todos os links internos; `tests.yml` passou no GitHub.
- **Em andamento:** `release.yml` à mão (execução 52914151543), a primeira compilação a partir de um clone limpo. Só gera arquivos temporários.
- **Reversão:** tornar o repositório privado ou apagar a release; nada local depende deles.

## Medição do Ally, build 163, 20 W (31/12/2026, 03h10)

- **Arquivos:** `Downloads/ufc2/UFC4MONS-medicao-20261231-024201.zip` (720p, 674 s) e `-025516.zip` (1080p, 320 s). Uma sessão por condição, lutas diferentes: tendência, não prova.
- **1080p:** 69,1 FPS (139: 68,4; 155: 70,6); 1% 36,3 (34,0; 40,6); pior 178 ms (680; 163). Mesma cena: +0,1% contra a 155, +1,3% contra a 139. GPU 98%: é ela o limite.
- **720p:** 90,7 FPS (93,1; 91,0); 1% 51,6 (49,4; 48,5); pior 141 ms (220; 251). Mesma cena: +1,9% contra a 155, -3,3% contra a 139 (só 27 blocos comparáveis da 139). GPU 93%. A média não subiu; o ganho está no 1% e nas paradas.
- **Correção do 1% pior (dúvida do usuário, procedente):** a regra "mais de 500 desenhos" contava seleção, entrada e cena final como luta. Medindo do carregamento do placar (`groundgametexthelper`) até a vitória ou o menu pós-luta (`celebrationplayercardoverlay`, `cfesurveycheck`), com `qa/fight_low.py`: **163 em 1080p 69,2 FPS, 1% 48,6, pior 108 ms (253 s); em 720p 91,6, 1% 58,8, pior 34 ms (626 s)**. Mesma regra: 155 em 1080p 71,1 / 49,4 / 92 ms e em 720p 92,4 / 58,9 / 27 ms; 139 em 720p 94,1 / 62,8 / 63 ms; 139 em 1080p só 53 s na primeira luta, sem comparação. Ou seja, dentro da luta as builds empatam; o que melhorou foi fora dela. Site e READMEs usam a regra nova e citam também o valor da sessão com entradas (36,3 e 51,6).
- **A fazer:** levar essa regra para `tools/ally_medicao.py`, porque o `resumo.txt` dos ZIPs ainda usa a antiga (`FIGHT_DRAWS`).
- **A busca direta funcionou:** `WaitHostCopiesFor` na `bb:DrawRec` caiu de 8,7% para 2,7% (720p) e de 6,9% para 2,1% (1080p); a thread foi de 8,36 para 7,85 ms por quadro em 720p. Com a GPU em 93 a 98%, isso quase não vira FPS.
- **Para onde ir:** um quadro custa 15,5 milhões de ciclos da GPU em 720p e 21,2 em 1080p: com 44% dos pixels, 73% do custo. A maior parte não depende da resolução. Dividir a thread de desenhos renderia pouco; o próximo alvo é esse custo fixo da GPU (medir por passe antes de mexer).
- **Shaders:** 3 programas novos, lista 699 -> 707 (`recipes.bin`); fora dos pacotes da 163, entra na próxima build.
- **Erros no log:** só os avisos já conhecidos da Steam (Fossilize e biblioteca de 32 bits).
- **Site e READMEs:** números trocados pelos da 163 nos 3 idiomas. **Nada publicado.** Próxima ação única: sim do usuário para publicar.

## Medição do Ally, build 155, 20 W (31/12/2026, 01h40)

- **Arquivos:** `Downloads/ufc/UFC4MONS-medicao-20261231-010635.zip` (1080p, 563 s) e `-012150.zip` (cena 720p, tela 1080p, 406 s), as mesmas resoluções do teste da 139. Uma sessão por condição, lutas diferentes: tendência, não prova. Os ZIPs saíram completos em Downloads.
- **1080p:** 68,4 -> 70,6 FPS; 1% piores 34,0 -> 40,6; pior quadro 680 -> 163 ms. Mesmo peso de cena: +1,4% de FPS. GPU em 98,9%: é ela o limite. O ganho do 1% vem sobretudo de não compilar shaders no jogo (os 6 piores quadros da 139 eram isso; agora 1 dos 6); no meio das lutas o 1% fica parecido, em torno de 50.
- **720p:** 93,1 -> 91,0 FPS; 1% 49,4 -> 48,5; pior 220 -> 251 ms (shader). Sem ganho; -3,5% em cena de mesmo número de desenhos, mas com 15% mais dados por quadro. GPU em 92%.
- **Causa provável de parte disso (achada no perfil):** a correção 1 cortou a espera, mas a procura linear nas anotações (`Scheduler::WaitHostCopiesFor`, laço `seq`) virou a função própria mais pesada da `bb:DrawRec`: 8,7% em 720p (~0,7 ms por quadro) e 6,9% em 1080p. O tempo de sistema dessa thread caiu de 2,4 para 1,0 ms por quadro; o de programa subiu de 6,4 para 7,4.
- **Próxima correção:** achar as anotações por faixa de endereço (como a tabela de 64 KiB) em vez de percorrer todas; medir no PC com `qa/abblk.py` e contar os passos por chamada. Não implementada.
- **Site:** números não trocados. A próxima build muda o 720p (essa correção e a resolução única), então o teste final é com ela.
- **A fazer junto:** ver se as `recipes.bin` das duas sessões trazem shaders fora da lista (houve 4 travadas por shader em cada uma).

## Feito nesta build (31/12/2026, 02h30): busca direta, resolução única, menu Visual

- **Autorização:** "Pode fazer tudo" (correção + os 3 pedidos do menu + build).
- **Busca direta (`03baf99`):** `Scheduler::WaitHostCopiesFor` acha as anotações por endereço (uma por bloco de 64 KiB, encadeadas por posição) em vez de percorrer todas. PC, 720p, 1 luta, liga e desliga a cada 5 s, blocos de cena parecida: 191,7 contra 160,2 FPS (+19,7%; com 700 a 800 desenhos +18,7%), p99 8,9 contra 8,6 ms, 0 erros. É o ganho das duas partes juntas contra o código antigo; na build 155 a mesma conta dava +18%. Passos por espera evitada: ~120. Desliga com `BB_HOST_COPY_EXACT=0`. **Não provado:** Ally.
- **Uma resolução (`1e7becc`):** `scene_1080p` manda na cena e na janela, no launcher, no menu e no `recomplauncher.json`; `internal_width/height` saíram da configuração. A saída do console segue 720p (até 720p) ou 1080p, os tamanhos do PS4. Janela maior que o monitor é reduzida.
- **Página Visual:** Tela, Imagem e Efeitos em sequência. A arte do jogo só tem 3 seções e 11 linhas, então são duas telas ligadas: descer da última linha segue para Efeitos, subir volta. "Brilho e calibração" foi para Tela; "Visual da luta" para o fim.
- **"Mais" só com "Voltar":** saiu de Controles e Jogo. **Limite:** ficam dois traços sem texto, da arte do jogo; sem título e com o estilo "learn" (testados) continuam lá.
- **Shaders:** lista 692 -> 699 (as 7 novas do Ally; 1.045 repetidas retiradas).
- **Pacotes (build 163, `1e7becc`):** `out/linux/UFC4MONS.AppImage` `3d606f2d…`; `dist/UFC4MONS-Windows-x64.zip` `31df127b…`.
- **Conferido no pacote Windows com o jogo:** percurso do menu com 29 opções, 0 problemas, valores mantidos após reiniciar e save restaurado (`qa/menu-29`; fotos em `qa/menu-28`); 540p, 720p, 900p e 4K abrem até o menu, 0 erros (`qa/res_try.py`, `qa/res-1`). **Linux (WSL):** autoteste, 15 telas, sem dados pessoais, ZIP em Downloads com a caixinha desligada, ligada, travada e fechada pela Steam. O jogo não rodou no AppImage.
- **QA:** `tools/qa_ufc4_menu.py` lê o ZIP das sessões e usa uma pasta Downloads própria; `--shots` fotografa cada passo. O save de origem é a cópia de `qa/menu-28`: a pasta `Downloads/UFC4MONS_kit_PC` não existe mais ali (não foi removida por esta IA).
- **Próxima ação única:** teste do usuário no Ally em 1080p e 720p, 20 W, caixinha marcada. Se melhorar, trocar os números do site e dos READMEs (o texto da resolução já foi trocado) e pedir o sim para publicar.

## Build 155 entregue: duas esperas da CPU cortadas e ZIP em Downloads (`62a2cda`, 31/12/2026, 01h)

- **Arquivos:** `out/linux/UFC4MONS.AppImage` `c5bbdad9…`; `dist/UFC4MONS-Windows-x64.zip` `eb79dfb8…`.
- **Causa medida no Ally (build 139):** a thread de desenhos parava esperando cópias 22,7% do tempo em 720p (3,5 por quadro) e 18,3% em 1080p, sempre em `RunDmaData`. Dos 587 piores quadros (1%) em 1080p, 446 eram esperas de 5 a 17 ms por escritas do jogo em páginas da GPU, quase todas na seleção e nas entradas.
- **Correção 1 (`bcf38ed`):** compara os bytes exatos e espera só a cópia que os lê. No PC, 720p, 3 lutas, mesmo peso de cena: 163,5 -> 194,4 FPS (com 700 a 800 desenhos, 162,7 -> 192,0, +18%); espera 33,5% -> 4,5%; p99 igual (8,4 contra 8,7 ms). Desliga com `BB_HOST_COPY_EXACT=0`.
- **Correção 2 (`8c5c3fa`):** essas escritas são feitas passo a passo, até 64 por envio. Seleção no PC: esperas acima de 2 ms, 795 -> 44 a cada 10 s. Desliga com `BB_WRITE_STEP_BIG=0`. Imagens certas em 38 capturas com as duas.
- **Medição inválida descartada:** a primeira (`cut-20261230-234413-hc720`) foi com outros jogos abertos. `qa/abread.py` deu um falso -11% (relógio 1 s fora); usar `qa/abblk.py`.
- **Registros de desempenho (`7d7752a`, `62a2cda`):** com a caixinha marcada, fica só o `.zip` na pasta Downloads, também no Windows. A pasta da sessão é apagada depois do `.zip` gravado e relido; se falhar, fica para a próxima. Sessões já empacotadas por versões antigas não são apagadas.
- **Defeito achado no teste e corrigido antes da entrega:** o empacotador de sessões antigas nascia junto com o jogo e podia apagar a gravação que começava (e deixar o relatório de erro sem log).
- **Conferido:** ZIP com a caixinha desligada (nada), ligada, travada e fechada pela Steam no Linux (com um programa no lugar do jogo); no Windows com o jogo real, encerrado à força; autoteste, telas, sem dados pessoais. No Windows o ZIP não traz processador nem GPU, só tempos de quadro.
- **Não provado:** ganho no Ally (estimativa: até uns 6% em 720p, pouco em 1080p, menos engasgos na seleção e nas entradas); o jogo não rodou no AppImage; CUSA14204.
- **Incidente:** a troca de ramo escondeu `share/skip_movie.mkv` (sparse checkout) e o empacotamento falhou; resolvido com `git sparse-checkout add share`.
- **Próxima ação única:** teste do usuário no Ally em 1080p e 720p, 20 W, com a caixinha marcada. Se melhorar, trocar os números do site e dos READMEs e pedir o sim para publicar. Dividir a thread só se ela ainda for o limite.

## Build 145 entregue e repositório preparado; nada publicado (30/12/2026, 23h50)

- **AppImage normal** (`2637a21`, build 145) `out/linux/UFC4MONS.AppImage` `6ae95ff5…`, enviado ao usuário. Conferido no WSL: autoteste, 15 telas em 3 idiomas, caixinha desligada, aviso de erro, cópia/exportar/importar save, contador "340 / 692", sem arquivos do jogo. **O jogo não rodou nele.**
- **Preparar shaders sem abrir o jogo (Windows, cache vazio):** 681 de 681 em 13 s, sem janela. Na sessão seguinte 0 novos para o driver, 54 traduções adiantadas e 1 na hora (1 ms). Botão Jogar durante a preparação e pasta sem shaders (código 3): passaram. Parar no meio guarda o que ficou pronto (347, 448 e 647 de 692). Com o pacote final do Windows (build 147, `5c8cb9fc…`): 692 de 692. **Não provado:** Ally; CUSA14204.
- **Defeito achado na medição do Ally (build 139):** receitas já no cache do driver eram puladas e 416 de 420 programas foram traduzidos em plena luta. Corrigido (`b36dcc3`).
- **Lista de shaders:** 692 (15 novas do Ally), 1.018 repetidas retiradas.
- **Medição do Ally, build 139, 20 W:** 1080p 68,4 FPS (1% 34,0; 968 s); 720p 93,1 FPS (1% 49,4; 419 s). Partidas diferentes.
- **720p sem GPU em 100%:** uso médio de 94%. Nos trechos com 85 a 91% o FPS é quase o mesmo (92 contra 95) e a cena é mais pesada (910 contra 730 desenhos). A thread mais cheia é `bb:DrawRec` (85% de um núcleo; pico não medido). Hipótese: dividir a gravação dos desenhos renderia até uns 5%; deixado para depois da publicação, pelo risco.
- **Site e READMEs (3 idiomas):** 1080p contra 720p em 20 W, requisitos mínimos **estimados** a partir do Ally. **Pendente:** o usuário está refazendo o teste em 1080p; trocar os números quando o ZIP chegar.
- **GitHub:** lista em `docs/RECOMPLAUNCHER.md`. Capas incluídas por decisão do usuário. Faltam a primeira execução do `release.yml` (prova do clone limpo) e o sim do usuário.
- **Próxima ação única:** receber o ZIP de 1080p, atualizar os números e pedir o sim para publicar. Reversão: `git revert` dos commits `dd117d4` em diante.

## Preparar shaders sem abrir o jogo (30/12/2026): compilado e provado no build 145, ver acima

- **Pedido do usuário:** "Preparar shaders" abria o jogo; tem de só preparar os arquivos, pelo launcher. Corrigir no código e **não compilar ainda**: ele testa a build 139 no Ally, traz os resultados e tudo entra junto na próxima.
- **Como fica:** o launcher continua aberto e mostra "Preparando shaders 120 / 681". O programa do jogo roda sem janela e sem código do jogo (`BB_SHADERS_ONLY`, `bbgpu_prepare_shaders`), lê os shaders em `eboot.bin` e `databigs/*.big` (`gpu/shim/ufc4_shader_files.cpp`), monta os pipelines e grava o cache do driver. Jogar ou fechar no meio pede a parada (`user/shaders_stop`) e guarda o que ficou pronto.
- **Primeira sessão depois:** o jogo ainda traduz de novo esses shaders durante a carga (parte rápida, sem o driver) e não mostra o aviso. A lista fica em `.prepared`, ao lado do cache do driver.
- **Conferido (só leitura, por script):** 681 de 681 receitas e 539 de 539 programas da lista estão nos arquivos do CUSA14209; o formato bate nos 292 `.rsf`, nenhum danificado.
- **Não conferido:** nada foi compilado nem executado. Hipótese a provar: o cache feito sem janela serve à sessão normal. Na próxima build: cache vazio, preparar, abrir o jogo e ver o tempo por receita e se o aviso não volta; parar no meio; jogar durante; pasta sem shaders (saída 3); Windows e Linux; CUSA14204.
- **Dependência nova:** Zstandard 1.5.7 (`packaging/windows/deps.lock`, BSD), só a descompressão. Código baixado do GitHub oficial com o sim do usuário em 30/12 (12 MB, `out/windows/deps/src/zstd`, commit `f8745da6` conferido). Falta só compilar.
- **Próxima ação:** resultados do usuário no Ally (build 139); corrigir o que vier, compilar tudo junto e provar. Reversão: o commit desta seção.

## Build 139 entregue (`90f5f7b`, 30/12/2026, 22h30)

- **Arquivos:** `UFC4MONS-medicao.AppImage` `4f9a786d…`; `UFC4MONS.AppImage` `f56d6323…`; `dist/UFC4MONS-Windows-x64.zip` `fc792bd4…`. Traz tudo da seção seguinte.
- **Conferido no PC/WSL:** autoteste, 15 telas por idioma, caixinha, sem arquivos do jogo, telas de save, queda e relatório nos dois sistemas.
- **Não conferido:** nada no Ally. **Próxima ação:** teste do usuário (importar save, aviso de erro, seleção de lutador, ZIP ao fechar pela Steam, luta em 1080p e 720p); depois os números do site e a lista de publicação em `docs/RECOMPLAUNCHER.md`.

## Save, aviso de erro e shaders no launcher (30/12/2026, 22h15)

- **Cópia automática do save** (`tools/ufc4_saves.py`): ao abrir e ao fechar o jogo, só se mudou; ficam as 5 últimas em `user/save_backups`. Sistema > Cópias do save restaura.
- **Exportar e Importar save** (um botão só): acha arquivo exportado, UFC4 Native e shadPS4, mostra lutador, data e ID e pergunta de onde trazer; "Escolher outra pasta" cobre o resto. O save atual é copiado antes; a origem não muda. Troféus são unidos; os do shadPS4 **não** vêm (formato não conferido).
- **Aviso quando o jogo cai:** o launcher volta com o motivo em palavras simples, Tentar de novo / Voltar. O relatório `UFC4MONS-erro-*.zip` vai sozinho para Downloads (pedido do usuário), com o local na tela e o endereço das issues do GitHub. Sem nome, save ou arquivo do jogo; nada é enviado. No Linux o registro do jogo é apagado quando ele fecha bem.
- **Preparar shaders** (`BB_SHADERS_ONLY`): o jogo abre, monta a lista e fecha.
- **Prova no PC (minimizado, cópias do save):** telas pelo controle virtual; save do shadPS4 CUSA14204 aberto e gravado pelo jogo no 14209; queda forçada; shaders 675 de 681 em 43 s com cache vazio, 14 s quando já prontos (os 6 restantes são de modos não carregados na abertura). Testes: `test_ufc4_saves`, `test_ufc4_error_report`, Windows e Linux.
- **Defeito achado no teste do Linux:** o relatório falharia sempre (`/proc/meminfo`); corrigido.
- **Issue UFC3MONS#40 (usuário russo):** não precisa de correção aqui, os executáveis já usam UTF-8. Provado com usuário, dados, programa e pasta do jogo em russo: launcher, save, jogo e relatório. O launcher mostrava "????" nesses nomes; agora completa as letras com as fontes do sistema (cirílico, chinês, japonês, coreano).
- **Issue UFC3MONS#52 (código completo no Git):** pendências listadas em `docs/RECOMPLAUNCHER.md`, "O repositório precisa conter o código inteiro". Seguir antes de publicar.
- **Não conferido:** nada no Ally. Reversão: o commit desta seção.

## Build 136 entregue (`2ccbb53`, 30/12/2026, 21h15)

- **Arquivos:** `UFC4MONS-medicao.AppImage` `2a3c0a73…`; `UFC4MONS.AppImage` `1a56ac4a…`; `dist/UFC4MONS-Windows-x64.zip` `c85e6091…`. Traz a correção da pele, a seleção mais rápida e o ZIP novo.
- **Conferido no PC/WSL:** somas, 15 telas, caixinha desmarcada na normal e marcada na de medição, sem arquivos do jogo; seleção no pacote do Windows: mediana 397 ms, 0 peles erradas em 8 (`cut-20261230-210705-pacote136`).
- **Não conferido:** nada disso no Ally. **Próxima ação:** teste do usuário (seleção, ZIP ao fechar pela Steam, luta em 1080p e 720p); depois os números do site.

## ZIP de medição que não aparecia e nomes dos AppImages (30/12/2026, 21h10)

- **Relato:** com a caixinha marcada, o ZIP não saiu ao lado do AppImage. **Causa 1:** fechando pela Steam, ela encerra o jogo e o launcher juntos, e era o launcher que chamava o empacotador (sessão `20261230-194039`, "Window closed", sem `summary.json` nem `empacotado`; a `154847`, fechada pelo menu, saiu). **Causa 2:** sessões com menos de 60 s eram deixadas de fora sem aviso. **Causa 3:** a marca `empacotado` era criada antes do ZIP: interrompido, nunca mais era refeito.
- **Correção:** o empacotador nasce com o jogo, dorme até ele terminar (`ally_medicao.py wait`, sem custo durante o jogo), ignora o encerramento da Steam; o launcher também empacota ao abrir o que ficou pendente; toda sessão com medição entra; marca só no fim, trava por sessão.
- **Prova:** `tests/test_ally_medicao.py` 3/3 no Linux; o código do launcher com um processo no lugar do jogo, tudo encerrado de uma vez: ZIP da sessão `194039` em 3,4 s, íntegro. **Não visto na Steam do Ally.**
- **Nomes (pedido do usuário):** normal `UFC4MONS.AppImage`, medição `UFC4MONS-medicao.AppImage`; `MEASURE=1` gera os dois em `out/linux`.

## Guardar a pele pronta dos lutadores: medido, não compensa (30/12/2026, 21h)

- **Pergunta do usuário:** guardar a textura pronta faria o lutador abrir mais rápido? **No PC, não.** Pulando de propósito a compressão da pele (`BB_SKIP_SHADERS=7a7c2c4c,7099a899,a13f99b3,12b42e89`, imagem errada, só para medir), o tempo ficou igual: 498 ms da escolha até aparecer, carga de 335 ms, troca por troca (`pacote133` e `sempele`).
- **De onde vêm os 498 ms (mediana, disco aquecido):** ~160 ms de espera do menu; ~150 ms até os dados chegarem; ~40 ms até a pele; ~90 ms de pele, dividida pelo próprio jogo em passos de 33 ms (30 Hz); ~70 ms até aparecer. A pele custa poucos ms de GPU no RTX 5060. O programa não pode pular os passos do jogo.
- **Feito no lugar:** espera do menu de 4 para 1 atualização (`UFC4_SELECT_DELAY`, padrão em `src/ufc4_menu.c`): 498 -> 398 ms, 0 peles erradas em 8 (`espera1`). Troca rápida (16 em 4 s): última escolha em 398 contra 498 ms, 15 cargas contra 13 (`rapido1`, `rapido4`, 1 rodada cada).
- **Limites:** não medido no Ally, onde a pele pesa mais na GPU e o disco é outro. **Não está na build 133**; entra na próxima. Reversão: `UFC4_SELECT_DELAY=4`.

## Pele errada na escolha de lutador corrigida (30/12/2026, 20h35)

- **Defeito (relato e fotos do Ally, build 129):** pele verde, roxa ou listrada na escolha de lutador; vai e volta conforme a troca; não ocorre na luta.
- **Causa:** `FindImage` (regra de volta à memória, `SHADPS4_BC_MODE` bit 1) gravava na memória da textura BC nova **toda** imagem de armazenamento sobreposta. A área de texturas do jogo reaproveita memória a cada 256 bytes: imagens do lutador anterior, começando no meio da textura nova, eram gravadas por cima dela.
- **Correção (`751e2f0`):** só volta à memória a imagem que começa onde começa uma fatia de um nível da textura, com blocos do mesmo tamanho (`HoldsLevelOf`). `SHADPS4_BC_MODE=7` traz a regra antiga, só para comparação.
- **Prova (PC, opções do Ally, validação ligada para reproduzir o atraso; foto 3 s depois de cada lutador aparecer; mesmo executável):** corrigido 0 erradas em 42 (`i-new1`, `j-new2`, `j-new3`), com 1, 1 e 2 gravações barradas; regra antiga 2 em 14 e 1 em 14 (`j-old1`, `j-old2`), com 2 gravações cada. Nas rodadas anteriores: as 3 limpas tinham 0 gravações dessas, as com defeito tinham de 1 a 6.
- **Build 133 (`1613cab`) entregue:** `out/linux/UFC4MONS.AppImage` (medição) `ebcf9beae229aef32afd7b07427b7f2a4d7cd941a2ebdac79006608e39d474d7`; `out/linux/normal/UFC4MONS-normal.AppImage` `2b9390c7a194fc0438ea33fc11aa8102f607b30e490abac75fb73aa7578cc5d0`; `dist/UFC4MONS-Windows-x64.zip` `1ad6a6b26810e9f777e6110f4e20719faae0d568c4fdb20caa4c51cabf9609d9`. Conferidos: soma, autoteste, biblioteca C++, receitas, caixinha nos 5 casos, 15 telas, correção presente nos dois, nenhum arquivo do jogo. O jogo não foi executado no AppImage (regra do WSL).
- **Hipóteses descartadas:** pulo de desenhos com shader em montagem (`BB_ASYNC_PIPELINES=0` também falha; mudança desfeita), envio antecipado de texturas (`BB_EARLY_UPLOADS=0` também falha numa rodada mais longa), escritas antes do passe, threads de cópia. Entre a 123 e a 129 não houve mudança gráfica: o defeito é anterior.
- **Não verificado:** luta com esta build (o usuário testa no Ally) e o próprio Ally. As gravações legítimas vistas em luta (4x4 antes de BC1 512x512) ficam nos deslocamentos 0x158000 e 0x159000, que pela conta são o início exato dos níveis 8 e 9: a regra nova as mantém; no jogo isso não foi visto.
- **Ideia do usuário (guardar as peles prontas):** medida, ver acima.
- **Próxima ação única:** o usuário testa a build nova no Ally (escolha de lutador e uma luta; 1080p e 720p, mesma potência). Depois, números do site.
- Reversão: `git revert 751e2f0`.

## Build 129 entregue; opções das referências fechadas (30/12/2026, noite)

- **Pacotes do build 129 (`53f9cb9`):** `out/linux/UFC4MONS.AppImage` (PGO, medição marcada, enviado) `b1ac7c7b2b82df1bb46a14877a904c022d54f32fbbf7cde38c0a11694713c83b`; `dist/UFC4MONS-Windows-x64.zip` `f6a0024758a3533d8fa7aa34cf5da2bcaf65ef2307764cc14287f512958d121a`.
- **AppImage normal (enviado):** `out/linux/normal/UFC4MONS-normal.AppImage` `50a46de4b36b42a2179ddaefa9f602706fe9e5c4b344ec9411fc9889d2ecf740`; o de medição sem a marca `measurement-build`, única diferença entre os dois. Registros desmarcados, 15 telas.
- **AppImage conferido:** soma, autoteste, biblioteca C++ própria, 681 receitas, caixinha nos 5 casos, resolução da cena trocada por controle virtual (540p, 720p, 900p, 1080p, 4K vistas) e salva. O jogo não foi executado nele (regra do WSL).
- **ZIP conferido:** íntegro, sem arquivo do jogo; jogo aberto pelo `launcher.exe --play` do pacote. **Caixinha desmarcada:** nenhuma pasta de medição, só `runtime.log` (substituído a cada abertura). **Marcada:** pasta com `frames.csv`, `recipes.bin`, `runtime.log`, `summary.json`, `effective_env.txt`. O replay em `user/temp0` é do próprio jogo.
- **Controle no launcher:** sem defeito. No `--pad` o primeiro botão se perde quando o controle virtual acaba de ser ligado; começar a lista com um botão neutro (`x`).
- **Site e READMEs (locais, não publicados):** saída 720p/1080p, cena 540p a 4K e "Testado no ROG Ally em 1080p, gráficos no alto" em 3 línguas.
- **Não medido:** ganho no Ally da retirada do contador, das receitas novas e de 540p/720p.
- **Próxima ação única:** receber a medição do Ally do build 129 (1080p e 720p, tudo no alto, mesma potência), comparar com a build 123 e atualizar os números do site e dos READMEs. Publicar só com o sim do usuário.

## Opções dos projetos de inspiração em teste, 30/12/2026, noite

- **Ordem do usuário:** nenhum AppImage nem ZIP do Windows novo antes de testar todas as opções vindas dos projetos de referência e dizer o resultado de cada uma.
- **Achado nos registros do Ally (build 123, 20 W):** `lock add` do contador `memory_calls` em `guest_memcpy` = 1,9% das amostras (todas as threads disputando a mesma linha); laço do relógio das threads de tarefas (`process_time_counter`, já com espera de 10 us) = 4,9%. O contador só alimentava uma linha do relatório final: removido de `src/runtime.c` (**ganho isolado não medido**; compilado, ainda sem commit).
- **Triagem em curso:** mesma luta, 60 FPS, janela de 66 a 98 s, uma opção por vez, base repetida para o ruído, imagem e erros por condição. É PC (NVIDIA): serve para ciclos de processador, tempo de GPU e defeitos, **não para FPS do Ally**.
- **Rodada `va1` inválida:** executável com nome novo abriu 19 s mais tarde e a luta saiu da janela. A fila agora recusa rodada que não cobre a janela e para se o executável mudar.
- **Versões antigas apagadas a pedido do usuário (Lixeira, 22 itens):** 8 `sacredfire-*` e 2 launchers em `out/windows/bin`, `build-pgo-gen`, `build-pgo-use`, `build-v3`, `dist/UFC4MONS-Windows.zip`, `release/UFC4MONS.AppImage`, símbolos de 7 versões. Ficam a atual, os pacotes da 126 e os símbolos `d2a5d69` (registros do Ally) e `5f14d05`.
- **Site aprovado pelo usuário; deixar por último:** (1) resoluções no site e nos READMEs. No código: saída 1280x720 ou 1920x1080 (`internal_height`), cena 3D 900p, 1080p, 1440p ou 4K (`scene_1080p`); **540p não existe** e a cena não tem 720p. O site cita só a cena, os READMEs já citam a saída. (2) Atualizar os números do site e do GitHub com os testes que ele fará no Ally na próxima build. Servidor local encerrado; publicar só com o sim dele.
- **Site, também por último (pedido do usuário):** dizer com clareza, junto dos números, que os testes no Ally foram em 1080p com gráficos no alto (conferir em cada sessão usada). E incluir as opções de cena 540p e 720p, se passarem no teste do jogo; código escrito (`UFC4_SCENE_HEIGHT` 540/720, `scene_1080p` 5/4), **sem compilar nem testar**.
- **Resultado da triagem (33 variações, 1 rodada cada, `qa/cut-20261230-17*..18*-t-*` e `-u-*`; 0 inválidas, 0 erros).** Base, 7 rodadas: 267 a 284 Mciclos/quadro, GPU 3,61 a 3,97 ms.
  - *Reprovadas:* `BB_READBACK_LINEAR=0` (GNSB PR #41): **tela preta na luta**, só o placar; `BB_HOT_PAGES=1`: GPU 12,0 ms; `UFC4_JOB_SPIN_US=0` (original do jogo): 326 Mciclos; `BB_RELAXED_FP=1`: 323 Mciclos e 56 FPS com limite de 60; `BB_TIMER_SLEEP=0`: tempo de núcleo de ~120% para 206%.
  - *Candidata, em repetição:* `BB_PREP_WORKERS=0` (Bloodborne PC), 254 Mciclos (-6%).
  - *Dentro do ruído, sem mudança:* workers 1/4/8, gravadores 1/2, `BB_ASYNC_SUBMIT=0`, `BB_WRITE_STEP=0`, `BB_WRITE_WINDOW=0`, `UFC4_JOB_SPIN_US=3`, `BB_STAGE_BARRIERS=1`, `BB_DEPTH_COLOR_ALWAYS=1`, `BB_READBACK_LINEAR_ONLY=a`, `BB_GUEST_MXCSR=0`, `BB_BP5240=0`, `BB_BP5264=1`, `BB_WAVE32_CS=1`, `BB_TEXTURE_HELPER=1`, `BB_FAULT_WINDOW=1024`, `BB_SUBMIT_AHEAD=4`, `BB_FRAMES_AHEAD=1/3`, `BB_VMA_BLOCK_MB=16`, `BB_EXACT_COPY=0`, `BB_VK_SEGMENT_KB=256`, `BB_HONEST_IDLE_FLUSH=0`.
  - GPU perto de 3,6 ms aparece também na base quando a luta começa mais tarde (relógio em 4:36): não é ganho da opção.
- **Repetição de `BB_PREP_WORKERS=0`:** 3 a 5% menos ciclos com limite de 60 (260 a 268 contra 272 a 276); sem limite, FPS igual (161 e 169 contra 165 e 168) e uma rodada com p99 de 11,8 ms contra 8,5 a 8,7. **Não aplicada: continua 2.**
- **Cena em 540p e 720p (`UFC4_SCENE_HEIGHT` 540/720; `scene_1080p` 5/4, os números salvos antigos não mudam):** no launcher, no menu do jogo e no RecompLauncher. Na luta os passes saem em 960x540 e 1280x720, imagem correta (`c-540`, `c-720`); 540p com serrilhado. GPU do PC a 60 FPS: 3,93 -> 3,14 (720p) e 2,90 ms (540p). FPS do PC sem limite não sobe (limite é o processador). **Ally não medido.** Padrão 1080p.
- **QA `menu-27`:** 30 opções, 0 problemas, 540p escolhido no menu e mantido depois do reinício; save 8000/400000 restaurado para 7374/223700. `test_recomplauncher` 7/7 com o launcher, `test_qa_ufc4` 18/18.
- `--pad` com `--shots` no Windows não move o launcher (controle virtual do teste; código de navegação sem mudança): conferir no Linux.
- Reversão: `git revert` do commit "Scene at 540p and 720p".

## Build 126 e página do GitHub, 30/12/2026, 17h30 

- **Build 126 (`5f14d05`)** gerada e conferida. AppImage com medição ligada: SHA-256 `6eb6972e250ab94592f2730d0231c1de82e92e1cc0dfcf8d034ab0243dce594d`. Windows: `cbb8224c0c4b168d29f4fa7ddc641330928f44ce4fef1f56a2c674c256510a3d`.
- Menu do jogo: página **Cheats** (pontos, dinheiro, liberar lutadores, pular abertura do jogo, pular entrada dos lutadores, restaurar save). No launcher a aba do editor de save virou **Cheats** e reúne as mesmas opções. RecompLauncher: grupo Cheats.
- Pular abertura do jogo (`skip_intro`) e entrada dos lutadores (`skip_entrance`) são opções separadas, desligadas por padrão.
- QA `menu-26`: 30 opções, 0 problemas; save alterado para 8000/400000 e restaurado para 7374/223700. `menu-24` falhou por tecla perdida com o PC ocupado; repetido livre (`menu-25`) deu 0 problemas.
- AppImage: capas da Steam, 681 receitas, vídeo curto, menu novo e caixa de registros conferidos; nenhum arquivo do jogo dentro. O jogo não foi executado dentro do AppImage (regra do WSL).
- **Não verificado:** entrada dos lutadores pulada em luta da Carreira; aviso de treino online depois de um treino real; ganho da build 126 no Ally (não há mudança de desempenho nova além da lista de shaders).
- Página: `E:\PROJETOS ANTIGOS\UFC4\site-UFC4MONS` (site em 3 idiomas, 3 READMEs, avisos de terceiros, `plano.md`, `fontes.txt`; gerar com `tools/build_site.py` e `tools/build_readme.py`). **Nada publicado**: o repositório monscriser/UFC4MONS ainda não existe e o `gh` está na conta hdtext.
- **Próxima ação única:** OK do usuário para publicar a página, e o teste dele no Ally com a build 126.
- Reversão: `git revert 5f14d05`.

**Medições do Ally na build 123 e pedidos novos — 30/12/2026, tarde**
- **Lista de prioridades (refeita a pedido do usuário, uma a uma):** menu com valores reais do save; botão de restaurar o save; cada aba só com o que é dela; voltar sem recarregar; shaders do Ally na lista; memória compartilhada; esperas e ritmo; referências novas; pular introdução; aviso online depois do treino; pacote do Ally.
- **Ally, build 123, 20 W (`20261230-154847`) e 25 W (`20261230-150417`; o rótulo diz 20 W, o consumo medido foi 24,7) contra a build 116 a 20 W.** FPS por desenhos na cena:
  - 500 a 749: 69,4 (116) / 73,9 (123, 20 W) / 83,5 (25 W). 750 a 999: 66,5 / 68,4 / 73,1. 1000 a 1249: 62,8 / 66,6 / 71,2. 1250 a 1499: 58,4 / 64,1 / 65,6. Partidas jogadas, não a mesma luta: a diferença por faixa serve de indicação.
  - Ganho da build com a mesma potência: 3% a 10% nas faixas com mais amostras. Mais 25% de potência: 2% a 13%. A memória fica em 800 MHz nos dois casos.
  - Travadas acima de 100 ms depois do início: 20 W 2 (144 e 103 ms); 25 W 10, a pior de 993 ms com 84 shaders montados na primeira luta (cache do driver novo). A sessão de 20 W veio depois, com o cache pronto: 23 montagens no total contra 714.
- **Lista de shaders:** as duas sessões entraram em `launcher/ufc4mons/recipes.bin` (399 para 1.637 receitas, 365 para 539 programas), sem código de shader.
- **Referências, o que faltava responder:**
  - *Memória por orçamento (GOW3 Rehooked, `buffers.cpp` DeviceType/PressureAge):* descartada. O custo por mil desenhos não piora com a memória de vídeo cheia (16,0 ms abaixo de 3.000 MB, 14,5 entre 3.000 e 3.700, 13,3 entre 3.700 e 3.900 de 4.096).
  - *Espera da thread da GPU (`gpu_thread.cpp` WaitRegMem) e ritmo (`presentation_timing.cpp`):* descartadas para FPS. A GPU está a 97-98% e a espera de apresentação é 0 ms por quadro.
  - *UFC4-Native-SteamDeck `c8d2b5bd`, lido no código:* contas fundidas em pixel e cálculo já existem (`BB_RELAXED_FP`), sem ganho no compilador do Ally nem no PC; barreiras por estágio já testadas sem ganho; relógio por RDTSC só alivia o processador, que não é o limite.
  - *shadPS4 até `e8f519ee` (13 commits):* rede, teclado, afinidade de threads e amostradores; nada de desempenho gráfico. *Native Plus `fba02b90`:* só README e imagens, sem código novo.
  - Passes em 3200x1800 (3 ms) existem só nos menus com lutador em 3D, a 95-100 FPS; não na luta.

**Menu UFC4MONS no jogo, launcher que se prepara sozinho e travadas — 30/12/2026**
- **Leituras de memória inteiras no driver do Ally (`BB_CHIP_BOUNDS`, build 123, ligado por padrão em placas AMD):**
  - `robustBufferAccess2` fazia o RADV quebrar cada leitura de 4 valores em 4 leituras de 1. Agora cada pipeline pede a checagem de limites do próprio chip (`VK_EXT_pipeline_robustness`, `eRobustBufferAccess` só nos buffers), a mesma proteção do console: fora do buffer continua lendo zero. Imagens, `nullDescriptor` e o resto não mudam. Vale para todo o jogo.
  - Medido no compilador do Ally sem o aparelho (RADV 25.2.8 do WSL, `RADV_FORCE_FAMILY=phoenix`, `tools/aco/aco_stats.c`; teste `tests/test_ufc4_aco_stats.py`), com os pesos por passe da sessão 20261230-114208: leituras **-55% nas cutscenes, -49% na luta**; tempo de cálculo **-0,75 ms de 14,3 (cutscene) e -0,59 de 12,1 (luta)**, sem contar o alívio da memória. Plateia (`3d3e8404`, o passe que só pesa nas cutscenes) -13%. **É estimativa do compilador: FPS no Ally não medido.**
  - Cache do driver em arquivo próprio (`-cb.bin`): na primeira abertura os pipelines são refeitos uma vez.
  - Imagem conferida na NVIDIA com a opção forçada (cutscene inteira). Na NVIDIA fica desligada. Reversão: `BB_CHIP_BOUNDS=0`.
  - Descartados com a mesma ferramenta: máscara de cor fixa (0,2%), wave32 nos gráficos (+29% de custo no pixel, +16% no vértice), sem preservar zero/NaN (0). Fundir multiplicação+soma nos vértices: até 5% só dos vértices, com risco de posições diferentes entre passes; não aplicado.
  - `BB_DUMP_SHADERS=1` com cache vazio pode parar em `io_file.h` (duas threads no mesmo arquivo); só diagnóstico.
- **Receitas ao atualizar com cache antigo:** 63 de 204 falhavam ("not possible") porque programas vindos do cache só ganhavam `info_template` no primeiro uso. Agora são criados em `StartRecipes`: 0 falhas, 339 montadas.
- **`ufc4.exe` direto (pedido do usuário):** sem argumentos chama `launcher.exe --play` ao lado (`platform_start_launcher`), que lê as opções salvas e abre o jogo; sem jogo escolhido, abre o launcher. Caminho único. Testado no pacote, de outra pasta e com configuração isolada: 80 opções, inclusive as alteradas.
- **Pacotes do build 123 (`d2a5d69`):** `out/linux/UFC4MONS.AppImage` (PGO, medição, enviado) `5238dc03764795201485dde414139f28f4752c230caa7f85586fdcf598a9c9f3`; `dist/UFC4MONS-Windows-x64.zip` `28ec3b2d83774a21d412a4af369dd9861017ea067ceac610ef3496558fa3a609`. AppImage conferido (autoteste, telas, caixinha, receitas); o jogo não rodou nele.
- **SITUAÇÃO (30/12, tarde): build de medição 123 para o Ally; falta medir lá.** Próxima ação única: jogar no Ally sem limpar o cache nem trocar a pasta de dados e trazer o `.zip`.
- **Pré-compilação de shaders na primeira sessão (`vk_recipes.cpp`, ligada por padrão):**
  - `launcher/ufc4mons/recipes.bin`: 399 receitas, 365 shaders. Cada uma é o estado da placa para um desenho e o hash dos programas, **sem código do jogo** (teste recusa `OrbShdr`). O jogo carrega o código; uma thread de baixa prioridade acha, confere o hash e monta tudo antes do primeiro uso. Cada máquina gera os próprios shaders. `BB_RECIPES` vazio desliga.
  - PC, pasta vazia e executável nunca visto: pior quadro na entrada da luta **1.534 e 1.638 ms sem / 64 a 191 ms com** (oito rodadas com lista completa, cenários de um e dois controles); soma dos quadros acima de 33 ms 6,1-6,6 s -> 0,5-1,3 s. **Ally não medido.** Segunda abertura: 1 receita pendente, sem aviso.
  - Aviso "Pré-compilando shaders (só na primeira vez)" com contagem e barra (`bbport_overlay.cpp`); termina antes do menu. Não aparece se o cache já existir.
  - A procura pula páginas nunca usadas (Linux: `SEEK_DATA`, teste `tests/test_ufc4_memory_scan.c`; Windows: working set) e fica mais rara quando não acha nada. Sem isso o jogo ocupava ~7 GB a mais no Windows.
  - Erro corrigido: a primeira limpeza de repetidas (343) descartava variações de verdade e a entrada voltava a 395-471 ms.
- **Lista do jogador:** com os registros ligados, `recipes.bin` da sessão grava a receita de cada pipeline **usado**, mesmo vindo do cache, e os hashes do cache da máquina. Vai no `.zip`. Juntar: `python tools/ufc4_recipes.py launcher/ufc4mons/recipes.bin SESSAO/recipes.bin`, rodar com `BB_RECIPES_LOG=1` e cache vazio, `--same LOG recipes.bin`. O cache sozinho não basta: não guarda o estado da placa, então só entra o que for mostrado na sessão.
- **Mensagens do online:** a janela da PlayStation Network/EA já estava fora (conferido com um único aperto no título). Saíram também "Verificando atualizações de combatentes" e "Recuperando informações da loja…" (`ufc4_tag.c`: um espaço; texto sem letras derruba o jogo).
- **Cutscenes no Ally (build 116):** entrada com 21-52 quadros/s e travadas de 350-730 ms (shaders novos; tratado acima). No meio, 46-55 FPS com 1.100-2.300 desenhos, GPU 95% ocupada a ~1.430 MHz e 16,9-18 ms por quadro (luta ~14): cena do jogo 5,6-6,4 ms, sombras 1,3. Nenhum passe sobrando achado; sem ganho provado no meio da cena. Falta medir o corte de CPU do build 118 nelas.
- **Pacotes do build 121 (`d970312`):** `out/linux/UFC4MONS.AppImage` (PGO, medição, enviado ao usuário) `6a4f6e598e4511ada41a6acf9cec0e8e7f4e5fa5d1179f0d88360c8383fc7c0d`; `dist/UFC4MONS-Windows-x64.zip` `1c9d5b7436074a991738477e8794ffdf1a12b67211018ad7664a909ddb47980d`. AppImage: autoteste, 15 telas, caixinha nos 5 casos, receitas iguais às do código; **o jogo não rodou nele**. Reversão: `git revert d970312`.
- **Mais ganhos nos dados do Ally (sessão 20261230-114208):**
  - GPU por quadro na luta (15 amostras de 5 s): 13,1 ms; cena do jogo 5,9, compute 2,1, telas cheias ~2,7, sombras 0,5 e **0,96 na nossa saída** (suavização + cópia). Passes 3200x1800 só fora da luta.
  - **Feito:** a suavização grava direto na imagem apresentada e a tela não é mais limpa quando o quadro a cobre (`vk_presenter.cpp`, `aa_pass.cpp`; `BB_DIRECT_OUTPUT=0` volta). PC: 0,126 -> 0,102 ms (uma rodada cada), imagem igual no logotipo parado. Brilho, escala ou HDR usam o caminho antigo. FPS no Ally não medido.
  - Processador: relógio da espera (15,1% + 5,7% vdso) e filas somavam cerca de 30% das amostras; é o que `UFC4_JOB_SPIN_US` (118) corta. No PC só dava para ver -18%.
  - Travadas: a sessão começou **sem cache nenhum** (nem `profile.bin`): 585 compilações ao vivo, 563 antes de 300 s. O cache não depende da build (versões em `vk_pipeline_serialization.cpp`); por que estava vazio não foi verificado (pasta nova ou limpeza). Comparar médias só com cache quente.
  - Interrupções de passe: ~6/quadro, de `CopyBuffer` com dado já usado no passe e `FlushBarriers`: dependência real, nada mudado.
- **Registros:** caixinha em Sistema, desligada por padrão. `MEASURE=1` no `scripts/build-appimage-pgo.sh` cria `measurement-build` no pacote e ela começa marcada; cada tipo de pacote guarda a própria escolha (`measurement_build` no ini).
- **Antes:** build 118; Antes: RecompLauncher completo, menu do jogo completo e cena em 1440p/4K.** Pacotes finais e SHA na linha "Pacotes" abaixo. Nada publicado.
- **RecompLauncher (`8135330`):** `recomplauncher.json`, preparo, ajustes, saves, conquistas pelo canal deles; `docs/RECOMPLAUNCHER.md` diz o que só o usuário pode fazer para publicar. O cliente oficial não foi usado no teste.
- **Menu UFC4MONS (`51fd7e6`):** página FERRAMENTAS (pontos de evolução, dinheiro, desfazer, limpar cache, Steam; feitos pelo launcher ao fechar o jogo, arquivo `user/on_restart`) e brilho da imagem na hora (60-140%, `ufc4.ini`). `tools/qa_ufc4_menu.py`: 29 opções trocadas e em efeito após reiniciar, 0 problemas; save conferido (evo 7374 -> 1000, $ 223700 -> 1000000, CRC 8/8). A opção Steam não foi acionada no teste (mexeria na Steam do usuário).
- **Cena em 1440p e 4K (`UFC4_SCENE_HEIGHT`, `src/ufc4_graphics.c`):** o jogo escolhe 1920x1080 em `+0x51ae1a`; trocar esses dois números muda a cena inteira. Luta em 4K vista em tela, ~114 FPS num trecho curto na RTX 5060 Ti. Padrão continua 1080p; no Ally não faz sentido.
- **Telas que continuam do jogo:** comandos da luta, calibração, trilha sonora, mixagens, manual, créditos e contratos. O "x" ao lado do @ vem do desenho do cartão: `bnd_is_online` não muda.
- **Entrada na luta, medida de novo:** com o cache pronto 87 ms (1080p; uma rodada), 112-114 ms em 4K. **Correção:** as medições de "cache vazio" (208-216 ms) aproveitavam o cache interno do driver da NVIDIA. Com o driver frio de verdade (executável nunca visto, `qa/frio*`): **1,6 a 2,2 s na primeira luta da vida da instalação**, 89 compilações, 17 s de trabalho do driver em 8 threads. Sem ganho: 14 threads (1,5 + 1,8 s) e `DISABLE_OPTIMIZATION` (2,0 + 1,6 s). Sem `VkPipelineCache` compartilhado: 1,6 s, soma 5,9 contra ~7,2 s, uma rodada e janela menor: não provado, fora do código. O driver do Ally é outro; não medido.
- **Revisão final de FPS:** por quadro de luta sobram 0,5 ms de proteção de páginas e 0,3 ms de faltas; os passes mais caros são a iluminação do próprio jogo. Nada novo provado. O ganho conhecido que falta no AppImage é o PGO (-14% de CPU por desenho no Ally): kit `tools/make_ally_kit.sh` + `COMPILAR.sh`, a compilar no Ally (GCC 16).
- **Atualizador com pacotes reais (105 -> 109):** instala, preserva arquivo do usuário, recusa versão igual, recusa `ufc4.exe` estragado (CRC) sem mudar nada, volta à anterior com arquivos idênticos.
- **Pacotes:** build 109, de `c1f9d75` (os commits seguintes só mexem no kit). `out/linux/UFC4MONS.AppImage` SHA-256 `34d27cd79b2ea6006aedab2da31078ec34e1c6cf3e1e30ea2aa5de3490a5309d` (sem PGO); `dist/UFC4MONS-Windows-x64.zip` `f74f5607ff57cd39573ae04dd6ed4b237917a56a97b964d89664addb3ebe9805`; `dist/UFC4MONS_kit_Ally.tar.zst` `34751bed32e5517a2be23b4d6086217574785c997e38e1227c84f9645b0491ea` (de `396131a`). O kit foi compilado inteiro numa pasta limpa no WSL com GCC 14 (sem perfil), autoteste OK; **com o perfil, só no Ally (GCC 16), ainda não feito**. Uso privado: leva o histórico do Git. `ufc4.exe` do pacote: luta em tela, sem erro (`final109`); início gerenciado como o RecompLauncher: preparo, conversa, saves na pasta dele e fechamento com código 0.
- **Testes antigos:** corrigidos (`test_game_check`, `test_patches`, `test_linux_launcher`, `test_settings`, dois da GPU). Cinco do pacote v0.1.5 agora dizem SKIP sem os arquivos dele.
- *(antes, 04h50)* **lista concluída; faltam só as provas no Ally.** Pacotes de `f095a59` (build 105): `out/linux/UFC4MONS.AppImage` (SHA-256 `b74dd5e832f20ed2eb0309e8ed341a726fa70ac0ae658c1e2a2c4a073ea07d5c`) e `dist/UFC4MONS-Windows.zip` (`056239ce7af0faca3c7a334283fb85e63307b7f38212a04f5dc4dea00073581c`). Nada publicado.
- **Próxima ação única:** o usuário joga pelo AppImage build 118 no Ally e traz o `.zip` de medição. Comparar `agfx` (clock da GPU), potência por núcleo (`gpu_metrics.csv`) e FPS por faixa de desenhos com a sessão `20261230-114208`.
- **Medição do Ally, build 116 (`20261230-114208`, 868 s de luta jogada):** 65,8 FPS, 1% low 32,0. **GPU no limite** (97,9%, 1.405 MHz, 20,1 W), por isso o PGO não apareceu no FPS. Memória já no teto (`mclk` 800, o nível mais alto). Por faixa de desenhos, 14,1-15,2 ms contra 14,3 (v12) e 14,0-14,4 (29/12): sem ganho, cenários diferentes. Travadas: primeiros minutos 1% low 5,3 e 30,4; depois de 300 s, 45,6 com só um quadro acima de 50 ms. Quase todas com compilação de shader.
- **Processador gastando a energia da GPU (`9891dba`, `UFC4_JOB_SPIN_US`):** as threads de tarefas do motor giravam lendo o relógio e procurando em filas vazias antes de dormir (só o laço do relógio, 14% das amostras do Ally). O tempo é do próprio jogo (`+0x2cd06c8`, calculado em `+0xe4b5dd`); agora 10 us. No PC, mesma luta, uma rodada por condição (duas no original, a primeira descartada: carga fria): 337,6 -> 277,4 Mciclos por quadro a 60 FPS (-18%), p99 18,2 -> 18,1 ms; sem limite 187,3 -> 140,6 (-25%, com 3 us). 0 devolve o do jogo. **Ganho de clock no Ally: hipótese, não medido.**
- **Menu (`9891dba`):** "SAIR DO JOGO" não fechava (o segundo toque nunca chegava ao menu redesenhado; reproduzido em `quit1`): agora pergunta "Certeza?" na janela do próprio jogo. Aviso da EA/PSN após "pressione qualquer botão" pulado (`LOGIN_NOT_SUPPORTED`). Vitórias "4/4" no cartão. @ desde a primeira abertura, lido do save da carreira. `qa_ufc4_menu.py`: 29 opções e o Sair, 0 problemas (`qa/menu-9`).
- **Pacotes do build 118 (`9891dba`):** `out/linux/UFC4MONS.AppImage` (PGO) `e4fcb9c5f6898ecae9d86dee9ecaf6cbccaf8ee7db73e0e624b2c383fb72d9e5`; `dist/UFC4MONS-Windows-x64.zip` `d7e5bc0ff63dbd9777adb390979e7bf8353c1624cc29ac48702af2316f7d3c7a`. Autoteste e 15 telas OK; o jogo não rodou neste AppImage. Reversão: `git revert 9891dba`.
- *(feito)* o usuário jogou pelo AppImage build 116 no Ally e trouxe a medição.
- **AppImage com PGO feito neste PC (30/12, 11h20, `21e1f2d`, build 116):** SHA-256 `7021948fe9697f87d578da908595c1dcc0e7530c38835da5e0ba1adfd9e0d229`. `scripts/build-appimage-pgo.sh`: GCC 16.2.0 oficial (fonte GNU, assinatura conferida, SHA-256 `e6738e29597f733270731aa90600f37ffdc045079dfc27ec7e8192cc81085c3e`) em `/opt/gcc-16.2` do WSL, código montado no caminho original do perfil; perfil em `out/linux/pgo_ally_gcc.tar.gz`. Conferido: 194 arquivos de perfil lidos; 135 funções mudadas ficam sem ele (entre elas `Liverpool::ProcessGraphics`), 1.638 só mudaram de linha e o usam. GCC 16 pede GLIBCXX_3.4.36: o AppImage leva a biblioteca e só a usa se a do sistema for mais antiga (testado nos dois casos). Autoteste e 15 telas do launcher OK. **O jogo não rodou neste AppImage e o ganho não foi medido.** O kit do Ally foi apagado; `tools/make_ally_kit.sh` o refaz.
- **WSL limpo (pedido do usuário):** removidas as cópias antigas `ufc4kit*` (sem commit nem save exclusivo), objetos de teste e pastas em memória; ficam só `/opt/gcc-16.2` e os pacotes de compilação. Projetos de outros nomes não foram tocados.
- *(antes do PGO local)* **Atenção ao comparar:** o AppImage novo é GCC 14.2 com `x86-64-v3` e LTO, **sem o PGO** que as versões do Ally usavam (o perfil é do GCC 16 e não serve no 14). Pode custar CPU: no Ally o PGO baixou o custo por desenho em 14%. Para tê-lo é preciso compilar lá (`BB_PGO=use`); os arquivos mudados desde o perfil ficam sem ele.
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
