# EA SPORTS UFC 4 - UFC4MONS

[English](README.md) · **Português (Brasil)** · [Español](README.es.md)

### Projeto experimental e nativo para Windows e Linux, medido no ROG Ally

<p align="center">
  <img src="docs/img/banner.jpg" width="100%" alt="UFC4MONS">
</p>

> 🎯 **Foco principal: o ROG Ally.** O UFC4MONS é feito primeiro para o portátil: cada mudança de desempenho é medida nele, em 1080p nativo e 20 W. O PC com Windows também funciona.

**UFC4MONS** roda a versão de PS4 do EA SPORTS UFC 4 como programa nativo no Windows e no Linux. Ele parte do [UFC4 Native Plus](https://github.com/abdullah-tech7/UFC4-Native-Plus) e soma um menu dentro do próprio jogo, um launcher, shaders preparados antes da luta e muito trabalho para gastar menos processador e menos placa de vídeo. É um projeto não oficial, e **nenhum arquivo do jogo vem aqui**: você precisa da sua própria cópia.

[Baixar](https://github.com/monscriser/UFC4MONS/releases) · [Site do projeto](https://monscriser.github.io/UFC4MONS/pt-br/) · [Relatar um problema](https://github.com/monscriser/UFC4MONS/issues)

<p align="center">
  <img src="docs/img/home.jpg" width="49%" alt="Menu principal do UFC 4 com o item UFC4MONS selecionado">
  <img src="docs/img/launcher-cheats.pt-BR.jpg" width="49%" alt="Launcher do UFC4MONS">
</p>
<p align="center">
  <img src="docs/img/walkout.jpg" width="49%" alt="Entrada do lutador na arena">
  <img src="docs/img/kick.jpg" width="49%" alt="Chute no corpo, primeiro round">
</p>
<p align="center"><sub>Menu UFC4MONS dentro do jogo · Launcher · Entrada na arena · Luta. Capturas reais em 1920×1080.</sub></p>

## Visão rápida

| Recurso | Como está |
| --- | --- |
| Sistemas | Windows 11 (zip) e Linux (AppImage); ROG Ally no modo de jogo da Steam |
| Edições | CUSA14209, testada; CUSA14204, aceita e ainda não testada com o jogo. Versão 28.00 |
| Imagem | Resolução em 540p, 720p, 900p, 1080p, 1440p ou 4K; SMAA, FXAA, MSAA 2x/4x; filtro de textura até 16x; brilho |
| Efeitos | Sombras, plateia, brilho das luzes, desfoque, granulado e bordas escuras, um a um ou por nível |
| FPS | Sem limite, 60 ou 30. A luta mantém a velocidade em qualquer um |
| Shaders | Montados na primeira abertura, com progresso na tela, a partir de uma lista sem código do jogo |
| Menu no jogo | Aba UFC4MONS no menu principal: visual, controles, áudio, jogo, conquistas e cheats |
| Cheats e save | Pontos de evolução, dinheiro, lutadores liberados, pulo da abertura e da entrada dos lutadores, cópia e restauração do save |
| Conquistas | Lista offline com aviso e som |
| Controles | Ícones de Xbox ou PlayStation, dois jogadores, vibração, teclado e mouse como analógicos |
| Steam | Atalho com capa, banner, fundo, logo e ícone |
| RecompLauncher | Compatível, com ajustes, saves e conquistas |
| Fora do projeto | Frame generation e instalador de PKG |
| Arquivos do jogo | Não incluídos |

## Desempenho

**Testado no ROG Ally em 1080p e 720p, gráficos no alto.** Ryzen Z1 Extreme e 16 GB, CachyOS, sombras, plateia e efeitos ligados, sem limite de FPS, sem FSR e sem frame generation. Build 163 a 20 W, só o tempo de luta.

| Na luta | 1080p | 720p |
| --- | --- | --- |
| Média na luta | 69,2 FPS | 91,6 FPS |
| 1% piores | 48,6 FPS | 58,8 FPS |
| Consumo medido | 20,0 W | 20,0 W |
| Uso da GPU | 99 % | 94 % |
| Clock da GPU | 1.471 MHz | 1.506 MHz |
| Threads de CPU ocupadas | 4,6 / 16 | 5,7 / 16 |
| RAM do jogo | 5,1 GB | 5,2 GB |
| Memória de vídeo | 2,9 GB | 2,9 GB |
| Temperatura da GPU | 61 °C | 62 °C |

### Os mesmos 20 W, da build 116 para a 123

| Desenhos por quadro | Build 116 | Build 123 | Diferença |
| --- | --- | --- | --- |
| 500 a 749 | 69,4 FPS | 73,9 FPS | +6,5% |
| 750 a 999 | 66,5 FPS | 68,4 FPS | +2,9% |
| 1000 a 1249 | 62,8 FPS | 66,6 FPS | +6,1% |
| 1250 a 1499 | 58,4 FPS | 64,1 FPS | +9,8% |

- As partidas foram jogadas, não repetidas: a comparação por faixa de desenhos serve para igualar o peso das cenas, e ainda assim é uma indicação.
- Ficaram de fora as faixas com menos de um minuto de amostra. Na mais pesada, com 11 segundos, a média caiu de 50,6 para 48,0.
- São 253 s de luta em 1080p e 626 s em 720p, em partidas diferentes, com replays e intervalos. A pior parada foi de 108 ms em 1080p e de 34 ms em 720p. Contando também seleção, entrada e cena final, o 1% pior é de 36,3 e 51,6 FPS.
- Em 1080p o limite é a placa de vídeo. Subir de 20 W para 25 W, na build 123, rendeu de 2% a 13%, conforme a cena.

## O que melhoramos

### Desempenho
- Travada ao entrar na luta pela primeira vez (PC, sem cache): de 1.534 a 1.638 ms para 64 a 191 ms.
- Cópias do próprio jogo que paravam o quadro esperando a placa: de 113,7 para 143,8 FPS na luta e de 62,6 para 82,1 no 1% pior (PC, 3 rodadas de 120 s).
- Escritas em memória vigiada no Linux: de 129 para 6,8 µs cada (teste isolado).
- Tarefas do jogo que giravam sem trabalho: 18% menos ciclos de processador por quadro a 60 FPS (PC).
- Compilação guiada por perfil no Linux, com o perfil do próprio Ally: 14% menos processador por desenho.
- Leituras de memória da placa AMD feitas inteiras: 49% menos leituras na luta, pela estimativa do compilador.
- Suavização gravada direto na imagem final, sem uma cópia no caminho.

### Dentro do jogo
- Menu UFC4MONS no lugar do modo online, no desenho do jogo e em português, inglês e espanhol.
- Escolha de lutador mais rápida: de 865 para 498 ms.
- Lutador da carreira na tela inicial, com vitórias, próxima luta e o @ dele.
- Avisos de servidor fora do caminho, inclusive o que voltava depois do treino.
- Opção de pular o vídeo de abertura e, à parte, a entrada dos lutadores.

### Launcher
- Prepara o jogo sozinho ao escolher a pasta.
- Prepara os shaders sem abrir o jogo.
- Importa o save do shadPS4 ou do UFC4NATIVE.
- Se o jogo fechar por erro, guarda um relatório em Downloads, sem nome nem save.
- Funciona com mouse, toque e controle.
- Fecha ao abrir o jogo; "Reiniciar agora" volta direto para ele.
- Atualiza pelo pacote baixado, confere antes e volta à versão anterior se algo falhar.
- Registro de desempenho opcional, desligado por padrão, sem vídeo.

## Requisitos

### Mínimo estimado

Conta feita a partir do ROG Ally para uma média perto de 60 FPS na luta, em 720p e gráficos no alto. É estimativa: fora a Radeon 780M do Ally, nada desta lista foi testado.

|  |  |
| --- | --- |
| **Jogo** | A sua cópia de PS4 extraída. Nenhum arquivo do jogo vem aqui. |
| **Processador** | 6 núcleos e 12 threads com AVX2, como Ryzen 5 3600 ou Core i5-10400. |
| **Placa de vídeo** | Vulkan 1.3 e 4 GB, como GeForce GTX 1650 ou Radeon RX 6400. Integrada: Radeon 780M. |
| **Memória** | 16 GB de RAM. |
| **Disco** | SSD com 35 GB livres, contando os 30 GB do jogo extraído. |
| **Sistema** | Windows 11, ou Linux com glibc 2.38 ou mais novo. |

### Onde já rodou

|  |  |
| --- | --- |
| **Portátil** | ROG Ally: Ryzen Z1 Extreme, Radeon 780M, 16 GB, CachyOS. |
| **PC** | GeForce RTX 5060 Ti, Windows 11. |
| **Memória** | No Ally o jogo usa cerca de 5 GB de RAM e 3 GB de vídeo. |

A edição americana (CUSA14204) é aceita, mas ainda não foi testada com o jogo.

## Como começar

1. Baixe o zip do Windows ou o AppImage do Linux nas [Releases](https://github.com/monscriser/UFC4MONS/releases) e confira o SHA-256.
2. Extraia o zip, ou torne o AppImage executável, e abra o launcher.
3. Aponte para a pasta da **sua** cópia, a que tem `eboot.bin` e `sce_sys`. Ela só é lida.
4. Aperte **Jogar**. A primeira abertura demora mais, porque monta os shaders uma vez.

O botão **Download ZIP** do GitHub baixa o código, não um jogo pronto.

### Para quem desenvolve

- Windows: `bash scripts/build-windows.sh` no WSL, depois `python tools/package_ufc4mons_windows.py --strip --zip`.
- Linux: `bash scripts/build-appimage-ufc4mons.sh`.
- Testes: pasta `tests/`; os testes dentro do jogo ficam em `tools/qa_ufc4_*.py`.

## Limitações conhecidas

- As cenas de entrada são mais pesadas que a luta e ficam abaixo de 60 FPS no Ally.
- No Ally a média passa de 60 FPS, mas em 1080p o 1% pior ainda fica perto de 49.
- As telas de comandos, calibração, trilha sonora e créditos continuam sendo as do jogo.
- Ao trocar de página, o menu do jogo repete a animação da arte, por cerca de meio segundo.
- O modo online não funciona.

## Relatar problemas

Abra uma [issue](https://github.com/monscriser/UFC4MONS/issues) com a versão, o aparelho, o sistema, o driver, a cena e os passos. Não envie arquivos do jogo nem saves.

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

O código segue a [GPL-2.0](LICENSE), como os projetos de onde ele vem. Cada componente de terceiros mantém a própria licença: veja os [avisos de terceiros](THIRD_PARTY_NOTICES.md).

O UFC4MONS é um projeto da comunidade, sem ligação com a Electronic Arts, o UFC ou a Sony, nem aprovado por eles. Nomes, marcas, artes e conteúdo do jogo pertencem aos seus donos, e este repositório não concede licença sobre eles.

---

<h2 align="center">🎆 Feliz 2027 🥊</h2>

<p align="center">Que o ano novo te encontre de guarda alta e coração leve. Que toda queda vire história, que todo round difícil acabe, e que sempre tenha alguém bom no seu córner.</p>
<p align="center">Obrigado a quem testou, reportou, ensinou e abriu o próprio código. Este projeto é de vocês também.</p>
<p align="center"><b>Feliz Ano Novo. UFC4MONS.</b></p>
