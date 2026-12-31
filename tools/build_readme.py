"""Writes README.md, README.pt-BR.md and README.es.md. Run: python tools/build_readme.py [release.md]
With a path, also writes the text of the release there. The three languages come from the same lists,
and the numbers and the credits from the same place the site uses."""
import sys
from pathlib import Path

from build_charts import CODES, w
from build_site import BUILDS, T, TAPE, num
from credits import markdown

ROOT = Path(__file__).resolve().parent.parent
R = 'https://github.com/monscriser/UFC4MONS'
S = 'https://monscriser.github.io/UFC4MONS/'
RAW = 'https://raw.githubusercontent.com/monscriser/UFC4MONS/main/'
VERSION, TAG = '1.0.0', '1.0.0'
WIN, LIN = 'UFC4MONS-Windows-x64.zip', 'UFC4MONS-Linux-x64.AppImage'
FILES = {'en': 'README.md', 'pt': 'README.pt-BR.md', 'es': 'README.es.md'}
SITES = {'en': S, 'pt': S + 'pt-br/', 'es': S + 'es/'}
NAMES = {'en': 'English', 'pt': 'Português (Brasil)', 'es': 'Español'}

SUB = w('O UFC 4 do PS4 rodando nativo no Windows, no Linux e no ROG Ally', 'The PS4 version of UFC 4 running natively on Windows, Linux and the ROG Ally', 'El UFC 4 de PS4 funcionando de forma nativa en Windows, Linux y la ROG Ally')
FOCUS = w('🎯 **Foco principal: o ROG Ally.** Cada mudança de desempenho é medida no portátil, a 20 W e com gráficos no alto. O PC com Windows também funciona.',
          '🎯 **Main focus: the ROG Ally.** Every performance change is measured on the handheld, at 20 W and with high graphics. Windows PCs work too.',
          '🎯 **Foco principal: la ROG Ally.** Cada cambio de rendimiento se mide en la portátil, a 20 W y con gráficos en alto. Los PC con Windows también funcionan.')
LEAD = w('**UFC4MONS** é um projeto não oficial que roda a versão de PS4 do EA SPORTS UFC 4 como programa nativo de PC. Ele parte do [UFC4 Native Plus](https://github.com/abdullah-tech7/UFC4-Native-Plus) e acrescenta um menu próprio dentro do jogo, um launcher completo, shaders preparados antes da luta e muito trabalho para gastar menos processador e menos placa de vídeo.',
         '**UFC4MONS** is an unofficial project that runs the PS4 version of EA SPORTS UFC 4 as a native PC program. It starts from [UFC4 Native Plus](https://github.com/abdullah-tech7/UFC4-Native-Plus) and adds its own menu inside the game, a full launcher, shaders prepared before the fight and a lot of work to use less CPU and less GPU.',
         '**UFC4MONS** es un proyecto no oficial que ejecuta la versión de PS4 de EA SPORTS UFC 4 como programa nativo de PC. Parte de [UFC4 Native Plus](https://github.com/abdullah-tech7/UFC4-Native-Plus) y añade un menú propio dentro del juego, un launcher completo, shaders preparados antes de la pelea y mucho trabajo para gastar menos procesador y menos tarjeta gráfica.')
OWN = w('O jogo não vem aqui. Você precisa da sua própria cópia extraída: CUSA14209 ou CUSA14204, versão 28.00.', 'The game is not included. You need your own extracted copy: CUSA14209 or CUSA14204, version 28.00.', 'El juego no está incluido. Necesitas tu propia copia extraída: CUSA14209 o CUSA14204, versión 28.00.')
LINKS = w('Baixar|Site do projeto|Código|Relatar um problema', 'Download|Website|Source|Report a problem', 'Descargar|Sitio web|Código|Informar de un problema')

HIGHLIGHTS = [
 w('**ROG Ally a 20 W, gráficos no alto: 91,6 FPS em 720p e 69,2 em 1080p**, em média, só o tempo de luta.', '**ROG Ally at 20 W, high graphics: 91.6 FPS at 720p and 69.2 at 1080p** on average, fight time only.', '**ROG Ally a 20 W, gráficos en alto: 91,6 FPS en 720p y 69,2 en 1080p** de media, solo el tiempo de pelea.'),
 w('**Menu UFC4MONS dentro do próprio jogo**, no lugar do modo online: imagem, controles, áudio, conquistas e cheats, com o visual do UFC 4.', '**UFC4MONS menu inside the game itself**, in place of the online mode: picture, controls, audio, trophies and cheats, in the look of UFC 4.', '**Menú UFC4MONS dentro del propio juego**, en lugar del modo en línea: imagen, controles, audio, trofeos y trucos, con el aspecto de UFC 4.'),
 w('**Shaders preparados antes da luta**, com o progresso na tela, ou direto pelo launcher, sem abrir o jogo.', '**Shaders prepared before the fight**, with the progress on screen, or straight from the launcher, without opening the game.', '**Shaders preparados antes de la pelea**, con el progreso en pantalla, o directamente desde el launcher, sin abrir el juego.'),
 w('**Launcher completo** em português, inglês e espanhol, para mouse, toque e controle.', '**A full launcher** in English, Portuguese and Spanish, for mouse, touch and controller.', '**Un launcher completo** en español, inglés y portugués, para ratón, pantalla táctil y mando.'),
 w('**De 540p a 4K**, com SMAA, FXAA, MSAA, filtro de textura até 16x e FPS sem limite.', '**From 540p to 4K**, with SMAA, FXAA, MSAA, texture filtering up to 16x and uncapped FPS.', '**De 540p a 4K**, con SMAA, FXAA, MSAA, filtro de texturas hasta 16x y FPS sin límite.'),
 w('**28 conquistas offline**, editor de save com cópias automáticas e importação do shadPS4 e do UFC4 Native.', '**28 offline trophies**, a save editor with automatic backups, and saves brought from shadPS4 and UFC4 Native.', '**28 trofeos sin conexión**, editor de partida con copias automáticas e importación desde shadPS4 y UFC4 Native.'),
]
H = dict(
 high=w('Destaques', 'Highlights', 'Lo más destacado'), look=w('Dentro do jogo', 'Inside the game', 'Dentro del juego'), over=w('Visão rápida', 'Quick overview', 'Vista rápida'),
 perf=w('Desempenho', 'Performance', 'Rendimiento'), req=w('Requisitos', 'Requirements', 'Requisitos'), done=w('Tudo o que já foi feito', 'Everything done so far', 'Todo lo que ya se hizo'),
 hist=w('Linha do tempo', 'Timeline', 'Línea de tiempo'), start=w('Como instalar', 'Install', 'Cómo instalar'), lim=w('Limitações conhecidas', 'Known limitations', 'Limitaciones conocidas'),
 dev=w('Compilar a partir do código', 'Building from source', 'Compilar desde el código'), tree=w('O que há em cada pasta', 'Repository layout', 'Qué hay en cada carpeta'),
 rep=w('Relatar um problema', 'Report a problem', 'Informar de un problema'), cred=w('Créditos e licenças', 'Credits and licensing', 'Créditos y licencias'),
 launch=w('Launcher', 'Launcher', 'Launcher'), sums=w('Conferir o download', 'Check the download', 'Comprobar la descarga'))

OVER = [
 (w('Windows', 'Windows', 'Windows'), w('Windows 11, em zip: extraia e abra', 'Windows 11, as a zip: extract and open', 'Windows 11, en zip: extrae y abre')),
 (w('Linux', 'Linux', 'Linux'), w('AppImage; ROG Ally no modo de jogo da Steam', 'AppImage; ROG Ally in Steam Game Mode', 'AppImage; ROG Ally en el modo de juego de Steam')),
 (w('Edições', 'Editions', 'Ediciones'), w('CUSA14209 testada; CUSA14204 aceita, ainda sem teste com o jogo', 'CUSA14209 tested; CUSA14204 accepted, not tested with the game yet', 'CUSA14209 probada; CUSA14204 aceptada, aún sin probar con el juego')),
 (w('Resolução', 'Resolution', 'Resolución'), w('540p, 720p, 900p, 1080p, 1440p e 4K, em uma opção só', '540p, 720p, 900p, 1080p, 1440p and 4K, in a single option', '540p, 720p, 900p, 1080p, 1440p y 4K, en una sola opción')),
 (w('Imagem', 'Picture', 'Imagen'), w('SMAA, FXAA, MSAA 2x/4x; filtro de textura 2x a 16x; brilho', 'SMAA, FXAA, MSAA 2x/4x; texture filtering 2x to 16x; brightness', 'SMAA, FXAA, MSAA 2x/4x; filtro de texturas 2x a 16x; brillo')),
 (w('Efeitos', 'Effects', 'Efectos'), w('Sombras, plateia, brilho das luzes, desfoque, granulado e bordas escuras, um a um ou por nível', 'Shadows, crowd, bloom, motion blur, film grain and vignette, one by one or by level', 'Sombras, público, bloom, desenfoque, grano y viñeta, uno a uno o por nivel')),
 (w('FPS', 'FPS', 'FPS'), w('Sem limite, 60 ou 30, com contador opcional', 'Uncapped, 60 or 30, with an optional counter', 'Sin límite, 60 o 30, con contador opcional')),
 (w('Shaders', 'Shaders', 'Shaders'), w('Montados uma vez para a sua placa, com progresso na tela', 'Built once for your graphics card, with progress on screen', 'Montados una vez para tu tarjeta, con progreso en pantalla')),
 (w('Saves', 'Saves', 'Partidas'), w('5 cópias automáticas, exportar, importar e editor da Carreira', '5 automatic backups, export, import and a Career editor', '5 copias automáticas, exportar, importar y editor de la Carrera')),
 (w('Conquistas', 'Trophies', 'Trofeos'), w('28, offline, com aviso e som', '28, offline, with notice and sound', '28, sin conexión, con aviso y sonido')),
 (w('Controles', 'Input', 'Controles'), w('Xbox, DualSense, DualShock 4 e ROG Ally; dois jogadores; teclado e mouse', 'Xbox, DualSense, DualShock 4 and ROG Ally; two players; keyboard and mouse', 'Xbox, DualSense, DualShock 4 y ROG Ally; dos jugadores; teclado y ratón')),
 (w('Steam', 'Steam', 'Steam'), w('Atalho criado pelo launcher, com capa, banner, fundo, logo e ícone', 'Shortcut made by the launcher, with cover, banner, background, logo and icon', 'Acceso directo creado por el launcher, con portada, banner, fondo, logo e icono')),
 (w('RecompLauncher', 'RecompLauncher', 'RecompLauncher'), w('Arquivo de integração no pacote: preparo, ajustes, saves e conquistas', 'Integration file in the package: setup, settings, saves and achievements', 'Archivo de integración en el paquete: preparación, ajustes, partidas y logros')),
 (w('Fora do projeto', 'Out of scope', 'Fuera del proyecto'), w('Frame generation e instalador de PKG', 'Frame generation and PKG installer', 'Frame generation e instalador de PKG')),
]

# Everything done, by area.
DONE = [
 (w('Desempenho', 'Performance', 'Rendimiento'), [
  w('O jogo copiava dados para páginas usadas pela placa e parava o quadro esperando por ela. Agora a cópia é feita direto: no PC, de 113,7 para 143,8 FPS na luta e de 62,6 para 82,1 no 1% pior (3 rodadas de 120 s).', 'The game copied data into pages in use by the GPU and stopped the frame to wait for it. The copy is now made directly: on the PC, from 113.7 to 143.8 FPS in fights and from 62.6 to 82.1 in the 1% low (3 runs of 120 s).', 'El juego copiaba datos a páginas usadas por la tarjeta y paraba el cuadro para esperarla. Ahora la copia se hace directamente: en el PC, de 113,7 a 143,8 FPS en la pelea y de 62,6 a 82,1 en el 1% peor (3 rondas de 120 s).'),
  w('A thread de desenhos espera só a cópia que contém os bytes de que precisa, achada pelo endereço: de 160,2 para 191,7 FPS no PC, em 720p. No Ally, essa procura caiu de 8,7% para 2,7% do tempo da thread em 720p.', 'The draw thread waits only for the copy that holds the bytes it needs, found by address: from 160.2 to 191.7 FPS on the PC, at 720p. On the Ally, that search fell from 8.7% to 2.7% of the thread\'s time at 720p.', 'El hilo de dibujos espera solo la copia que contiene los bytes que necesita, encontrada por su dirección: de 160,2 a 191,7 FPS en el PC, en 720p. En la Ally, esa búsqueda bajó del 8,7% al 2,7% del tiempo del hilo en 720p.'),
  w('Escritas do jogo ao lado de dados da placa não param mais a imagem: na seleção de lutadores no PC, as esperas acima de 2 ms caíram de 795 para 44 a cada 10 s.', 'Game writes next to GPU data no longer stop the picture: in the fighter selection on the PC, waits above 2 ms fell from 795 to 44 every 10 s.', 'Las escrituras del juego junto a datos de la tarjeta ya no paran la imagen: en la selección de luchadores en el PC, las esperas de más de 2 ms bajaron de 795 a 44 cada 10 s.'),
  w('As tarefas do jogo que giravam sem trabalho agora dormem antes: 18% menos ciclos de processador por quadro a 60 FPS (PC).', 'Game jobs that spun without work now sleep sooner: 18% fewer CPU cycles per frame at 60 FPS (PC).', 'Las tareas del juego que giraban sin trabajo ahora duermen antes: un 18% menos de ciclos de procesador por cuadro a 60 FPS (PC).'),
  w('Linux: a vigia de memória deixou de custar 129 µs por escrita e passou a 6,8 µs (teste isolado).', 'Linux: watching memory writes went from 129 µs to 6.8 µs each (isolated test).', 'Linux: vigilar cada escritura de memoria pasó de 129 µs a 6,8 µs (prueba aislada).'),
  w('Linux: compilação guiada por um perfil gravado no próprio Ally, com 14% menos processador por desenho.', 'Linux: build guided by a profile recorded on the Ally itself, with 14% less CPU per draw.', 'Linux: compilación guiada por un perfil grabado en la propia Ally, con un 14% menos de procesador por dibujo.'),
  w('Placas AMD: leituras de memória feitas inteiras, 49% menos leituras na luta pela estimativa do compilador.', 'AMD graphics: whole memory reads, 49% fewer reads in fights by the compiler\'s estimate.', 'Tarjetas AMD: lecturas de memoria enteras, un 49% menos de lecturas en la pelea según la estimación del compilador.'),
  w('A suavização grava direto na imagem final e usa a precisão do próprio jogo; texturas sobem em lotes; o cache do driver é salvo aos poucos.', 'Anti-aliasing writes straight to the final image, in the game\'s own precision; textures go up in batches; the driver cache is saved little by little.', 'El suavizado escribe directamente en la imagen final, con la precisión del propio juego; las texturas suben en lotes; la caché del driver se guarda poco a poco.')]),
 (w('Shaders e travadas', 'Shaders and stutter', 'Shaders y parones'), [
  w('Lista própria de 707 shaders, coletada jogando. Ela só traz identificações, sem código do jogo: cada máquina monta os seus.', 'A list of 707 shaders, collected by playing. It only holds identifiers, with no game code: each machine builds its own.', 'Una lista propia de 707 shaders, recogida jugando. Solo lleva identificadores, sin código del juego: cada máquina monta los suyos.'),
  w('Travada ao entrar na primeira luta, no PC e sem cache: de 1.534 a 1.638 ms para 64 a 191 ms.', 'Freeze when entering the first fight, on the PC with an empty cache: from 1,534 to 1,638 ms down to 64 to 191 ms.', 'Parón al entrar en la primera pelea, en el PC y sin caché: de 1.534 a 1.638 ms a entre 64 y 191 ms.'),
  w('Shaders novos são traduzidos antes da hora em várias threads, e a primeira abertura mostra o progresso.', 'New shaders are translated ahead on several threads, and the first start shows the progress.', 'Los shaders nuevos se traducen por adelantado en varios hilos, y el primer inicio muestra el progreso.'),
  w('**Preparar shaders** no launcher lê os arquivos do jogo sem executá-lo, com barra de progresso, e pode ser interrompido.', '**Prepare shaders** in the launcher reads the game files without running the game, with a progress bar, and can be stopped.', '**Preparar shaders** en el launcher lee los archivos del juego sin ejecutarlo, con barra de progreso, y se puede detener.')]),
 (w('Imagem', 'Picture', 'Imagen'), [
  w('Uma resolução só para a cena e a janela, de 540p a 4K. O padrão é 1080p real.', 'A single resolution for scene and window, from 540p to 4K. The default is true 1080p.', 'Una sola resolución para la escena y la ventana, de 540p a 4K. Por defecto, 1080p reales.'),
  w('SMAA por padrão, com FXAA e MSAA 2x/4x; filtro de textura desligado, 2x, 4x, 8x ou 16x.', 'SMAA by default, with FXAA and MSAA 2x/4x; texture filtering off, 2x, 4x, 8x or 16x.', 'SMAA por defecto, con FXAA y MSAA 2x/4x; filtro de texturas desactivado, 2x, 4x, 8x o 16x.'),
  w('Níveis Alto, Médio e Baixo, ou cada efeito por conta própria, além do brilho da imagem.', 'High, Medium and Low levels, or each effect on its own, plus picture brightness.', 'Niveles Alto, Medio y Bajo, o cada efecto por separado, además del brillo de la imagen.')]),
 (w('Menu dentro do jogo', 'In-game menu', 'Menú dentro del juego'), [
  w('A entrada **UFC4MONS** ocupa o lugar do modo online, com as páginas Visual, Controles, Áudio, Jogo, Conquistas e Cheats.', 'The **UFC4MONS** entry takes the place of the online mode, with the pages Visual, Controls, Audio, Game, Trophies and Cheats.', 'La entrada **UFC4MONS** ocupa el lugar del modo en línea, con las páginas Visual, Controles, Audio, Juego, Trofeos y Trucos.'),
  w('O que muda na hora muda na hora; o que precisa reiniciar pergunta se é agora ou depois e volta direto para o jogo.', 'What can change at once does; what needs a restart asks now or later and goes straight back to the game.', 'Lo que puede cambiar al momento, cambia; lo que necesita reiniciar pregunta si ahora o después y vuelve directo al juego.'),
  w('A tela inicial alterna conquistas e carreira: seu lutador, vitórias, próxima luta e o @ dele.', 'The home screen alternates trophies and career: your fighter, wins, next fight and their @.', 'La pantalla inicial alterna trofeos y carrera: tu luchador, victorias, próxima pelea y su @.'),
  w('**Sair do jogo** no menu principal, com confirmação.', '**Quit game** in the main menu, with a confirmation.', '**Salir del juego** en el menú principal, con confirmación.'),
  w('Troca de lutador na seleção em 398 ms, antes 865 ms (PC).', 'Changing the fighter in the selection takes 398 ms, down from 865 ms (PC).', 'Cambiar de luchador en la selección tarda 398 ms, antes 865 ms (PC).')]),
 (w('Launcher', 'Launcher', 'Launcher'), [
  w('Escolha a pasta e ele prepara tudo sozinho. Sua cópia do jogo só é lida, nunca alterada.', 'Choose the folder and it prepares everything by itself. Your copy of the game is only read, never changed.', 'Elige la carpeta y lo prepara todo solo. Tu copia del juego solo se lee, nunca se modifica.'),
  w('Sete abas: Início, Gráficos, Desempenho, Troféus, Cheats, Controles e Sistema.', 'Seven tabs: Home, Graphics, Performance, Trophies, Cheats, Controls and System.', 'Siete pestañas: Inicio, Gráficos, Rendimiento, Trofeos, Trucos, Controles y Sistema.'),
  w('Fecha quando o jogo abre e volta se algo der errado, com o motivo e um relatório em Downloads, sem seu nome nem seu save.', 'Closes when the game opens and comes back if something goes wrong, with the reason and a report in Downloads, without your name or save.', 'Se cierra al abrir el juego y vuelve si algo falla, con el motivo y un informe en Descargas, sin tu nombre ni tu partida.'),
  w('Atualiza pelo pacote baixado, confere antes e volta à versão anterior se falhar.', 'Updates from the downloaded package, checks it first and returns to the previous version if it fails.', 'Se actualiza con el paquete descargado, lo comprueba antes y vuelve a la versión anterior si falla.'),
  w('Registro de desempenho opcional, desligado por padrão: gera um zip em Downloads, sem vídeo.', 'Optional performance recording, off by default: makes a zip in Downloads, without video.', 'Registro de rendimiento opcional, desactivado por defecto: genera un zip en Descargas, sin vídeo.')]),
 (w('Saves e cheats', 'Saves and cheats', 'Partidas y trucos'), [
  w('Cópia automática ao abrir e ao fechar o jogo, quando o save mudou. Ficam as 5 últimas.', 'Automatic backup when the game opens and closes, if the save changed. The last 5 are kept.', 'Copia automática al abrir y al cerrar el juego, si la partida cambió. Se guardan las 5 últimas.'),
  w('Um botão importa saves do shadPS4, do UFC4 Native ou de um arquivo exportado, e mostra lutador e data antes.', 'One button imports saves from shadPS4, UFC4 Native or an exported file, showing the fighter and the date first.', 'Un botón importa partidas de shadPS4, UFC4 Native o un archivo exportado, y antes muestra el luchador y la fecha.'),
  w('Editor da Carreira: pontos de evolução e dinheiro, com cópia antes de gravar.', 'Career editor: evolution points and money, with a copy before writing.', 'Editor de la Carrera: puntos de evolución y dinero, con copia antes de escribir.'),
  w('Liberar lutadores e itens da loja, pular o vídeo de abertura e pular a entrada dos lutadores. Tudo desligado por padrão.', 'Unlock fighters and store items, skip the opening video and skip the fighters\' entrance. All off by default.', 'Desbloquear luchadores y objetos de la tienda, saltar el vídeo de apertura y saltar la entrada de los luchadores. Todo desactivado por defecto.')]),
 (w('Conquistas e controles', 'Trophies and controls', 'Trofeos y controles'), [
  w('28 conquistas guardadas no seu aparelho, com aviso e som; as que dependiam dos servidores têm equivalente offline.', '28 trophies kept on your device, with notice and sound; those that depended on the servers have an offline equivalent.', '28 trofeos guardados en tu equipo, con aviso y sonido; los que dependían de los servidores tienen un equivalente sin conexión.'),
  w('Ícones de Xbox ou PlayStation dentro do jogo, vibração e segundo jogador ao apertar um botão no outro controle.', 'Xbox or PlayStation icons inside the game, vibration, and a second player who joins by pressing a button on another controller.', 'Iconos de Xbox o PlayStation dentro del juego, vibración y un segundo jugador que entra pulsando un botón en otro mando.'),
  w('Teclado, e o mouse no lugar dos analógicos.', 'Keyboard, and the mouse in place of the sticks.', 'Teclado, y el ratón en lugar de los sticks.')]),
 (w('Corrigido', 'Fixed', 'Corregido'), [
  w('Pele verde, roxa ou listrada na escolha de lutador.', 'Green, purple or striped skin in the fighter selection.', 'Piel verde, morada o a rayas en la selección de luchador.'),
  w('Avisos de servidor e a mensagem da Carreira que voltava depois do treino.', 'Server notices and the Career message that came back after training.', 'Avisos de servidor y el mensaje de la Carrera que volvía tras el entrenamiento.'),
  w('Botões de minimizar e fechar duplicados no launcher.', 'Duplicated minimize and close buttons in the launcher.', 'Botones de minimizar y cerrar duplicados en el launcher.'),
  w('Cópias de texturas e estabilidade do renderizador, com correções trazidas do shadPS4 e de outros ports.', 'Texture copies and renderer stability, with fixes brought from shadPS4 and other ports.', 'Copias de texturas y estabilidad del renderizador, con correcciones traídas de shadPS4 y de otros ports.'),
  w('Pastas com nomes em russo, chinês, japonês ou coreano aparecem certas no launcher.', 'Folders with Russian, Chinese, Japanese or Korean names are shown correctly in the launcher.', 'Las carpetas con nombres en ruso, chino, japonés o coreano se ven bien en el launcher.')]),
]

HIST = w('''25/12 ── medição automática de lutas no Windows · primeiras comparações de 120 s
28/12 ── cache de pipelines do driver · conquistas offline · primeiro launcher · correções do shadPS4 e do port de UFC 3
29/12 ── 1080p real · SMAA, FXAA e MSAA · cópias sem parar o quadro · launcher por controle e toque · CUSA14204
30/12 ── menu UFC4MONS dentro do jogo · RecompLauncher · perfil do Ally na compilação · shaders antes da luta
30/12 ── 540p e 720p · pele dos lutadores corrigida · saves do shadPS4 · relatório de erro · seleção mais rápida
31/12 ── shaders sem abrir o jogo · esperas da thread de desenhos cortadas · resolução única
1.0.0 ── primeira versão pública''', '''Dec 25 ── automatic measurement of fights on Windows · first 120 s comparisons
Dec 28 ── driver pipeline cache · offline trophies · first launcher · fixes from shadPS4 and the UFC 3 port
Dec 29 ── true 1080p · SMAA, FXAA and MSAA · copies without stopping the frame · launcher by controller and touch · CUSA14204
Dec 30 ── UFC4MONS menu inside the game · RecompLauncher · the Ally's profile in the build · shaders before the fight
Dec 30 ── 540p and 720p · fighters' skin fixed · saves from shadPS4 · error report · faster selection
Dec 31 ── shaders without opening the game · draw thread waits cut · single resolution
1.0.0  ── first public release''', '''25/12 ── medición automática de peleas en Windows · primeras comparaciones de 120 s
28/12 ── caché de pipelines del driver · trofeos sin conexión · primer launcher · correcciones de shadPS4 y del port de UFC 3
29/12 ── 1080p reales · SMAA, FXAA y MSAA · copias sin parar el cuadro · launcher con mando y pantalla táctil · CUSA14204
30/12 ── menú UFC4MONS dentro del juego · RecompLauncher · perfil de la Ally en la compilación · shaders antes de la pelea
30/12 ── 540p y 720p · piel de los luchadores corregida · partidas de shadPS4 · informe de error · selección más rápida
31/12 ── shaders sin abrir el juego · esperas del hilo de dibujos recortadas · resolución única
1.0.0 ── primera versión pública''')

STEPS = [
 w(f'Baixe [`{WIN}`]({R}/releases/latest/download/{WIN}) ou [`{LIN}`]({R}/releases/latest/download/{LIN}).', f'Download [`{WIN}`]({R}/releases/latest/download/{WIN}) or [`{LIN}`]({R}/releases/latest/download/{LIN}).', f'Descarga [`{WIN}`]({R}/releases/latest/download/{WIN}) o [`{LIN}`]({R}/releases/latest/download/{LIN}).'),
 w('**Windows:** extraia o zip em uma pasta própria e abra `launcher.exe`.<br>**Linux e ROG Ally:** permita executar o AppImage (`chmod +x UFC4MONS*.AppImage`) e abra.', '**Windows:** extract the zip to a folder of its own and open `launcher.exe`.<br>**Linux and ROG Ally:** allow the AppImage to run (`chmod +x UFC4MONS*.AppImage`) and open it.', '**Windows:** extrae el zip en una carpeta propia y abre `launcher.exe`.<br>**Linux y ROG Ally:** permite ejecutar el AppImage (`chmod +x UFC4MONS*.AppImage`) y ábrelo.'),
 w('Aponte para a pasta da **sua** cópia, a que tem `eboot.bin` e `sce_sys`. O preparo é automático.', 'Point it to the folder of **your** copy, the one with `eboot.bin` and `sce_sys`. The preparation is automatic.', 'Indica la carpeta de **tu** copia, la que tiene `eboot.bin` y `sce_sys`. La preparación es automática.'),
 w('Opcional: em **Sistema**, prepare os shaders e crie o atalho da Steam. Depois, **Jogar**.', 'Optional: in **System**, prepare the shaders and create the Steam shortcut. Then, **Play**.', 'Opcional: en **Sistema**, prepara los shaders y crea el acceso directo de Steam. Después, **Jugar**.'),
]
ZIP = w('O botão **Download ZIP** do GitHub baixa o código, não o programa pronto.', 'GitHub\'s **Download ZIP** button downloads the source code, not the ready program.', 'El botón **Download ZIP** de GitHub descarga el código, no el programa listo.')

PERF = w('**Partidas reais em um ROG Ally (Z1 Extreme, 16 GB, CachyOS) a 20 W**, com sombras, plateia e efeitos ligados, sem limite de FPS, sem FSR e sem frame generation. Conta só o tempo de luta.',
         '**Real matches on a ROG Ally (Z1 Extreme, 16 GB, CachyOS) at 20 W**, with shadows, crowd and effects on, no frame limit, no FSR and no frame generation. Only fight time counts.',
         '**Partidas reales en una ROG Ally (Z1 Extreme, 16 GB, CachyOS) a 20 W**, con sombras, público y efectos activados, sin límite de FPS, sin FSR y sin frame generation. Solo cuenta el tiempo de pelea.')
MORE = w('Todos os números do Ally: consumo, uso da placa, memória e temperatura', 'All the Ally numbers: power, GPU use, memory and temperature', 'Todos los números de la Ally: consumo, uso de la tarjeta, memoria y temperatura')
INFIGHT = w('Na luta', 'In fights', 'En la pelea')
NOTES = [
 w('A pior parada foi de 34 ms em 720p e de 108 ms em 1080p. Contando também seleção, entrada e cena final, o 1% pior é de 51,6 e 36,3 FPS.', 'The worst stop was 34 ms at 720p and 108 ms at 1080p. With fighter selection, walkouts and the final scene counted too, the 1% low is 51.6 and 36.3 FPS.', 'El peor parón fue de 34 ms en 720p y de 108 ms en 1080p. Contando también selección, entrada y escena final, el 1% peor es de 51,6 y 36,3 FPS.'),
 w('As partidas foram jogadas, não repetidas: a comparação entre as builds é uma indicação. Ficaram de fora faixas com menos de um minuto; na mais pesada, com 11 s, a média caiu de 50,6 para 48,0.', 'The matches were played, not replayed: the comparison between builds is an indication. Ranges with less than a minute were left out; in the heaviest, with 11 s, the average fell from 50.6 to 48.0.', 'Las partidas se jugaron, no se repitieron: la comparación entre builds es una indicación. Se dejaron fuera los rangos de menos de un minuto; en el más pesado, con 11 s, la media bajó de 50,6 a 48,0.'),
 w('Em 1080p o limite é a placa de vídeo. Os ganhos do PC não se repetem iguais no Ally.', 'At 1080p the GPU is the limit. The gains on the PC do not repeat in the same way on the Ally.', 'En 1080p el límite es la tarjeta gráfica. Las mejoras del PC no se repiten igual en la Ally.'),
]
LIMS = [
 w('As cenas de entrada são mais pesadas que a luta e ficam abaixo de 60 FPS no Ally.', 'Walkout scenes are heavier than the fight and stay below 60 FPS on the Ally.', 'Las escenas de entrada son más pesadas que la pelea y quedan por debajo de 60 FPS en la Ally.'),
 w('A edição CUSA14204 é aceita, mas ainda não foi testada com o jogo.', 'The CUSA14204 edition is accepted, but not tested with the game yet.', 'La edición CUSA14204 se acepta, pero aún no se ha probado con el juego.'),
 w('O modo online não funciona.', 'Online play does not work.', 'El modo en línea no funciona.'),
 w('Trocar a resolução pede reinício do jogo.', 'Changing the resolution needs a restart of the game.', 'Cambiar la resolución requiere reiniciar el juego.'),
 w('As telas de comandos, calibração, trilha sonora e créditos continuam sendo as do jogo.', 'The commands, calibration, soundtrack and credits screens are still the game\'s own.', 'Las pantallas de comandos, calibración, banda sonora y créditos siguen siendo las del juego.'),
]
DEVS = w('Windows e Linux são compilados no Linux ou no WSL. Clone com os submódulos: `git clone --recursive`.', 'Windows and Linux are both built on Linux or WSL. Clone with the submodules: `git clone --recursive`.', 'Windows y Linux se compilan en Linux o en WSL. Clona con los submódulos: `git clone --recursive`.')
DEV = [w('Windows', 'Windows', 'Windows'), w('Linux', 'Linux', 'Linux'), w('Testes', 'Tests', 'Pruebas')]
DEVCMD = ['`bash scripts/build-windows.sh`, `python tools/package_ufc4mons_windows.py --strip --zip`', '`bash scripts/build-appimage-ufc4mons.sh`', '`tests/`, `tools/qa_ufc4_*.py`']
TREE = [('`launcher/ufc4mons/`', w('Launcher, textos nos três idiomas e lista de shaders', 'Launcher, texts in the three languages and shader list', 'Launcher, textos en los tres idiomas y lista de shaders')),
 ('`src/`', w('Runtime que executa o jogo, menu dentro do jogo, controles e conquistas', 'Runtime that runs the game, in-game menu, input and trophies', 'Runtime que ejecuta el juego, menú dentro del juego, controles y trofeos')),
 ('`gpu/`', w('Renderizador Vulkan e tradução de shaders', 'Vulkan renderer and shader translation', 'Renderizador Vulkan y traducción de shaders')),
 ('`tools/`', w('Saves, atualização, medição, testes dentro do jogo e geração desta página', 'Saves, updates, measurement, in-game tests and the generator of this page', 'Partidas, actualización, medición, pruebas dentro del juego y generación de esta página')),
 ('`scripts/`, `packaging/`', w('Compilação e pacotes', 'Builds and packages', 'Compilación y paquetes')),
 ('`docs/`', w('Integração com o RecompLauncher, imagens e gráficos', 'RecompLauncher integration, pictures and charts', 'Integración con RecompLauncher, imágenes y gráficos')),
 ('`tests/`', w('Testes automáticos', 'Automatic tests', 'Pruebas automáticas'))]
REP = w(f'Abra uma [issue]({R}/issues) com a versão, o aparelho, o sistema, a placa e o driver, a cena e os passos. Se o jogo fechou sozinho, anexe o `UFC4MONS-erro-*.zip` que o launcher deixou em Downloads. Nunca envie arquivos do jogo.',
        f'Open an [issue]({R}/issues) with the version, device, system, graphics card and driver, the scene and the steps. If the game closed by itself, attach the `UFC4MONS-erro-*.zip` the launcher left in Downloads. Never send game files.',
        f'Abre una [issue]({R}/issues) con la versión, el equipo, el sistema, la tarjeta y el driver, la escena y los pasos. Si el juego se cerró solo, adjunta el `UFC4MONS-erro-*.zip` que el launcher dejó en Descargas. Nunca envíes archivos del juego.')
CRED = w('Obrigado às pessoas e aos projetos que deram a base, as ideias e as ferramentas:', 'Thanks to the people and projects that gave the base, the ideas and the tools:', 'Gracias a las personas y los proyectos que dieron la base, las ideas y las herramientas:')
LIC = w('O código segue a [GPL-2.0](LICENSE), como os projetos de onde ele vem. Cada componente mantém a própria licença: veja os [avisos de terceiros](THIRD_PARTY_NOTICES.md).', 'The code follows the [GPL-2.0](LICENSE), like the projects it comes from. Each component keeps its own licence: see the [third-party notices](THIRD_PARTY_NOTICES.md).', 'El código sigue la [GPL-2.0](LICENSE), como los proyectos de los que viene. Cada componente mantiene su propia licencia: consulta los [avisos de terceros](THIRD_PARTY_NOTICES.md).')
LEGAL = w('O UFC4MONS é um projeto da comunidade, sem ligação com a Electronic Arts, o UFC ou a Sony, nem aprovado por eles. Nomes, marcas, artes e conteúdo do jogo pertencem aos seus donos, e este repositório não concede licença sobre eles.', 'UFC4MONS is a community project, not affiliated with or endorsed by Electronic Arts, the UFC or Sony. Game names, marks, artwork and content belong to their owners, and this repository grants no licence to them.', 'UFC4MONS es un proyecto de la comunidad, sin relación con Electronic Arts, UFC o Sony, ni aprobado por ellos. Los nombres, marcas, artes y contenido del juego pertenecen a sus dueños, y este repositorio no concede licencia sobre ellos.')
NY = w('Feliz 2027', 'Happy 2027', 'Feliz 2027')

# Pictures: name -> (file, alternative text, short name for the caption)
PIC = {
 'home': ('home.jpg', w('Menu principal do UFC 4 com o item UFC4MONS', 'UFC 4 main menu with the UFC4MONS entry', 'Menú principal de UFC 4 con la entrada UFC4MONS'), w('Tela inicial com a carreira', 'Home screen with the career', 'Pantalla inicial con la carrera')),
 'visual': ('1.0/menu-visual.jpg', w('Página Visual do menu UFC4MONS', 'Visual page of the UFC4MONS menu', 'Página Visual del menú UFC4MONS'), w('Página Visual', 'Visual page', 'Página Visual')),
 'cheatmenu': ('1.0/menu-cheats.jpg', w('Página Cheats do menu UFC4MONS', 'Cheats page of the UFC4MONS menu', 'Página Trucos del menú UFC4MONS'), w('Página Cheats', 'Cheats page', 'Página Trucos')),
 'shaders': ('1.0/shaders.jpg', w('Tela de título com os shaders prontos', 'Title screen with the shaders ready', 'Pantalla de título con los shaders listos'), w('Shaders prontos na abertura', 'Shaders ready at the start', 'Shaders listos al inicio')),
 'select': ('1.0/select.jpg', w('Escolha de lutador', 'Fighter selection', 'Selección de luchador'), w('Escolha de lutador', 'Fighter selection', 'Selección de luchador')),
 'walkout': ('walkout.jpg', w('Entrada do lutador na arena', 'Fighter walkout', 'Entrada del luchador en la arena'), w('Entrada', 'Walkout', 'Entrada')),
 'fight': ('fight.jpg', w('Troca de golpes no primeiro round', 'Exchange in the first round', 'Intercambio de golpes en el primer asalto'), w('Luta', 'Fight', 'Pelea')),
 'kick': ('kick.jpg', w('Chute no corpo', 'Body kick', 'Patada al cuerpo'), w('Chute no corpo', 'Body kick', 'Patada al cuerpo')),
 'corner': ('corner.jpg', w('Lutador no octógono', 'Fighter in the octagon', 'Luchador en el octágono'), w('Apresentação', 'Introduction', 'Presentación')),
 'arena': ('arena_lights.jpg', w('Luzes da arena', 'Arena lights', 'Luces de la arena'), w('Arena', 'Arena', 'Arena')),
}
for n, names in {'home': ('Início', 'Home', 'Inicio'), 'graphics': ('Gráficos', 'Graphics', 'Gráficos'), 'performance': ('Desempenho', 'Performance', 'Rendimiento'), 'trophies': ('Troféus', 'Trophies', 'Trofeos'), 'cheats': ('Cheats e editor de save', 'Cheats and save editor', 'Trucos y editor de partida'), 'controls': ('Controles', 'Controls', 'Controles')}.items():
    PIC['l-' + n] = ('1.0/launcher-' + n + '.{}.jpg', w(*('Launcher: ' + x for x in names)), w(*names))


def table(head, rows):
    return '\n'.join(['| ' + ' | '.join(head) + ' |', '|' + ' --- |' * len(head)] + ['| ' + ' | '.join(r) + ' |' for r in rows])


def bullets(items, lang):
    return '\n'.join('- ' + i[lang] for i in items)


def gallery(lang, base, *rows):
    out = []
    for row in rows:
        width = {1: 100, 2: 49, 3: 32}[len(row)]
        out += ['<p align="center">'] + [f'  <img src="{base}docs/img/{PIC[k][0].format(CODES[lang])}" width="{width}%" alt="{PIC[k][1][lang]}">' for k in row] + ['</p>']
    return '\n'.join(out + ['<p align="center"><sub>' + ' · '.join(PIC[k][2][lang] for row in rows for k in row) + '</sub></p>'])


def chart(name, lang, base):
    from build_charts import CHARTS
    at = f'{base}docs/img/1.0/{name}.{CODES[lang]}'
    return f'<picture>\n  <source media="(prefers-color-scheme: dark)" srcset="{at}.dark.svg">\n  <img src="{at}.light.svg" alt="{CHARTS[name][0][lang]}">\n</picture>'


def performance(lang, base):
    t = T[lang]
    unit = lambda v, d, u: f'{num(v, d, lang)} {u}'
    tape = table((INFIGHT[lang], '720p', '1080p'), [(t['rows'][k], unit(b, d, u), unit(a, d, u)) for k, a, b, d, u, m in TAPE])
    return f'''{PERF[lang]}

{chart('ally', lang, base)}

{chart('ally-builds', lang, base)}

{chart('pc', lang, base)}

<details>
<summary><b>{MORE[lang]}</b></summary>

{tape}

</details>

{bullets(NOTES, lang)}'''


def requirements(lang):
    t = T[lang]
    rows = lambda r: table((' ', ' '), [(f'**{h}**', p) for h, p in r])
    return f'''**{t['min_h']}.** {t['min_p']}

{rows(t['mins'])}

**{t['req_h']}**

{rows(t['req'])}'''


def readme(lang):
    head = ' · '.join(f'**{NAMES[k]}**' if k == lang else f'[{NAMES[k]}]({FILES[k]})' for k in ('en', 'pt', 'es'))
    a = LINKS[lang].split('|')
    done = '\n\n'.join(f'### {h[lang]}\n\n{bullets(v, lang)}' for h, v in DONE)
    steps = '\n'.join(f'{i}. {s[lang]}' for i, s in enumerate(STEPS, 1))
    t = T[lang]
    return f'''# UFC4MONS: EA SPORTS UFC 4 {w('no PC, Windows e Linux', 'on PC, Windows and Linux', 'en PC, Windows y Linux')[lang]}

{head}

### {SUB[lang]}

[**{a[0]}**]({R}/releases/latest) · [{a[1]}]({SITES[lang]}) · [{a[3]}]({R}/issues)

<p align="center">
  <img src="docs/img/banner.jpg" width="100%" alt="UFC4MONS">
</p>

{LEAD[lang]}

> {FOCUS[lang]}
>
> {OWN[lang]}

{gallery(lang, '', ('l-home', 'home'), ('walkout', 'fight'))}

## {H['high'][lang]}

{bullets(HIGHLIGHTS, lang)}

## {H['perf'][lang]}

{performance(lang, '')}

## {H['look'][lang]}

{gallery(lang, '', ('visual', 'cheatmenu'), ('select', 'shaders'), ('kick', 'corner', 'arena'))}

## {H['launch'][lang]}

{gallery(lang, '', ('l-graphics', 'l-performance'), ('l-cheats', 'l-trophies'))}

## {H['over'][lang]}

{table((w('Recurso', 'Feature', 'Función')[lang], w('Como está', 'Status', 'Estado')[lang]), [(f'**{x[lang]}**', y[lang]) for x, y in OVER])}

## {H['done'][lang]}

{done}

## {H['hist'][lang]}

```
{HIST[lang]}
```

## {H['start'][lang]}

{steps}

{ZIP[lang]}

## {H['req'][lang]}

{requirements(lang)}

## {H['lim'][lang]}

{bullets(LIMS, lang)}

## {H['dev'][lang]}

{DEVS[lang]}

{table((' ', ' '), [(f'**{x[lang]}**', c) for x, c in zip(DEV, DEVCMD)])}

### {H['tree'][lang]}

{table((w('Pasta', 'Path', 'Carpeta')[lang], w('Conteúdo', 'Contents', 'Contenido')[lang]), [(p, x[lang]) for p, x in TREE])}

## {H['rep'][lang]}

{REP[lang]}

## {H['cred'][lang]}

{CRED[lang]}

{markdown(lang)}
{LIC[lang]}

{LEGAL[lang]}

---

<h2 align="center">🎆 {NY[lang]} 🥊</h2>

<p align="center">{t['wish']}</p>
<p align="center">{t['thanks']}</p>
<p align="center"><b>{t['sign']}</b></p>
'''


def release(sums):
    d = f'{R}/releases/download/{TAG}/'
    vt = lambda name: 'https://www.virustotal.com/gui/file/' + next(l.split()[0] for l in sums.splitlines() if l.endswith(name))
    parts = []
    for lang in ('en', 'pt', 'es'):
        done = '\n\n'.join(f'<details>\n<summary><b>{h[lang]}</b></summary>\n\n{bullets(v, lang)}\n\n</details>' for h, v in DONE)
        steps = '\n'.join(f'{i}. {s[lang]}' for i, s in enumerate(STEPS[1:], 1))
        parts.append(f'''<details>
<summary><h3>{NAMES[lang]}</h3></summary>

{LEAD[lang]}

{OWN[lang]}

{gallery(lang, RAW, ('l-home', 'home'), ('walkout', 'fight'))}

### {H['high'][lang]}

{bullets(HIGHLIGHTS, lang)}

{gallery(lang, RAW, ('visual', 'cheatmenu'), ('select', 'shaders'))}

### {H['start'][lang]}

{steps}

### {H['perf'][lang]}

{performance(lang, RAW)}

### {H['done'][lang]}

{done}

### {H['launch'][lang]}

{gallery(lang, RAW, ('l-graphics', 'l-performance'), ('l-cheats', 'l-trophies'))}

### {H['req'][lang]}

{requirements(lang)}

### {H['lim'][lang]}

{bullets(LIMS, lang)}

### {H['rep'][lang]}

{REP[lang]}

{w(f'Obrigado a todos os projetos que tornaram este possível: [créditos]({R}/blob/main/{FILES[lang]}).', f'Thanks to every project that made this one possible: [credits]({R}/blob/main/{FILES[lang]}).', f'Gracias a todos los proyectos que hicieron posible este: [créditos]({R}/blob/main/{FILES[lang]}).')[lang]}

{LEGAL[lang]}

</details>''')
    return f'''# UFC4MONS {VERSION}

![UFC4MONS {VERSION}]({RAW}docs/img/social.jpg)

## Download

| Windows | Linux · ROG Ally |
| --- | --- |
| [`{WIN}`]({d}{WIN}) | [`{LIN}`]({d}{LIN}) |
| [VirusTotal]({vt(WIN)}) | [VirusTotal]({vt(LIN)}) |

## Release notes · Notas da versão · Notas de la versión

Click your language to open · Clique no idioma para abrir · Haz clic en tu idioma para abrir

{chr(10).join(p + chr(10) for p in parts)}
### SHA-256

```
{sums.strip()}
```
'''


if __name__ == '__main__':
    texts = {ROOT / FILES[lang]: readme(lang) for lang in FILES}
    if len(sys.argv) > 1:
        out = Path(sys.argv[1])
        texts[out] = release((out.parent / 'SHA256SUMS.txt').read_text())
    for path, text in texts.items():
        assert '\u2014' not in text
        path.write_text(text, encoding='utf8', newline='\n')
        print(path.name, len(text))
