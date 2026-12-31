"""Writes index.html, pt-br/index.html and es/index.html. Run it from anywhere: python tools/build_site.py

One text table per language; the credits (credits.py) are the same list the three README files show.
"""
import html
import json
from pathlib import Path

from credits import CREDITS

ROOT = Path(__file__).resolve().parent.parent
REPO = 'https://github.com/monscriser/UFC4MONS'
SITE = 'https://monscriser.github.io/UFC4MONS/'
LANGS = {'en': ('', 'en', 'EN'), 'pt': ('pt-br/', 'pt-BR', 'PT'), 'es': ('es/', 'es', 'ES')}

# ROG Ally, build 163, 20 W, from the fight HUD to the win or the menu after it: 253 s at 1080p and 626 s at 720p. label key, 1080p, 720p, decimals, unit, full bar
TAPE = [('avg', 69.2, 91.6, 1, 'FPS', 100), ('low', 48.6, 58.8, 1, 'FPS', 100), ('power', 20.0, 20.0, 1, 'W', 30),
        ('gpu', 99, 94, 0, '%', 100), ('clock', 1471, 1506, 0, 'MHz', 2700), ('cpu', 4.6, 5.7, 1, '/ 16', 16),
        ('ram', 5.1, 5.2, 1, 'GB', 16), ('vram', 2.9, 2.9, 1, 'GB', 4), ('temp', 61, 62, 0, '°C', 95)]
# Same 20 W, build 116 against 123, by how many draws the scene has.
BUILDS = [('500 – 749', 69.4, 73.9), ('750 – 999', 66.5, 68.4), ('1000 – 1249', 62.8, 66.6), ('1250 – 1499', 58.4, 64.1)]
BOUTS = [('load', '1.534', 'ms', '64 – 191', 'ms'), ('copies', '113.7', 'FPS', '143.8', 'FPS'), ('pages', '129', 'µs', '6.8', 'µs'),
         ('select', '865', 'ms', '398', 'ms'), ('lows', '32.0', 'FPS', '40.3', 'FPS')]

T = {
 'pt': dict(
  title='UFC4MONS: UFC 4 nativo no PC e no ROG Ally', desc='Projeto não oficial que roda o UFC 4 de PS4 como programa nativo no Windows e no Linux, com medições reais no ROG Ally a 20 W. Use a sua própria cópia do jogo.',
  skip='Pular para o conteúdo', nav=[('walk', 'Capturas'), ('tape', 'Medições'), ('kit', 'Recursos'), ('go', 'Começar'), ('corner', 'Créditos')], sections='Seções', lang='Idioma',
  lede='O UFC 4 do PS4 como programa nativo no Windows e no ROG Ally. O jogo é seu; o caminho até o octógono é nosso.', get='Baixar', code='Ver o código',
  walk='A caminhada', shots=[('walkout', 'Entrada do lutador na arena'), ('arena_lights', 'Luzes da arena antes da luta'), ('cutman', 'Última conferida antes de subir'), ('corner', 'Apresentação dentro do octógono'), ('kick', 'Chute no corpo, primeiro round'), ('fight', 'Trocação no centro do octógono')],
  shot_note='Capturas reais, em 1920×1080.', tape='Pesagem', tape_set='Testado no ROG Ally em 1080p e 720p, gráficos no alto', tape_intro='O mesmo aparelho (Ryzen Z1 Extreme, CachyOS), com sombras, plateia e efeitos ligados e sem limite de FPS. Os dois lados em 20 W: de um, 1080p; do outro, 720p. Só o tempo de luta conta.',
  measure='Medida', rows=dict(avg='Média na luta', low='1% piores', power='Consumo medido', gpu='Uso da GPU', clock='Clock da GPU', cpu='Threads de CPU ocupadas', ram='RAM do jogo', vram='Memória de vídeo', temp='Temperatura da GPU'),
  tape_note='São 253 s de luta em 1080p e 626 s em 720p, na versão 1.0.0 e em partidas diferentes, com replays e intervalos. A pior parada foi de 108 ms em 1080p e de 34 ms em 720p. Contando também seleção, entrada e cena final, o 1% pior é de 36,3 e 51,6 FPS. Sem frame generation e sem FSR.',
  gain='Mesmos 20 W, mais FPS', gain_p='Da build 116 para a 123, com a mesma energia, cada faixa de cena ficou mais rápida. A faixa diz quantos objetos o jogo desenha por quadro: quanto mais alta, mais pesada a luta.',
  gain_note='Ficaram de fora as faixas com menos de 1 minuto de amostra. Numa delas, a mais pesada, foram só 11 segundos e a média caiu de 50,6 para 48,0.', draws='Desenhos por quadro',
  menu='Dentro do jogo', menu_p='O UFC4MONS mora no menu do próprio UFC 4. Imagem, controles, áudio, conquistas, cheats e save: tudo com o controle na mão, no desenho do jogo. O que pede reinício pergunta antes.', menu_alt='Menu principal do UFC 4 com o item UFC4MONS selecionado',
  card='Antes contra agora', card_intro='Cada luta aqui foi medida. Embaixo de cada nome está onde.',
  bouts=dict(load=('Travada ao entrar na luta', 'PC, primeira vez, sem cache'), copies=('FPS médio na luta', 'PC, 3 rodadas de 120 s cada'), pages=('Espera por escrita na memória', 'teste isolado no Linux'), select=('Escolher um lutador', 'PC, mediana de 11 lutadores'), lows=('1% piores no Ally', '1080p a 20 W, com as entradas, builds 116 e 123')),
  kit='O que sobe junto', launcher_alt='Launcher do UFC4MONS', launcher_cap='O launcher, controlado por mouse, toque ou controle.',
  items=[('Shaders prontos antes da luta', 'Na primeira abertura o jogo monta a lista conhecida e mostra o progresso. A lista não leva código do jogo: cada máquina faz os próprios shaders.'),
         ('Cheats e save', 'Pontos de evolução, dinheiro da carreira, lutadores liberados e pulo das aberturas. O save original ganha cópia, e um botão devolve tudo.'),
         ('Imagem do seu jeito', 'Resolução em 540p, 720p, 900p, 1080p, 1440p ou 4K; SMAA, FXAA ou MSAA; filtro de textura até 16×; sombras, plateia e lente à parte.'),
         ('Conquistas offline', 'A lista completa com aviso e som, sem depender de servidor.'),
         ('Controle do seu lado', 'Ícones de Xbox ou PlayStation, dois jogadores, teclado e mouse como analógicos.'),
         ('Steam com capa', 'Um botão cria o atalho com capa, banner, fundo, logo e ícone.'),
         ('Sem avisos de servidor', 'As mensagens de conexão que não levavam a lugar nenhum saíram do caminho.')],
  go='Suba ao octógono', steps=[('Baixe', 'O zip do Windows ou o AppImage do Linux, na página de Releases.'), ('Aponte', 'Escolha a pasta da sua cópia de PS4: CUSA14209 ou CUSA14204, na versão 28.00.'), ('Espere uma vez', 'O launcher prepara o jogo sozinho e a primeira abertura monta os shaders.'), ('Lute', 'Aperte Jogar, ou adicione à Steam e abra pelo modo de jogo.')],
  min_h='Mínimo estimado', min_p='Conta feita a partir do ROG Ally para uma média perto de 60 FPS na luta, em 720p e gráficos no alto. É estimativa: fora a Radeon 780M do Ally, nada desta lista foi testado.',
  mins=[('Jogo', 'A sua cópia de PS4 extraída. Nenhum arquivo do jogo vem aqui.'), ('Processador', '6 núcleos e 12 threads com AVX2, como Ryzen 5 3600 ou Core i5-10400.'), ('Placa de vídeo', 'Vulkan 1.3 e 4 GB, como GeForce GTX 1650 ou Radeon RX 6400. Integrada: Radeon 780M.'), ('Memória', '16 GB de RAM.'), ('Disco', 'SSD com 35 GB livres, contando os 30 GB do jogo extraído.'), ('Sistema', 'Windows 11, ou Linux com glibc 2.38 ou mais novo.')],
  req_h='Onde já rodou', req=[('Portátil', 'ROG Ally: Ryzen Z1 Extreme, Radeon 780M, 16 GB, CachyOS.'), ('PC', 'GeForce RTX 5060 Ti, Windows 11.'), ('Memória', 'No Ally o jogo usa cerca de 5 GB de RAM e 3 GB de vídeo.')],
  warn='A edição americana (CUSA14204) é aceita, mas ainda não foi testada com o jogo.',
  corner='No córner', corner_intro='Ninguém sobe sozinho. Estes projetos deram a base, as ideias ou as ferramentas. O trabalho deles continua sendo deles.',
  year='Feliz 2027', wish='Que o ano novo te encontre de guarda alta e coração leve. Que toda queda vire história, que todo round difícil acabe, e que sempre tenha alguém bom no seu córner.', thanks='Obrigado a quem testou, reportou, ensinou e abriu o próprio código. Este projeto é de vocês também.', sign='Feliz Ano Novo. UFC4MONS.',
  pause='Pausar os fogos', play='Soltar os fogos',
  rounds=['Luta principal', 'Caminhada', 'Pesagem', 'Dentro do jogo', 'Card', 'Recursos', 'Começar', 'Córner', 'Decisão'],
  legal=['Projeto da comunidade, sem ligação com a Electronic Arts, o UFC ou a Sony, nem aprovado por eles. Nomes, marcas, artes e conteúdo do EA SPORTS UFC 4 pertencem aos seus donos. É preciso ter a própria cópia do jogo.', 'O código segue a GPL-2.0. Cada componente de terceiros mantém a própria licença.'], more='Licenças de terceiros'),
 'en': dict(
  title='UFC4MONS: UFC 4 running natively on PC and ROG Ally', desc='Unofficial project that runs the PS4 version of UFC 4 as a native program on Windows and Linux, with real ROG Ally measurements at 20 W. Bring your own copy of the game.',
  skip='Skip to the content', nav=[('walk', 'Captures'), ('tape', 'Numbers'), ('kit', 'Features'), ('go', 'Get started'), ('corner', 'Credits')], sections='Sections', lang='Language',
  lede='The PS4 version of UFC 4 as a native program on Windows and on the ROG Ally. The game is yours; the way to the octagon is ours.', get='Download', code='See the code',
  walk='The walkout', shots=[('walkout', 'A fighter walks into the arena'), ('arena_lights', 'Arena lights before the fight'), ('cutman', 'Last check before the cage'), ('corner', 'Introduction inside the octagon'), ('kick', 'Body kick, first round'), ('fight', 'Trading in the middle of the octagon')],
  shot_note='Real captures, 1920×1080.', tape='Weigh-in', tape_set='Tested on the ROG Ally at 1080p and 720p, high graphics', tape_intro='The same handheld (Ryzen Z1 Extreme, CachyOS), with shadows, crowd and effects on and no frame limit. Both sides run at 20 W: 1080p on one, 720p on the other. Only fight time counts.',
  measure='Measure', rows=dict(avg='Average in fights', low='1% low', power='Measured power', gpu='GPU use', clock='GPU clock', cpu='CPU threads busy', ram='Game RAM', vram='Video memory', temp='GPU temperature'),
  tape_note='253 s of fights at 1080p and 626 s at 720p, on version 1.0.0 and in different matches, replays and breaks included. The worst stop was 108 ms at 1080p and 34 ms at 720p. With fighter selection, walkouts and the final scene counted too, the 1% low is 36.3 and 51.6 FPS. No frame generation, no FSR.',
  gain='Same 20 W, more FPS', gain_p='From build 116 to 123, on the same power, every kind of scene got faster. The range says how many objects the game draws in a frame: the higher it is, the heavier the fight.',
  gain_note='Ranges with less than a minute of samples were left out. In the heaviest of them, with only 11 seconds, the average fell from 50.6 to 48.0.', draws='Draws per frame',
  menu='Inside the game', menu_p='UFC4MONS lives in UFC 4\'s own menu. Picture, controls, audio, trophies, cheats and save: all from the controller, in the look of the game. Anything that needs a restart asks first.', menu_alt='UFC 4 main menu with the UFC4MONS entry selected',
  card='Then against now', card_intro='Every bout here was measured. Under each name it says where.',
  bouts=dict(load=('Freeze entering a fight', 'PC, first time, empty cache'), copies=('Average FPS in a fight', 'PC, 3 runs of 120 s each'), pages=('Wait for a memory write', 'isolated test on Linux'), select=('Picking a fighter', 'PC, median of 11 fighters'), lows=('1% low on the Ally', '1080p at 20 W, walkouts included, builds 116 and 123')),
  kit='What comes with it', launcher_alt='UFC4MONS launcher', launcher_cap='The launcher works with mouse, touch or controller.',
  items=[('Shaders ready before the fight', 'On the first start the game builds the known list and shows its progress. The list carries no game code: every machine makes its own shaders.'),
         ('Cheats and save', 'Evolution points, career money, unlocked fighters and skipped intros. The original save gets a backup, and one button brings it back.'),
         ('The picture you want', 'Resolution at 540p, 720p, 900p, 1080p, 1440p or 4K; SMAA, FXAA or MSAA; texture filtering up to 16×; shadows, crowd and lens set apart.'),
         ('Offline trophies', 'The full list, with notice and sound, and no server needed.'),
         ('Your controller', 'Xbox or PlayStation icons, two players, keyboard, and the mouse as sticks.'),
         ('On Steam, with artwork', 'One button makes the shortcut with cover, banner, background, logo and icon.'),
         ('No server notices', 'The connection messages that led nowhere are out of the way.')],
  go='Step into the cage', steps=[('Download', 'The Windows zip or the Linux AppImage, on the Releases page.'), ('Point to it', 'Choose the folder of your PS4 copy: CUSA14209 or CUSA14204, version 28.00.'), ('Wait once', 'The launcher prepares the game by itself and the first start builds the shaders.'), ('Fight', 'Press Play, or add it to Steam and open it from Game Mode.')],
  min_h='Estimated minimum', min_p='Worked out from the ROG Ally for an average near 60 FPS in fights, at 720p and high graphics. It is an estimate: apart from the Ally\'s Radeon 780M, nothing on this list was tested.',
  mins=[('Game', 'Your own extracted PS4 copy. No game file is included.'), ('Processor', '6 cores and 12 threads with AVX2, such as Ryzen 5 3600 or Core i5-10400.'), ('Graphics card', 'Vulkan 1.3 and 4 GB, such as GeForce GTX 1650 or Radeon RX 6400. Integrated: Radeon 780M.'), ('Memory', '16 GB of RAM.'), ('Disk', 'SSD with 35 GB free, counting the 30 GB of the extracted game.'), ('System', 'Windows 11, or Linux with glibc 2.38 or newer.')],
  req_h='Where it has run', req=[('Handheld', 'ROG Ally: Ryzen Z1 Extreme, Radeon 780M, 16 GB, CachyOS.'), ('PC', 'GeForce RTX 5060 Ti, Windows 11.'), ('Memory', 'On the Ally the game uses about 5 GB of RAM and 3 GB of video memory.')],
  warn='The American edition (CUSA14204) is accepted but still untested with the game.',
  corner='In the corner', corner_intro='Nobody walks out alone. These projects gave the base, the ideas or the tools. Their work remains theirs.',
  year='Happy 2027', wish='May the new year find you with your guard up and a light heart. May every fall become a story, every hard round come to an end, and may there always be someone good in your corner.', thanks='Thank you to everyone who tested, reported, taught and opened their own code. This project is yours too.', sign='Happy New Year. UFC4MONS.',
  pause='Pause the fireworks', play='Set off the fireworks',
  rounds=['Main event', 'Walkout', 'Weigh-in', 'Inside the game', 'Card', 'Features', 'Get started', 'Corner', 'Decision'],
  legal=['A community project, not affiliated with or endorsed by Electronic Arts, UFC or Sony. The names, marks, art and content of EA SPORTS UFC 4 belong to their owners. You need your own copy of the game.', 'The code follows the GPL-2.0. Each third-party component keeps its own licence.'], more='Third-party licences'),
 'es': dict(
  title='UFC4MONS: UFC 4 nativo en PC y en ROG Ally', desc='Proyecto no oficial que ejecuta el UFC 4 de PS4 como programa nativo en Windows y Linux, con mediciones reales en la ROG Ally a 20 W. Usa tu propia copia del juego.',
  skip='Saltar al contenido', nav=[('walk', 'Capturas'), ('tape', 'Mediciones'), ('kit', 'Funciones'), ('go', 'Empezar'), ('corner', 'Créditos')], sections='Secciones', lang='Idioma',
  lede='El UFC 4 de PS4 como programa nativo en Windows y en la ROG Ally. El juego es tuyo; el camino al octágono es nuestro.', get='Descargar', code='Ver el código',
  walk='La caminata', shots=[('walkout', 'Entrada del peleador en la arena'), ('arena_lights', 'Luces de la arena antes de la pelea'), ('cutman', 'Última revisión antes de subir'), ('corner', 'Presentación dentro del octágono'), ('kick', 'Patada al cuerpo, primer asalto'), ('fight', 'Intercambio en el centro del octágono')],
  shot_note='Capturas reales, en 1920×1080.', tape='Pesaje', tape_set='Probado en la ROG Ally a 1080p y 720p, gráficos en alto', tape_intro='La misma consola (Ryzen Z1 Extreme, CachyOS), con sombras, público y efectos activados y sin límite de FPS. Los dos lados a 20 W: en uno 1080p, en el otro 720p. Solo cuenta el tiempo de pelea.',
  measure='Medida', rows=dict(avg='Media en la pelea', low='1% peores', power='Consumo medido', gpu='Uso de la GPU', clock='Reloj de la GPU', cpu='Hilos de CPU ocupados', ram='RAM del juego', vram='Memoria de vídeo', temp='Temperatura de la GPU'),
  tape_note='Son 253 s de pelea a 1080p y 626 s a 720p, en la versión 1.0.0 y en partidas distintas, con repeticiones y descansos. El peor parón fue de 108 ms a 1080p y de 34 ms a 720p. Contando también la selección, la entrada y la escena final, el 1% peor es de 36,3 y 51,6 FPS. Sin generación de fotogramas ni FSR.',
  gain='Los mismos 20 W, más FPS', gain_p='De la build 116 a la 123, con la misma energía, cada tipo de escena quedó más rápida. El rango dice cuántos objetos dibuja el juego por fotograma: cuanto más alto, más pesada la pelea.',
  gain_note='Quedaron fuera los rangos con menos de un minuto de muestra. En el más pesado, con solo 11 segundos, la media bajó de 50,6 a 48,0.', draws='Dibujos por fotograma',
  menu='Dentro del juego', menu_p='UFC4MONS vive en el menú del propio UFC 4. Imagen, controles, audio, trofeos, trucos y partida: todo con el mando, con el aspecto del juego. Lo que necesita reiniciar pregunta antes.', menu_alt='Menú principal de UFC 4 con la entrada UFC4MONS seleccionada',
  card='Antes contra ahora', card_intro='Cada pelea aquí fue medida. Debajo de cada nombre dice dónde.',
  bouts=dict(load=('Parón al entrar en la pelea', 'PC, primera vez, sin caché'), copies=('FPS medios en la pelea', 'PC, 3 rondas de 120 s cada una'), pages=('Espera al escribir en memoria', 'prueba aislada en Linux'), select=('Elegir un peleador', 'PC, mediana de 11 peleadores'), lows=('1% peores en la Ally', '1080p a 20 W, con las entradas, builds 116 y 123')),
  kit='Lo que trae', launcher_alt='Launcher de UFC4MONS', launcher_cap='El launcher se maneja con ratón, toque o mando.',
  items=[('Shaders listos antes de la pelea', 'En el primer arranque el juego monta la lista conocida y muestra el progreso. La lista no lleva código del juego: cada máquina hace sus propios shaders.'),
         ('Trucos y partida', 'Puntos de evolución, dinero de la carrera, peleadores liberados y aperturas saltadas. La partida original guarda una copia, y un botón la devuelve.'),
         ('La imagen a tu gusto', 'Resolución en 540p, 720p, 900p, 1080p, 1440p o 4K; SMAA, FXAA o MSAA; filtro de texturas hasta 16×; sombras, público y lente por separado.'),
         ('Trofeos sin conexión', 'La lista completa, con aviso y sonido, sin servidores.'),
         ('Tu mando', 'Iconos de Xbox o PlayStation, dos jugadores, teclado y ratón como palancas.'),
         ('En Steam, con portada', 'Un botón crea el acceso con portada, banner, fondo, logo e icono.'),
         ('Sin avisos de servidor', 'Los mensajes de conexión que no llevaban a nada ya no estorban.')],
  go='Sube al octágono', steps=[('Descarga', 'El zip de Windows o el AppImage de Linux, en la página de Releases.'), ('Señala', 'Elige la carpeta de tu copia de PS4: CUSA14209 o CUSA14204, versión 28.00.'), ('Espera una vez', 'El launcher prepara el juego solo y el primer arranque monta los shaders.'), ('Pelea', 'Pulsa Jugar, o añádelo a Steam y ábrelo desde el modo de juego.')],
  min_h='Mínimo estimado', min_p='Cálculo hecho a partir de la ROG Ally para una media cercana a 60 FPS en la pelea, a 720p y gráficos en alto. Es una estimación: salvo la Radeon 780M de la Ally, nada de esta lista se probó.',
  mins=[('Juego', 'Tu propia copia de PS4 extraída. Aquí no viene ningún archivo del juego.'), ('Procesador', '6 núcleos y 12 hilos con AVX2, como Ryzen 5 3600 o Core i5-10400.'), ('Tarjeta gráfica', 'Vulkan 1.3 y 4 GB, como GeForce GTX 1650 o Radeon RX 6400. Integrada: Radeon 780M.'), ('Memoria', '16 GB de RAM.'), ('Disco', 'SSD con 35 GB libres, contando los 30 GB del juego extraído.'), ('Sistema', 'Windows 11, o Linux con glibc 2.38 o más nuevo.')],
  req_h='Dónde ya funcionó', req=[('Portátil', 'ROG Ally: Ryzen Z1 Extreme, Radeon 780M, 16 GB, CachyOS.'), ('PC', 'GeForce RTX 5060 Ti, Windows 11.'), ('Memoria', 'En la Ally el juego usa unos 5 GB de RAM y 3 GB de vídeo.')],
  warn='La edición americana (CUSA14204) se acepta, pero todavía no se probó con el juego.',
  corner='En la esquina', corner_intro='Nadie sube solo. Estos proyectos dieron la base, las ideas o las herramientas. Su trabajo sigue siendo suyo.',
  year='Feliz 2027', wish='Que el año nuevo te encuentre con la guardia alta y el corazón ligero. Que cada caída se vuelva historia, que todo asalto difícil termine y que siempre haya alguien bueno en tu esquina.', thanks='Gracias a quien probó, avisó, enseñó y abrió su propio código. Este proyecto también es de ustedes.', sign='Feliz Año Nuevo. UFC4MONS.',
  pause='Pausar los fuegos', play='Lanzar los fuegos',
  rounds=['Pelea estelar', 'Caminata', 'Pesaje', 'Dentro del juego', 'Cartelera', 'Funciones', 'Empezar', 'Esquina', 'Decisión'],
  legal=['Proyecto de la comunidad, sin relación con Electronic Arts, UFC o Sony, ni aprobado por ellos. Los nombres, marcas, arte y contenido de EA SPORTS UFC 4 pertenecen a sus dueños. Necesitas tu propia copia del juego.', 'El código sigue la GPL-2.0. Cada componente de terceros mantiene su licencia.'], more='Licencias de terceros'),
}

e = html.escape


def num(value, decimals, lang):
    s = f'{value:,.{decimals}f}'
    return s if lang == 'en' else s.replace(',', ' ').replace('.', ',').replace(' ', '.')


def local(s, lang):  # the bouts' numbers: written with a point for decimals and thousands
    if s == '1.534': return '1,534' if lang == 'en' else s
    return s if lang == 'en' else s.replace('.', ',')


def page(lang):
    t = T[lang]; folder, code, _ = LANGS[lang]; up = '../' if folder else ''
    canon = SITE + folder; r = t['rounds']
    alts = ''.join(f'<link rel="alternate" hreflang="{c}" href="{SITE + f}">' for f, c, _ in LANGS.values()) + f'<link rel="alternate" hreflang="x-default" href="{SITE}">'
    langs = ''.join(f'<a href="{up + f or "./"}" hreflang="{c}" lang="{c}"{" aria-current=page" if k == lang else ""}>{n}</a>' for k, (f, c, n) in LANGS.items())
    nav = ''.join(f'<li><a href="#{i}">{e(n)}</a></li>' for i, n in t['nav'])
    shots = ''.join(f'<figure><img src="{up}docs/img/{n}.jpg" width="1280" height="720" alt="{e(c)}" loading="lazy"><figcaption>{e(c)}</figcaption></figure>' for n, c in t['shots'])
    cell = lambda v, d, u, m: f'<td><span>{num(v, d, lang)}<small>{u}</small></span><i style="--v:{v / m:.3f}"></i></td>'
    tape = ''.join(f'<tr data-p=".62">{cell(a, d, u, m)}<th scope="row">{e(t["rows"][k])}</th>{cell(b, d, u, m)}</tr>' for k, a, b, d, u, m in TAPE)
    bars = ''.join(f'<tr data-p=".34"><th scope="row">{n}</th><td><div class="was"><i style="--v:{a / 80:.3f}"></i>{num(a, 1, lang)} <small>build 116</small></div><div class="now"><i style="--v:{b / 80:.3f}"></i>{num(b, 1, lang)} <small>build 123</small></div></td></tr>' for n, a, b in BUILDS)
    bouts = ''.join(f'<li class="bout{" main-bout" if not i else ""}" data-p=".5"><div class="old"><b>{local(a, lang)} <small>{ua}</small></b></div><div class="name"><h3>{e(t["bouts"][k][0])}</h3><small>{e(t["bouts"][k][1])}</small></div><div class="new"><b>{local(b, lang)} <small>{ub}</small></b></div></li>' for i, (k, a, ua, b, ub) in enumerate(BOUTS))
    items = ''.join(f'<li><h3>{e(h)}</h3><p>{e(p)}</p></li>' for h, p in t['items'])
    steps = ''.join(f'<li><h3>{e(h)}</h3><p>{e(p)}</p></li>' for h, p in t['steps'])
    req = ''.join(f'<tr><th scope="row">{e(h)}</th><td>{e(p)}</td></tr>' for h, p in t['req'])
    mins = ''.join(f'<tr><th scope="row">{e(h)}</th><td>{e(p)}</td></tr>' for h, p in t['mins'])
    crew = ''.join(f'<div><h3>{e(title[lang])}</h3><ul>' + ''.join(f'<li>{f"<a href={chr(34)}{u}{chr(34)}>{e(n)}</a>" if u else f"<b>{e(n)}</b>"}<span>{e(w[lang])}</span></li>' for n, u, w in people) + '</ul></div>' for title, people in CREDITS)
    data = json.dumps({'@context': 'https://schema.org', '@type': 'SoftwareApplication', 'name': 'UFC4MONS', 'operatingSystem': 'Windows, Linux', 'applicationCategory': 'GameApplication', 'url': canon, 'license': 'https://www.gnu.org/licenses/old-licenses/gpl-2.0.html', 'isAccessibleForFree': True}, ensure_ascii=False)
    return f'''<!doctype html>
<html lang="{code}">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>{e(t['title'])}</title>
<meta name="description" content="{e(t['desc'])}">
<meta name="color-scheme" content="dark"><meta name="theme-color" content="#050b13">
<link rel="icon" href="{up}assets/img/icon.png" type="image/png">
<link rel="canonical" href="{canon}">{alts}
<meta property="og:type" content="website"><meta property="og:title" content="{e(t['title'])}"><meta property="og:description" content="{e(t['desc'])}">
<meta property="og:url" content="{canon}"><meta property="og:image" content="{SITE}docs/img/social.jpg"><meta name="twitter:card" content="summary_large_image">
<link rel="preload" href="{up}assets/fonts/Barlow-ExtraBoldItalic.woff" as="font" type="font/woff" crossorigin>
<link rel="stylesheet" href="{up}assets/site.css">
<script type="application/ld+json">{data}</script>
</head>
<body>
<a class="skip" href="#main">{e(t['skip'])}</a>
<header class="top"><div class="wrap"><a class="mark" href="#top" translate="no">UFC4<em>MONS</em></a><nav aria-label="{e(t['sections'])}"><ul>{nav}</ul></nav><div class="lang" role="group" aria-label="{e(t['lang'])}">{langs}</div></div></header>
<main id="main">
<div class="hero" id="top" data-round="{e(r[0])}">
 <div class="stage">
  <img class="back" src="{up}assets/img/arena-1920.webp" srcset="{up}assets/img/arena-1280.webp 1280w, {up}assets/img/arena-1920.webp 1920w" sizes="max(100vw, 178vh)" width="1920" height="1080" alt="" fetchpriority="high">
  <span class="beam b1"></span><span class="beam b2"></span><span class="beam b3"></span>
  <h1 class="word" translate="no">UFC4<em>MONS</em></h1>
  <img class="cage" src="{up}assets/img/cage-1920.webp" srcset="{up}assets/img/cage-1280.webp 1280w, {up}assets/img/cage-1920.webp 1920w" sizes="max(100vw, 178vh)" width="1920" height="1080" alt="">
 </div>
 <div class="hero-copy"><div class="wrap"><p class="lede">{e(t['lede'])}</p><div class="btns"><a class="btn" href="{REPO}/releases">{e(t['get'])}</a><a class="btn alt" href="{REPO}">{e(t['code'])}</a></div></div></div>
</div>
<section class="reel" id="walk" data-round="{e(r[1])}" aria-labelledby="walk-h"><div class="reel-pin"><h2 id="walk-h">{e(t['walk'])}</h2><div class="track">{shots}</div><p class="vh">{e(t['shot_note'])}</p></div></section>
<section id="tape" data-round="{e(r[2])}" aria-labelledby="tape-h"><div class="wrap">
 <h2 id="tape-h">{e(t['tape'])}</h2><p class="tape-set">{e(t['tape_set'])}</p><p class="intro">{e(t['tape_intro'])}</p>
 <table class="tape"><thead><tr><th scope="col">1080p</th><th scope="col"><span class="vh">{e(t['measure'])}</span></th><th scope="col">720p</th></tr></thead><tbody>{tape}</tbody></table>
 <p class="note">{e(t['tape_note'])}</p>
 <div class="steps-fps"><div><h3>{e(t['gain'])}</h3><p class="intro">{e(t['gain_p'])}</p></div><div><table class="bars"><caption class="vh">{e(t['gain'])}</caption><thead><tr><th scope="col">{e(t['draws'])}</th><th scope="col">FPS</th></tr></thead><tbody>{bars}</tbody></table><p class="note">{e(t['gain_note'])}</p></div></div>
</div></section>
<section class="curtain" data-round="{e(r[3])}" aria-labelledby="menu-h"><figure data-p=".85"><img src="{up}docs/img/home.jpg" width="1280" height="720" alt="{e(t['menu_alt'])}" loading="lazy"></figure><div class="wrap"><h2 id="menu-h">{e(t['menu'])}</h2><p>{e(t['menu_p'])}</p></div></section>
<section id="card" data-round="{e(r[4])}" aria-labelledby="card-h"><div class="wrap"><h2 id="card-h">{e(t['card'])}</h2><p class="intro">{e(t['card_intro'])}</p><ol class="card">{bouts}</ol></div></section>
<section id="kit" data-round="{e(r[5])}" aria-labelledby="kit-h"><div class="wrap"><h2 id="kit-h">{e(t['kit'])}</h2><div class="kit"><figure><img src="{up}docs/img/launcher-cheats.{code}.jpg" width="1280" height="720" alt="{e(t['launcher_alt'])}" loading="lazy"><figcaption>{e(t['launcher_cap'])}</figcaption></figure><ul>{items}</ul></div></div></section>
<section id="go" data-round="{e(r[6])}" aria-labelledby="go-h"><div class="wrap"><h2 id="go-h">{e(t['go'])}</h2><ol class="go">{steps}</ol><div class="need"><h3>{e(t['min_h'])}</h3><p class="intro">{e(t['min_p'])}</p><table class="req"><caption class="vh">{e(t['min_h'])}</caption><tbody>{mins}</tbody></table><h3>{e(t['req_h'])}</h3><table class="req"><caption class="vh">{e(t['req_h'])}</caption><tbody>{req}</tbody></table></div><p class="warn">{e(t['warn'])}</p></div></section>
<section class="corner" id="corner" data-round="{e(r[7])}" aria-labelledby="corner-h"><div class="wrap"><h2 id="corner-h">{e(t['corner'])}</h2><p class="intro">{e(t['corner_intro'])}</p><div class="crew">{crew}</div></div></section>
<section class="year" id="year" data-round="{e(r[8])}" data-p="1" aria-labelledby="year-h"><img src="{up}assets/img/arena-1920.webp" width="1920" height="1080" alt="" loading="lazy"><canvas aria-hidden="true"></canvas><div class="wrap"><h2 id="year-h">{e(t['year'])}</h2><p>{e(t['wish'])}</p><p>{e(t['thanks'])}</p><p class="sig">{e(t['sign'])}</p><button class="pause" type="button" data-pause="{e(t['pause'])}" data-play="{e(t['play'])}" hidden>{e(t['pause'])}</button></div></section>
</main>
<footer><div class="wrap"><p>{e(t['legal'][0])}</p><p>{e(t['legal'][1])} <a href="{REPO}/blob/main/THIRD_PARTY_NOTICES.md">{e(t['more'])}</a></p></div></footer>
<div class="clock" aria-hidden="true"><span translate="no">UFC4MONS</span><b>5:00</b><span class="round">{e(r[0])}</span><i></i></div>
<script src="{up}assets/site.js" defer></script>
</body>
</html>
'''


if __name__ == '__main__':
    for lang, (folder, _, _) in LANGS.items():
        out = ROOT / folder / 'index.html'
        out.parent.mkdir(exist_ok=True)
        text = page(lang)
        assert '\u2014' not in text, lang
        out.write_text(text, encoding='utf8', newline='\n')
        print(out.relative_to(ROOT), len(text))
