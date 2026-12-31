"""Writes README.md, README.pt-BR.md and README.es.md. Run: python tools/build_readme.py
The tables of numbers and the credits come from the same place the site uses."""
from pathlib import Path

from build_site import BUILDS, T, TAPE, num
from credits import markdown

ROOT = Path(__file__).resolve().parent.parent
R = 'https://github.com/monscriser/UFC4MONS'
S = 'https://monscriser.github.io/UFC4MONS/'

X = {
 'pt': dict(file='README.pt-BR.md', shot='pt-BR', site=S + 'pt-br/', head='[English](README.md) · **Português (Brasil)** · [Español](README.es.md)', sub='Projeto experimental e nativo para Windows e Linux, medido no ROG Ally',
  lead='''> 🎯 **Foco principal: o ROG Ally.** O UFC4MONS é feito primeiro para o portátil: cada mudança de desempenho é medida nele, em 1080p nativo e 20 W. O PC com Windows também funciona.

**UFC4MONS** roda a versão de PS4 do EA SPORTS UFC 4 como programa nativo no Windows e no Linux. Ele parte do [UFC4 Native Plus](https://github.com/abdullah-tech7/UFC4-Native-Plus) e soma um menu dentro do próprio jogo, um launcher, shaders preparados antes da luta e muito trabalho para gastar menos processador e menos placa de vídeo. É um projeto não oficial, e **nenhum arquivo do jogo vem aqui**: você precisa da sua própria cópia.''',
  links=f'[Baixar]({R}/releases) · [Site do projeto]({S}pt-br/) · [Relatar um problema]({R}/issues)', cap='Menu UFC4MONS dentro do jogo · Launcher · Entrada na arena · Luta. Capturas reais em 1920×1080.',
  over='Visão rápida', oh=('Recurso', 'Como está'), rows=[
   ('Sistemas', 'Windows 11 (zip) e Linux (AppImage); ROG Ally no modo de jogo da Steam'), ('Edições', 'CUSA14209, testada; CUSA14204, aceita e ainda não testada com o jogo. Versão 28.00'),
   ('Imagem', 'Resolução em 540p, 720p, 900p, 1080p, 1440p ou 4K; SMAA, FXAA, MSAA 2x/4x; filtro de textura até 16x; brilho'), ('Efeitos', 'Sombras, plateia, brilho das luzes, desfoque, granulado e bordas escuras, um a um ou por nível'),
   ('FPS', 'Sem limite, 60 ou 30. A luta mantém a velocidade em qualquer um'), ('Shaders', 'Montados na primeira abertura, com progresso na tela, a partir de uma lista sem código do jogo'),
   ('Menu no jogo', 'Aba UFC4MONS no menu principal: visual, controles, áudio, jogo, conquistas e cheats'), ('Cheats e save', 'Pontos de evolução, dinheiro, lutadores liberados, pulo da abertura e da entrada dos lutadores, cópia e restauração do save'),
   ('Conquistas', 'Lista offline com aviso e som'), ('Controles', 'Ícones de Xbox ou PlayStation, dois jogadores, vibração, teclado e mouse como analógicos'), ('Steam', 'Atalho com capa, banner, fundo, logo e ícone'), ('RecompLauncher', 'Compatível, com ajustes, saves e conquistas'), ('Fora do projeto', 'Frame generation e instalador de PKG'), ('Arquivos do jogo', 'Não incluídos')],
  perf='Desempenho', perf_p='**Testado no ROG Ally em 1080p e 720p, gráficos no alto.** Ryzen Z1 Extreme e 16 GB, CachyOS, sombras, plateia e efeitos ligados, sem limite de FPS, sem FSR e sem frame generation. Build 163 a 20 W, só o tempo de luta.',
  mh='Na luta', same='Os mesmos 20 W, da build 116 para a 123', sh=('Desenhos por quadro', 'Build 116', 'Build 123', 'Diferença'),
  notes='''- As partidas foram jogadas, não repetidas: a comparação por faixa de desenhos serve para igualar o peso das cenas, e ainda assim é uma indicação.
- Ficaram de fora as faixas com menos de um minuto de amostra. Na mais pesada, com 11 segundos, a média caiu de 50,6 para 48,0.
- São 253 s de luta em 1080p e 626 s em 720p, em partidas diferentes, com replays e intervalos. A pior parada foi de 108 ms em 1080p e de 34 ms em 720p. Contando também seleção, entrada e cena final, o 1% pior é de 36,3 e 51,6 FPS.
- Em 1080p o limite é a placa de vídeo. Subir de 20 W para 25 W, na build 123, rendeu de 2% a 13%, conforme a cena.''',
  imp='O que melhoramos', imps=[
   ('Desempenho', ['Travada ao entrar na luta pela primeira vez (PC, sem cache): de 1.534 a 1.638 ms para 64 a 191 ms.', 'Cópias do próprio jogo que paravam o quadro esperando a placa: de 113,7 para 143,8 FPS na luta e de 62,6 para 82,1 no 1% pior (PC, 3 rodadas de 120 s).', 'Escritas em memória vigiada no Linux: de 129 para 6,8 µs cada (teste isolado).', 'Tarefas do jogo que giravam sem trabalho: 18% menos ciclos de processador por quadro a 60 FPS (PC).', 'Compilação guiada por perfil no Linux, com o perfil do próprio Ally: 14% menos processador por desenho.', 'Leituras de memória da placa AMD feitas inteiras: 49% menos leituras na luta, pela estimativa do compilador.', 'Suavização gravada direto na imagem final, sem uma cópia no caminho.']),
   ('Dentro do jogo', ['Menu UFC4MONS no lugar do modo online, no desenho do jogo e em português, inglês e espanhol.', 'Escolha de lutador mais rápida: de 865 para 498 ms.', 'Lutador da carreira na tela inicial, com vitórias, próxima luta e o @ dele.', 'Avisos de servidor fora do caminho, inclusive o que voltava depois do treino.', 'Opção de pular o vídeo de abertura e, à parte, a entrada dos lutadores.']),
   ('Launcher', ['Prepara o jogo sozinho ao escolher a pasta.', 'Prepara os shaders sem abrir o jogo.', 'Importa o save do shadPS4 ou do UFC4NATIVE.', 'Se o jogo fechar por erro, guarda um relatório em Downloads, sem nome nem save.', 'Funciona com mouse, toque e controle.', 'Fecha ao abrir o jogo; "Reiniciar agora" volta direto para ele.', 'Atualiza pelo pacote baixado, confere antes e volta à versão anterior se algo falhar.', 'Registro de desempenho opcional, desligado por padrão, sem vídeo.'])],
  req='Requisitos', start='Como começar', players=['Baixe o zip do Windows ou o AppImage do Linux nas [Releases](' + R + '/releases) e confira o SHA-256.', 'Extraia o zip, ou torne o AppImage executável, e abra o launcher.', 'Aponte para a pasta da **sua** cópia, a que tem `eboot.bin` e `sce_sys`. Ela só é lida.', 'Aperte **Jogar**. A primeira abertura demora mais, porque monta os shaders uma vez.'],
  dl='O botão **Download ZIP** do GitHub baixa o código, não um jogo pronto.', dev='Para quem desenvolve', devs=['Windows: `bash scripts/build-windows.sh` no WSL, depois `python tools/package_ufc4mons_windows.py --strip --zip`.', 'Linux: `bash scripts/build-appimage-ufc4mons.sh`.', 'Testes: pasta `tests/`; os testes dentro do jogo ficam em `tools/qa_ufc4_*.py`.'],
  lim='Limitações conhecidas', lims=['As cenas de entrada são mais pesadas que a luta e ficam abaixo de 60 FPS no Ally.', 'No Ally a média passa de 60 FPS, mas em 1080p o 1% pior ainda fica perto de 49.', 'As telas de comandos, calibração, trilha sonora e créditos continuam sendo as do jogo.', 'Ao trocar de página, o menu do jogo repete a animação da arte, por cerca de meio segundo.', 'O modo online não funciona.'],
  rep='Relatar problemas', rep_p=f'Abra uma [issue]({R}/issues) com a versão, o aparelho, o sistema, o driver, a cena e os passos. Não envie arquivos do jogo nem saves.',
  cred='Créditos e licenças', cred_p='Obrigado às pessoas e aos projetos que deram a base, as ideias e as ferramentas:', lic='O código segue a [GPL-2.0](LICENSE), como os projetos de onde ele vem. Cada componente de terceiros mantém a própria licença: veja os [avisos de terceiros](THIRD_PARTY_NOTICES.md).',
  legal='O UFC4MONS é um projeto da comunidade, sem ligação com a Electronic Arts, o UFC ou a Sony, nem aprovado por eles. Nomes, marcas, artes e conteúdo do jogo pertencem aos seus donos, e este repositório não concede licença sobre eles.', ny='Feliz 2027'),
 'en': dict(file='README.md', shot='en', site=S, head='**English** · [Português (Brasil)](README.pt-BR.md) · [Español](README.es.md)', sub='Experimental native project for Windows and Linux, measured on the ROG Ally',
  lead='''> 🎯 **Main focus: the ROG Ally.** UFC4MONS is built for the handheld first: every performance change is measured on it, at native 1080p and 20 W. Windows PCs work too.

**UFC4MONS** runs the PS4 version of EA SPORTS UFC 4 as a native program on Windows and Linux. It starts from [UFC4 Native Plus](https://github.com/abdullah-tech7/UFC4-Native-Plus) and adds a menu inside the game itself, a launcher, shaders prepared before the fight and a lot of work to use less CPU and less GPU. It is an unofficial project, and **no game file is included**: you need your own copy.''',
  links=f'[Download]({R}/releases) · [Project website]({S}) · [Report an issue]({R}/issues)', cap='UFC4MONS menu inside the game · Launcher · Arena walkout · Fight. Real captures at 1920×1080.',
  over='Quick overview', oh=('Feature', 'Status'), rows=[
   ('Systems', 'Windows 11 (zip) and Linux (AppImage); ROG Ally in Steam Game Mode'), ('Editions', 'CUSA14209, tested; CUSA14204, accepted and still untested with the game. Version 28.00'),
   ('Picture', 'Resolution at 540p, 720p, 900p, 1080p, 1440p or 4K; SMAA, FXAA, MSAA 2x/4x; texture filtering up to 16x; brightness'), ('Effects', 'Shadows, crowd, bloom, motion blur, film grain and vignette, one by one or by level'),
   ('FPS', 'Unlimited, 60 or 30. The fight keeps its speed at any of them'), ('Shaders', 'Built on the first start, with progress on screen, from a list without game code'),
   ('In-game menu', 'A UFC4MONS entry in the main menu: visual, controls, audio, game, trophies and cheats'), ('Cheats and save', 'Evolution points, money, unlocked fighters, skipping the opening video and the fighters\' entrance, save backup and restore'),
   ('Trophies', 'Offline list with notice and sound'), ('Controls', 'Xbox or PlayStation icons, two players, vibration, keyboard, and the mouse as sticks'), ('Steam', 'Shortcut with cover, banner, background, logo and icon'), ('RecompLauncher', 'Supported, with settings, saves and achievements'), ('Out of scope', 'Frame generation and PKG installer'), ('Game files', 'Not included')],
  perf='Performance', perf_p='**Tested on the ROG Ally at 1080p and 720p, high graphics.** Ryzen Z1 Extreme and 16 GB, CachyOS, shadows, crowd and effects on, no frame limit, no FSR and no frame generation. Build 163 at 20 W, fight time only.',
  mh='In fights', same='The same 20 W, from build 116 to 123', sh=('Draws per frame', 'Build 116', 'Build 123', 'Difference'),
  notes='''- These matches were played, not replayed: comparing by draws per frame evens out how heavy the scenes are, and it is still an indication.
- Ranges with less than a minute of samples were left out. In the heaviest one, with 11 seconds, the average fell from 50.6 to 48.0.
- That is 253 s of fights at 1080p and 626 s at 720p, in different matches, replays and breaks included. The worst stop was 108 ms at 1080p and 34 ms at 720p. With fighter selection, walkouts and the final scene counted too, the 1% low is 36.3 and 51.6 FPS.
- At 1080p the GPU is the limit. Going from 20 W to 25 W, on build 123, gave 2% to 13%, depending on the scene.''',
  imp='What we improved', imps=[
   ('Performance', ['Freeze when entering a fight for the first time (PC, empty cache): from 1,534 to 1,638 ms down to 64 to 191 ms.', 'The game\'s own copies that stopped the frame to wait for the GPU: from 113.7 to 143.8 FPS in fights and from 62.6 to 82.1 in the 1% low (PC, 3 runs of 120 s).', 'Writes to watched memory on Linux: from 129 to 6.8 µs each (isolated test).', 'Game jobs that spun without work: 18% fewer CPU cycles per frame at 60 FPS (PC).', 'Profile-guided build on Linux, with the Ally\'s own profile: 14% less CPU per draw.', 'Whole memory reads on AMD graphics: 49% fewer reads in fights, by the compiler\'s estimate.', 'Anti-aliasing written straight to the final image, without a copy in between.']),
   ('Inside the game', ['UFC4MONS menu in place of the online mode, in the look of the game, in Portuguese, English and Spanish.', 'Faster fighter selection: from 865 to 498 ms.', 'The career fighter on the home screen, with wins, next fight and their @.', 'Server notices out of the way, including the one that came back after training.', 'Option to skip the opening video and, separately, the fighters\' entrance.']),
   ('Launcher', ['Prepares the game by itself once you choose the folder.', 'Prepares the shaders without opening the game.', 'Imports the save from shadPS4 or UFC4NATIVE.', 'If the game closes with an error, it leaves a report in Downloads, without your name or save.', 'Works with mouse, touch and controller.', 'Closes when the game opens; "Restart now" goes straight back to it.', 'Updates from the downloaded package, checks it first and returns to the previous version if anything fails.', 'Optional performance recording, off by default, without video.'])],
  req='Requirements', start='Getting started', players=['Get the Windows zip or the Linux AppImage from [Releases](' + R + '/releases) and check its SHA-256.', 'Extract the zip, or make the AppImage executable, and open the launcher.', 'Point it to the folder of **your** copy, the one with `eboot.bin` and `sce_sys`. It is only read.', 'Press **Play**. The first start takes longer because it builds the shaders once.'],
  dl='GitHub\'s **Download ZIP** button gets the source code, not a playable game.', dev='For developers', devs=['Windows: `bash scripts/build-windows.sh` in WSL, then `python tools/package_ufc4mons_windows.py --strip --zip`.', 'Linux: `bash scripts/build-appimage-ufc4mons.sh`.', 'Tests: the `tests/` folder; the ones that run inside the game are `tools/qa_ufc4_*.py`.'],
  lim='Known limitations', lims=['Walkout scenes are heavier than the fight and stay below 60 FPS on the Ally.', 'On the Ally the average is above 60 FPS, but at 1080p the 1% low is still near 49.', 'The controls, calibration, soundtrack and credits screens are still the game\'s own.', 'When you change pages, the game\'s menu replays its artwork animation for about half a second.', 'Online play does not work.'],
  rep='Reporting issues', rep_p=f'Open an [issue]({R}/issues) with the version, device, system, driver, scene and steps. Do not send game files or saves.',
  cred='Credits and licences', cred_p='Thank you to the people and projects that gave the base, the ideas and the tools:', lic='The code follows the [GPL-2.0](LICENSE), like the projects it comes from. Each third-party component keeps its own licence: see the [third-party notices](THIRD_PARTY_NOTICES.md).',
  legal='UFC4MONS is a community project, not affiliated with or endorsed by Electronic Arts, UFC or Sony. The names, marks, art and content of the game belong to their owners, and this repository grants no licence over them.', ny='Happy 2027'),
 'es': dict(file='README.es.md', shot='es', site=S + 'es/', head='[English](README.md) · [Português (Brasil)](README.pt-BR.md) · **Español**', sub='Proyecto experimental y nativo para Windows y Linux, medido en la ROG Ally',
  lead='''> 🎯 **Foco principal: la ROG Ally.** UFC4MONS se hace primero para la portátil: cada cambio de rendimiento se mide en ella, en 1080p nativo y 20 W. El PC con Windows también funciona.

**UFC4MONS** ejecuta la versión de PS4 de EA SPORTS UFC 4 como programa nativo en Windows y Linux. Parte de [UFC4 Native Plus](https://github.com/abdullah-tech7/UFC4-Native-Plus) y suma un menú dentro del propio juego, un launcher, shaders preparados antes de la pelea y mucho trabajo para gastar menos procesador y menos tarjeta gráfica. Es un proyecto no oficial, y **aquí no viene ningún archivo del juego**: necesitas tu propia copia.''',
  links=f'[Descargar]({R}/releases) · [Sitio del proyecto]({S}es/) · [Informar de un problema]({R}/issues)', cap='Menú UFC4MONS dentro del juego · Launcher · Entrada en la arena · Pelea. Capturas reales en 1920×1080.',
  over='Vista rápida', oh=('Función', 'Estado'), rows=[
   ('Sistemas', 'Windows 11 (zip) y Linux (AppImage); ROG Ally en el modo de juego de Steam'), ('Ediciones', 'CUSA14209, probada; CUSA14204, aceptada y aún sin probar con el juego. Versión 28.00'),
   ('Imagen', 'Resolución en 540p, 720p, 900p, 1080p, 1440p o 4K; SMAA, FXAA, MSAA 2x/4x; filtro de texturas hasta 16x; brillo'), ('Efectos', 'Sombras, público, brillo de luces, desenfoque, grano y bordes oscuros, uno a uno o por nivel'),
   ('FPS', 'Sin límite, 60 o 30. La pelea mantiene su velocidad en cualquiera'), ('Shaders', 'Se montan en el primer arranque, con progreso en pantalla, a partir de una lista sin código del juego'),
   ('Menú en el juego', 'Entrada UFC4MONS en el menú principal: visual, controles, audio, juego, trofeos y trucos'), ('Trucos y partida', 'Puntos de evolución, dinero, peleadores liberados, salto de la apertura y de la entrada de peleadores, copia y restauración de la partida'),
   ('Trofeos', 'Lista sin conexión con aviso y sonido'), ('Controles', 'Iconos de Xbox o PlayStation, dos jugadores, vibración, teclado y ratón como palancas'), ('Steam', 'Acceso con portada, banner, fondo, logo e icono'), ('RecompLauncher', 'Compatible, con ajustes, partidas y logros'), ('Fuera del proyecto', 'Generación de fotogramas e instalador de PKG'), ('Archivos del juego', 'No incluidos')],
  perf='Rendimiento', perf_p='**Probado en la ROG Ally a 1080p y 720p, gráficos en alto.** Ryzen Z1 Extreme y 16 GB, CachyOS, sombras, público y efectos activados, sin límite de FPS, sin FSR y sin generación de fotogramas. Build 163 a 20 W, solo el tiempo de pelea.',
  mh='En la pelea', same='Los mismos 20 W, de la build 116 a la 123', sh=('Dibujos por fotograma', 'Build 116', 'Build 123', 'Diferencia'),
  notes='''- Las partidas se jugaron, no se repitieron: comparar por dibujos iguala el peso de las escenas, y aun así es una indicación.
- Quedaron fuera los rangos con menos de un minuto de muestra. En el más pesado, con 11 segundos, la media bajó de 50,6 a 48,0.
- Son 253 s de pelea a 1080p y 626 s a 720p, en partidas distintas, con repeticiones y descansos. El peor parón fue de 108 ms a 1080p y de 34 ms a 720p. Contando también la selección, la entrada y la escena final, el 1% peor es de 36,3 y 51,6 FPS.
- A 1080p el límite es la tarjeta gráfica. Pasar de 20 W a 25 W, en la build 123, rindió entre 2% y 13%, según la escena.''',
  imp='Lo que mejoramos', imps=[
   ('Rendimiento', ['Parón al entrar en la pelea por primera vez (PC, sin caché): de 1.534 a 1.638 ms a solo 64 a 191 ms.', 'Copias del propio juego que paraban el fotograma esperando a la tarjeta: de 113,7 a 143,8 FPS en la pelea y de 62,6 a 82,1 en el 1% peor (PC, 3 rondas de 120 s).', 'Escrituras en memoria vigilada en Linux: de 129 a 6,8 µs cada una (prueba aislada).', 'Tareas del juego que giraban sin trabajo: 18% menos ciclos de procesador por fotograma a 60 FPS (PC).', 'Compilación guiada por perfil en Linux, con el perfil de la propia Ally: 14% menos procesador por dibujo.', 'Lecturas de memoria enteras en tarjetas AMD: 49% menos lecturas en la pelea, según la estimación del compilador.', 'Suavizado escrito directo en la imagen final, sin una copia de por medio.']),
   ('Dentro del juego', ['Menú UFC4MONS en lugar del modo online, con el aspecto del juego, en portugués, inglés y español.', 'Elección de peleador más rápida: de 865 a 498 ms.', 'El peleador de la carrera en la pantalla inicial, con victorias, próxima pelea y su @.', 'Avisos de servidor fuera del camino, incluido el que volvía después del entrenamiento.', 'Opción de saltar el vídeo de apertura y, aparte, la entrada de los peleadores.']),
   ('Launcher', ['Prepara el juego solo al elegir la carpeta.', 'Prepara los shaders sin abrir el juego.', 'Importa la partida de shadPS4 o de UFC4NATIVE.', 'Si el juego se cierra por un error, deja un informe en Descargas, sin tu nombre ni tu partida.', 'Funciona con ratón, toque y mando.', 'Se cierra al abrir el juego; "Reiniciar ahora" vuelve directo a él.', 'Se actualiza con el paquete descargado, lo revisa antes y vuelve a la versión anterior si algo falla.', 'Registro de rendimiento opcional, apagado por defecto, sin vídeo.'])],
  req='Requisitos', start='Cómo empezar', players=['Descarga el zip de Windows o el AppImage de Linux en [Releases](' + R + '/releases) y comprueba el SHA-256.', 'Extrae el zip, o haz ejecutable el AppImage, y abre el launcher.', 'Señala la carpeta de **tu** copia, la que tiene `eboot.bin` y `sce_sys`. Solo se lee.', 'Pulsa **Jugar**. El primer arranque tarda más porque monta los shaders una vez.'],
  dl='El botón **Download ZIP** de GitHub baja el código, no un juego listo.', dev='Para quien desarrolla', devs=['Windows: `bash scripts/build-windows.sh` en WSL, luego `python tools/package_ufc4mons_windows.py --strip --zip`.', 'Linux: `bash scripts/build-appimage-ufc4mons.sh`.', 'Pruebas: carpeta `tests/`; las que corren dentro del juego están en `tools/qa_ufc4_*.py`.'],
  lim='Limitaciones conocidas', lims=['Las escenas de entrada pesan más que la pelea y quedan por debajo de 60 FPS en la Ally.', 'En la Ally la media supera los 60 FPS, pero a 1080p el 1% peor sigue cerca de 49.', 'Las pantallas de controles, calibración, banda sonora y créditos siguen siendo las del juego.', 'Al cambiar de página, el menú del juego repite la animación del arte durante medio segundo.', 'El modo online no funciona.'],
  rep='Informar de problemas', rep_p=f'Abre una [issue]({R}/issues) con la versión, el equipo, el sistema, el driver, la escena y los pasos. No envíes archivos del juego ni partidas.',
  cred='Créditos y licencias', cred_p='Gracias a las personas y proyectos que dieron la base, las ideas y las herramientas:', lic='El código sigue la [GPL-2.0](LICENSE), como los proyectos de los que viene. Cada componente de terceros mantiene su licencia: mira los [avisos de terceros](THIRD_PARTY_NOTICES.md).',
  legal='UFC4MONS es un proyecto de la comunidad, sin relación con Electronic Arts, UFC o Sony, ni aprobado por ellos. Los nombres, marcas, arte y contenido del juego pertenecen a sus dueños, y este repositorio no concede licencia sobre ellos.', ny='Feliz 2027'),
}


def readme(lang):
    x, t = X[lang], T[lang]
    table = lambda head, rows: '\n'.join(['| ' + ' | '.join(head) + ' |', '|' + ' --- |' * len(head)] + ['| ' + ' | '.join(r) + ' |' for r in rows])
    bullets = lambda items: '\n'.join('- ' + i for i in items)
    unit = lambda v, d, u: f'{num(v, d, lang)} {u}'
    tape = table((x['mh'], '1080p', '720p'), [(t['rows'][k], unit(a, d, u), unit(b, d, u)) for k, a, b, d, u, m in TAPE])
    builds = table(x['sh'], [(n.replace('–', 'a' if lang != 'en' else 'to'), num(a, 1, lang) + ' FPS', num(b, 1, lang) + ' FPS', f'+{num((b / a - 1) * 100, 1, lang)}%') for n, a, b in BUILDS])
    imps = '\n\n'.join(f'### {h}\n{bullets(v)}' for h, v in x['imps'])
    steps = '\n'.join(f'{i}. {s}' for i, s in enumerate(x['players'], 1))
    pic = lambda n, alt: f'  <img src="docs/img/{n}" width="49%" alt="{alt}">'
    shots = dict(t['shots'])
    return f'''# EA SPORTS UFC 4 - UFC4MONS

{x['head']}

### {x['sub']}

<p align="center">
  <img src="docs/img/banner.jpg" width="100%" alt="UFC4MONS">
</p>

{x['lead']}

{x['links']}

<p align="center">
{pic('home.jpg', t['menu_alt'])}
{pic(f"launcher-cheats.{x['shot']}.jpg", t['launcher_alt'])}
</p>
<p align="center">
{pic('walkout.jpg', shots['walkout'])}
{pic('kick.jpg', shots['kick'])}
</p>
<p align="center"><sub>{x['cap']}</sub></p>

## {x['over']}

{table(x['oh'], x['rows'])}

## {x['perf']}

{x['perf_p']}

{tape}

### {x['same']}

{builds}

{x['notes']}

## {x['imp']}

{imps}

## {x['req']}

### {t['min_h']}

{t['min_p']}

{table(('', ''), [(f'**{h}**', p) for h, p in t['mins']])}

### {t['req_h']}

{table(('', ''), [(f'**{h}**', p) for h, p in t['req']])}

{t['warn']}

## {x['start']}

{steps}

{x['dl']}

### {x['dev']}

{bullets(x['devs'])}

## {x['lim']}

{bullets(x['lims'])}

## {x['rep']}

{x['rep_p']}

## {x['cred']}

{x['cred_p']}

{markdown(lang)}
{x['lic']}

{x['legal']}

---

<h2 align="center">🎆 {x['ny']} 🥊</h2>

<p align="center">{t['wish']}</p>
<p align="center">{t['thanks']}</p>
<p align="center"><b>{t['sign']}</b></p>
'''


if __name__ == '__main__':
    for lang, x in X.items():
        text = readme(lang)
        assert '\u2014' not in text
        (ROOT / x['file']).write_text(text, encoding='utf8', newline='\n')
        print(x['file'], len(text))
