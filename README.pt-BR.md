# UFC4MONS: EA SPORTS UFC 4 no PC, Windows e Linux

[English](README.md) · **Português (Brasil)** · [Español](README.es.md)

### O UFC 4 do PS4 rodando nativo no Windows, no Linux e no ROG Ally

[**Baixar**](https://github.com/monscriser/UFC4MONS/releases/latest) · [Site do projeto](https://monscriser.github.io/UFC4MONS/pt-br/) · [Relatar um problema](https://github.com/monscriser/UFC4MONS/issues)

<p align="center">
  <img src="docs/img/banner.jpg" width="100%" alt="UFC4MONS">
</p>

**UFC4MONS** é um projeto não oficial que roda a versão de PS4 do EA SPORTS UFC 4 como programa nativo de PC. Ele parte do [UFC4 Native Plus](https://github.com/abdullah-tech7/UFC4-Native-Plus) e acrescenta um menu próprio dentro do jogo, um launcher completo, shaders preparados antes da luta e muito trabalho para gastar menos processador e menos placa de vídeo.

> 🎯 **Foco principal: o ROG Ally.** Cada mudança de desempenho é medida no portátil, a 20 W e com gráficos no alto. O PC com Windows também funciona.
>
> O jogo não vem aqui. Você precisa da sua própria cópia extraída: CUSA14209 ou CUSA14204, versão 28.00.

<p align="center">
  <img src="docs/img/1.0/launcher-home.pt-BR.jpg" width="49%" alt="Launcher: Início">
  <img src="docs/img/home.jpg" width="49%" alt="Menu principal do UFC 4 com o item UFC4MONS">
</p>
<p align="center">
  <img src="docs/img/walkout.jpg" width="49%" alt="Entrada do lutador na arena">
  <img src="docs/img/fight.jpg" width="49%" alt="Troca de golpes no primeiro round">
</p>
<p align="center"><sub>Início · Tela inicial com a carreira · Entrada · Luta</sub></p>

## Destaques

- **ROG Ally a 20 W, gráficos no alto: 91,6 FPS em 720p e 69,2 em 1080p**, em média, só o tempo de luta.
- **Menu UFC4MONS dentro do próprio jogo**, no lugar do modo online: imagem, controles, áudio, conquistas e cheats, com o visual do UFC 4.
- **Shaders preparados antes da luta**, com o progresso na tela, ou direto pelo launcher, sem abrir o jogo.
- **Launcher completo** em português, inglês e espanhol, para mouse, toque e controle.
- **De 540p a 4K**, com SMAA, FXAA, MSAA, filtro de textura até 16x e FPS sem limite.
- **28 conquistas offline**, editor de save com cópias automáticas e importação do shadPS4 e do UFC4 Native.

## Desempenho

**Partidas reais em um ROG Ally (Z1 Extreme, 16 GB, CachyOS) a 20 W**, com sombras, plateia e efeitos ligados, sem limite de FPS, sem FSR e sem frame generation. Conta só o tempo de luta.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/img/1.0/ally.pt-BR.dark.svg">
  <img src="docs/img/1.0/ally.pt-BR.light.svg" alt="ROG Ally a 20 W: FPS na luta">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/img/1.0/ally-builds.pt-BR.dark.svg">
  <img src="docs/img/1.0/ally-builds.pt-BR.light.svg" alt="ROG Ally a 20 W: o mesmo peso de cena, um dia depois">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/img/1.0/pc.pt-BR.dark.svg">
  <img src="docs/img/1.0/pc.pt-BR.light.svg" alt="No PC: cada correção, antes e depois">
</picture>

<details>
<summary><b>Todos os números do Ally: consumo, uso da placa, memória e temperatura</b></summary>

| Na luta | 720p | 1080p |
| --- | --- | --- |
| Média na luta | 91,6 FPS | 69,2 FPS |
| 1% piores | 58,8 FPS | 48,6 FPS |
| Consumo medido | 20,0 W | 20,0 W |
| Uso da GPU | 94 % | 99 % |
| Clock da GPU | 1.506 MHz | 1.471 MHz |
| Threads de CPU ocupadas | 5,7 / 16 | 4,6 / 16 |
| RAM do jogo | 5,2 GB | 5,1 GB |
| Memória de vídeo | 2,9 GB | 2,9 GB |
| Temperatura da GPU | 62 °C | 61 °C |

</details>

- A pior parada foi de 34 ms em 720p e de 108 ms em 1080p. Contando também seleção, entrada e cena final, o 1% pior é de 51,6 e 36,3 FPS.
- As partidas foram jogadas, não repetidas: a comparação entre as builds é uma indicação. Ficaram de fora faixas com menos de um minuto; na mais pesada, com 11 s, a média caiu de 50,6 para 48,0.
- Em 1080p o limite é a placa de vídeo. Os ganhos do PC não se repetem iguais no Ally.

## Dentro do jogo

<p align="center">
  <img src="docs/img/1.0/menu-visual.jpg" width="49%" alt="Página Visual do menu UFC4MONS">
  <img src="docs/img/1.0/menu-cheats.jpg" width="49%" alt="Página Cheats do menu UFC4MONS">
</p>
<p align="center">
  <img src="docs/img/1.0/select.jpg" width="49%" alt="Escolha de lutador">
  <img src="docs/img/1.0/shaders.jpg" width="49%" alt="Tela de título com os shaders prontos">
</p>
<p align="center">
  <img src="docs/img/kick.jpg" width="32%" alt="Chute no corpo">
  <img src="docs/img/corner.jpg" width="32%" alt="Lutador no octógono">
  <img src="docs/img/arena_lights.jpg" width="32%" alt="Luzes da arena">
</p>
<p align="center"><sub>Página Visual · Página Cheats · Escolha de lutador · Shaders prontos na abertura · Chute no corpo · Apresentação · Arena</sub></p>

## Launcher

<p align="center">
  <img src="docs/img/1.0/launcher-graphics.pt-BR.jpg" width="49%" alt="Launcher: Gráficos">
  <img src="docs/img/1.0/launcher-performance.pt-BR.jpg" width="49%" alt="Launcher: Desempenho">
</p>
<p align="center">
  <img src="docs/img/1.0/launcher-cheats.pt-BR.jpg" width="49%" alt="Launcher: Cheats e editor de save">
  <img src="docs/img/1.0/launcher-trophies.pt-BR.jpg" width="49%" alt="Launcher: Troféus">
</p>
<p align="center"><sub>Gráficos · Desempenho · Cheats e editor de save · Troféus</sub></p>

## Visão rápida

| Recurso | Como está |
| --- | --- |
| **Windows** | Windows 11, em zip: extraia e abra |
| **Linux** | AppImage; ROG Ally no modo de jogo da Steam |
| **Edições** | CUSA14209 testada; CUSA14204 aceita, ainda sem teste com o jogo |
| **Resolução** | 540p, 720p, 900p, 1080p, 1440p e 4K, em uma opção só |
| **Imagem** | SMAA, FXAA, MSAA 2x/4x; filtro de textura 2x a 16x; brilho |
| **Efeitos** | Sombras, plateia, brilho das luzes, desfoque, granulado e bordas escuras, um a um ou por nível |
| **FPS** | Sem limite, 60 ou 30, com contador opcional |
| **Shaders** | Montados uma vez para a sua placa, com progresso na tela |
| **Saves** | 5 cópias automáticas, exportar, importar e editor da Carreira |
| **Conquistas** | 28, offline, com aviso e som |
| **Controles** | Xbox, DualSense, DualShock 4 e ROG Ally; dois jogadores; teclado e mouse |
| **Steam** | Atalho criado pelo launcher, com capa, banner, fundo, logo e ícone |
| **RecompLauncher** | Arquivo de integração no pacote: preparo, ajustes, saves e conquistas |
| **Fora do projeto** | Frame generation e instalador de PKG |

## Tudo o que já foi feito

### Desempenho

- O jogo copiava dados para páginas usadas pela placa e parava o quadro esperando por ela. Agora a cópia é feita direto: no PC, de 113,7 para 143,8 FPS na luta e de 62,6 para 82,1 no 1% pior (3 rodadas de 120 s).
- A thread de desenhos espera só a cópia que contém os bytes de que precisa, achada pelo endereço: de 160,2 para 191,7 FPS no PC, em 720p. No Ally, essa procura caiu de 8,7% para 2,7% do tempo da thread em 720p.
- Escritas do jogo ao lado de dados da placa não param mais a imagem: na seleção de lutadores no PC, as esperas acima de 2 ms caíram de 795 para 44 a cada 10 s.
- As tarefas do jogo que giravam sem trabalho agora dormem antes: 18% menos ciclos de processador por quadro a 60 FPS (PC).
- Linux: a vigia de memória deixou de custar 129 µs por escrita e passou a 6,8 µs (teste isolado).
- Linux: compilação guiada por um perfil gravado no próprio Ally, com 14% menos processador por desenho.
- Placas AMD: leituras de memória feitas inteiras, 49% menos leituras na luta pela estimativa do compilador.
- A suavização grava direto na imagem final e usa a precisão do próprio jogo; texturas sobem em lotes; o cache do driver é salvo aos poucos.

### Shaders e travadas

- Lista própria de 699 shaders, coletada jogando. Ela só traz identificações, sem código do jogo: cada máquina monta os seus.
- Travada ao entrar na primeira luta, no PC e sem cache: de 1.534 a 1.638 ms para 64 a 191 ms.
- Shaders novos são traduzidos antes da hora em várias threads, e a primeira abertura mostra o progresso.
- **Preparar shaders** no launcher lê os arquivos do jogo sem executá-lo, com barra de progresso, e pode ser interrompido.

### Imagem

- Uma resolução só para a cena e a janela, de 540p a 4K. O padrão é 1080p real.
- SMAA por padrão, com FXAA e MSAA 2x/4x; filtro de textura desligado, 2x, 4x, 8x ou 16x.
- Níveis Alto, Médio e Baixo, ou cada efeito por conta própria, além do brilho da imagem.

### Menu dentro do jogo

- A entrada **UFC4MONS** ocupa o lugar do modo online, com as páginas Visual, Controles, Áudio, Jogo, Conquistas e Cheats.
- O que muda na hora muda na hora; o que precisa reiniciar pergunta se é agora ou depois e volta direto para o jogo.
- A tela inicial alterna conquistas e carreira: seu lutador, vitórias, próxima luta e o @ dele.
- **Sair do jogo** no menu principal, com confirmação.
- Troca de lutador na seleção em 398 ms, antes 865 ms (PC).

### Launcher

- Escolha a pasta e ele prepara tudo sozinho. Sua cópia do jogo só é lida, nunca alterada.
- Sete abas: Início, Gráficos, Desempenho, Troféus, Cheats, Controles e Sistema.
- Fecha quando o jogo abre e volta se algo der errado, com o motivo e um relatório em Downloads, sem seu nome nem seu save.
- Atualiza pelo pacote baixado, confere antes e volta à versão anterior se falhar.
- Registro de desempenho opcional, desligado por padrão: gera um zip em Downloads, sem vídeo.

### Saves e cheats

- Cópia automática ao abrir e ao fechar o jogo, quando o save mudou. Ficam as 5 últimas.
- Um botão importa saves do shadPS4, do UFC4 Native ou de um arquivo exportado, e mostra lutador e data antes.
- Editor da Carreira: pontos de evolução e dinheiro, com cópia antes de gravar.
- Liberar lutadores e itens da loja, pular o vídeo de abertura e pular a entrada dos lutadores. Tudo desligado por padrão.

### Conquistas e controles

- 28 conquistas guardadas no seu aparelho, com aviso e som; as que dependiam dos servidores têm equivalente offline.
- Ícones de Xbox ou PlayStation dentro do jogo, vibração e segundo jogador ao apertar um botão no outro controle.
- Teclado, e o mouse no lugar dos analógicos.

### Corrigido

- Pele verde, roxa ou listrada na escolha de lutador.
- Avisos de servidor e a mensagem da Carreira que voltava depois do treino.
- Botões de minimizar e fechar duplicados no launcher.
- Cópias de texturas e estabilidade do renderizador, com correções trazidas do shadPS4 e de outros ports.
- Pastas com nomes em russo, chinês, japonês ou coreano aparecem certas no launcher.

## Linha do tempo

```
25/12 ── medição automática de lutas no Windows · primeiras comparações de 120 s
28/12 ── cache de pipelines do driver · conquistas offline · primeiro launcher · correções do shadPS4 e do port de UFC 3
29/12 ── 1080p real · SMAA, FXAA e MSAA · cópias sem parar o quadro · launcher por controle e toque · CUSA14204
30/12 ── menu UFC4MONS dentro do jogo · RecompLauncher · perfil do Ally na compilação · shaders antes da luta
30/12 ── 540p e 720p · pele dos lutadores corrigida · saves do shadPS4 · relatório de erro · seleção mais rápida
31/12 ── shaders sem abrir o jogo · esperas da thread de desenhos cortadas · resolução única
1.0.0 ── primeira versão pública
```

## Como instalar

1. Baixe [`UFC4MONS-Windows-x64.zip`](https://github.com/monscriser/UFC4MONS/releases/latest/download/UFC4MONS-Windows-x64.zip) ou [`UFC4MONS-Linux-x64.AppImage`](https://github.com/monscriser/UFC4MONS/releases/latest/download/UFC4MONS-Linux-x64.AppImage).
2. **Windows:** extraia o zip em uma pasta própria e abra `launcher.exe`.<br>**Linux e ROG Ally:** permita executar o AppImage (`chmod +x UFC4MONS*.AppImage`) e abra.
3. Aponte para a pasta da **sua** cópia, a que tem `eboot.bin` e `sce_sys`. O preparo é automático.
4. Opcional: em **Sistema**, prepare os shaders e crie o atalho da Steam. Depois, **Jogar**.

O botão **Download ZIP** do GitHub baixa o código, não o programa pronto.

## Requisitos

**Mínimo estimado.** Conta feita a partir do ROG Ally para uma média perto de 60 FPS na luta, em 720p e gráficos no alto. É estimativa: fora a Radeon 780M do Ally, nada desta lista foi testado.

|   |   |
| --- | --- |
| **Jogo** | A sua cópia de PS4 extraída. Nenhum arquivo do jogo vem aqui. |
| **Processador** | 6 núcleos e 12 threads com AVX2, como Ryzen 5 3600 ou Core i5-10400. |
| **Placa de vídeo** | Vulkan 1.3 e 4 GB, como GeForce GTX 1650 ou Radeon RX 6400. Integrada: Radeon 780M. |
| **Memória** | 16 GB de RAM. |
| **Disco** | SSD com 35 GB livres, contando os 30 GB do jogo extraído. |
| **Sistema** | Windows 11, ou Linux com glibc 2.38 ou mais novo. |

**Onde já rodou**

|   |   |
| --- | --- |
| **Portátil** | ROG Ally: Ryzen Z1 Extreme, Radeon 780M, 16 GB, CachyOS. |
| **PC** | GeForce RTX 5060 Ti, Windows 11. |
| **Memória** | No Ally o jogo usa cerca de 5 GB de RAM e 3 GB de vídeo. |

## Limitações conhecidas

- As cenas de entrada são mais pesadas que a luta e ficam abaixo de 60 FPS no Ally.
- A edição CUSA14204 é aceita, mas ainda não foi testada com o jogo.
- O modo online não funciona.
- Trocar a resolução pede reinício do jogo.
- As telas de comandos, calibração, trilha sonora e créditos continuam sendo as do jogo.

## Compilar a partir do código

Windows e Linux são compilados no Linux ou no WSL. Clone com os submódulos: `git clone --recursive`.

|   |   |
| --- | --- |
| **Windows** | `bash scripts/build-windows.sh`, `python tools/package_ufc4mons_windows.py --strip --zip` |
| **Linux** | `bash scripts/build-appimage-ufc4mons.sh` |
| **Testes** | `tests/`, `tools/qa_ufc4_*.py` |

### O que há em cada pasta

| Pasta | Conteúdo |
| --- | --- |
| `launcher/ufc4mons/` | Launcher, textos nos três idiomas e lista de shaders |
| `src/` | Runtime que executa o jogo, menu dentro do jogo, controles e conquistas |
| `gpu/` | Renderizador Vulkan e tradução de shaders |
| `tools/` | Saves, atualização, medição, testes dentro do jogo e geração desta página |
| `scripts/`, `packaging/` | Compilação e pacotes |
| `docs/` | Integração com o RecompLauncher, imagens e gráficos |
| `tests/` | Testes automáticos |

## Relatar um problema

Abra uma [issue](https://github.com/monscriser/UFC4MONS/issues) com a versão, o aparelho, o sistema, a placa e o driver, a cena e os passos. Se o jogo fechou sozinho, anexe o `UFC4MONS-erro-*.zip` que o launcher deixou em Downloads. Nunca envie arquivos do jogo.

## Créditos e licenças

Obrigado às pessoas e aos projetos que deram a base, as ideias e as ferramentas:

**A base**

- [UFC4 Native Plus](https://github.com/abdullah-tech7/UFC4-Native-Plus): abdullah-tech7. O código de onde o UFC4MONS partiu, com as duas edições e o desbloqueio de itens.
- [UFC4-PC-Port](https://github.com/schans-arg/UFC4-PC-Port): schans-arg. O port original do UFC 4 para PC.
- SacredFire / bbport: T3CHNOLOG1C. O runtime que executa o jogo de PS4 como programa nativo.
- [shadPS4](https://github.com/shadps4-emu/shadPS4): Renderizador Vulkan, tradução de shaders e caches de textura e de memória.
- [UFC 3 PS4 Port](https://github.com/GNSB/UFC-3-PS4-PORT-LINUX-WINDOWS): GNSB. Renderizador integrado, leituras adiadas e cache de pipelines do driver.

**Ideias e correções adaptadas**

- [UFC-4-PS4-PORT-LINUX](https://github.com/cgodoi/UFC-4-PS4-PORT-LINUX): cgodoi. Esperas do temporizador sem gastar processador e estado de ponto flutuante do console.
- [PORTHEON](https://github.com/XAndromedaXR/PORTHEON): XAndromedaXR. Origem do ajuste de ponto flutuante e referência de uso.
- [UFC4-Native-SteamDeck](https://github.com/DiM3NT0R/UFC4-Native-SteamDeck): DiM3NT0R. Hipóteses para processadores AMD com vídeo integrado.
- [GOW3 Rehooked](https://github.com/cuesta4/GOW3rehooked): cuesta4. O menu do projeto dentro do menu do jogo, troféus, AppImage e estudo de desempenho.
- [bloodborne_pc](https://github.com/deadinside28/bloodborne_pc): deadinside28. Desenho em etapas, gravação em várias threads e método de medição.
- [UFC3MONS](https://github.com/monscriser/UFC3MONS): Launcher, divisão de tarefas entre os núcleos e o jeito desta página.
- [RecompLauncher](https://github.com/elripalda/RecompLauncher): elripalda. Instalação, conquistas e saves pelo launcher da comunidade.

**Ports que estudamos**

[ps4_core](https://github.com/HayatoG/ps4_core) · [tlou_pc](https://github.com/HayatoG/tlou_pc) · [tlou-remastered-pc](https://github.com/ravencaio/tlou-remastered-pc) · [gow3_pc](https://github.com/marcussacana/gow3_pc) · GOW3 Linux · [SpartanPort](https://github.com/FelipePrado0/SpartanPort) · [bloodborne-runtime](https://github.com/bloodborne-native/bloodborne-runtime) · [bloodborne-recomp](https://github.com/bloodborne-native/bloodborne-recomp) · [bloodborne_linux](https://github.com/ayozetr/bloodborne_linux) · [shadPS4 Bloodborne DLSS FSR](https://github.com/eFMann/shadPS4-Bloodborne-DLSS-FSR) · [CTR-NitroFueled-PC](https://github.com/GetLostIn/CTR-NitroFueled-PC) · [uncharted_pc](https://github.com/Supermedo/uncharted_pc) · [Uncharted Collection PC port](https://github.com/bc160201983/Uncharted-The-Nathan-Drake-Collection-PC-port) · [driveclub-recomp](https://github.com/overkilllabs3/driveclub-recomp) · [NHL 21 PS4 Port](https://github.com/thegh0sts/NHL-21-PS4-PORT) · [PS4Recomp](https://github.com/wie-project/PS4Recomp)

**Bibliotecas e ferramentas**

- [AMD FidelityFX](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK): nitidez e escala de imagem.
- [SMAA](https://github.com/iryoku/smaa): suavização padrão.
- [Dear ImGui](https://github.com/ocornut/imgui): interface do launcher.
- [SDL](https://github.com/libsdl-org/SDL): janela, controles e som.
- [Vulkan Memory Allocator](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator): memória da placa.
- [sirit](https://github.com/shadps4-emu/sirit): escrita de shaders SPIR-V.
- [xbyak](https://github.com/herumi/xbyak): geração de código.
- [Zydis](https://github.com/zyantific/zydis): leitura de instruções.
- [LibAtrac9](https://github.com/Thealexbarney/LibAtrac9): áudio do console.
- [minimp3](https://github.com/lieff/minimp3): áudio MP3.
- Boost, fmt, miniz, robin-map, magic_enum, xxHash, half: peças que sustentam o resto.
- [Mesa RADV](https://docs.mesa3d.org/drivers/radv.html): driver Vulkan do Ally e o compilador usado nas estimativas.
- [CachyOS](https://cachyos.org/): sistema dos testes no ROG Ally.
- [GCC](https://gcc.gnu.org/): compilação guiada por perfil no Linux.
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw): compilação para Windows.
- [XERJ](https://xerj.org/): busca local de código.
- [Barlow](https://github.com/jpt/barlow): fonte do launcher e desta página.
- Mano Edits: desenho desta página, com lições do @jorgedaweb e guias de Emil Kowalski e Impeccable.

O código segue a [GPL-2.0](LICENSE), como os projetos de onde ele vem. Cada componente mantém a própria licença: veja os [avisos de terceiros](THIRD_PARTY_NOTICES.md).

O UFC4MONS é um projeto da comunidade, sem ligação com a Electronic Arts, o UFC ou a Sony, nem aprovado por eles. Nomes, marcas, artes e conteúdo do jogo pertencem aos seus donos, e este repositório não concede licença sobre eles.

---

<h2 align="center">🎆 Feliz 2027 🥊</h2>

<p align="center">Que o ano novo te encontre de guarda alta e coração leve. Que toda queda vire história, que todo round difícil acabe, e que sempre tenha alguém bom no seu córner.</p>
<p align="center">Obrigado a quem testou, reportou, ensinou e abriu o próprio código. Este projeto é de vocês também.</p>
<p align="center"><b>Feliz Ano Novo. UFC4MONS.</b></p>
