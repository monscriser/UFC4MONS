"""Everyone this project stands on. Used by the site (build_site.py) and by the README files."""
G = 'https://github.com/'


def w(pt, en, es):
    return {'pt': pt, 'en': en, 'es': es}


STUDY = w('estudado no levantamento de ideias', 'studied while looking for ideas', 'estudiado en la búsqueda de ideas')

CREDITS = [
 (w('A base', 'The base', 'La base'), [
  ('UFC4 Native Plus', G + 'abdullah-tech7/UFC4-Native-Plus', w('abdullah-tech7. O código de onde o UFC4MONS partiu, com as duas edições e o desbloqueio de itens', 'abdullah-tech7. The code UFC4MONS started from, with both editions and the item unlock', 'abdullah-tech7. El código del que partió UFC4MONS, con las dos ediciones y el desbloqueo de objetos')),
  ('UFC4-PC-Port', G + 'schans-arg/UFC4-PC-Port', w('schans-arg. O port original do UFC 4 para PC', 'schans-arg. The original UFC 4 port to PC', 'schans-arg. El port original de UFC 4 para PC')),
  ('SacredFire / bbport', '', w('T3CHNOLOG1C. O runtime que executa o jogo de PS4 como programa nativo', 'T3CHNOLOG1C. The runtime that runs the PS4 game as a native program', 'T3CHNOLOG1C. El runtime que ejecuta el juego de PS4 como programa nativo')),
  ('shadPS4', G + 'shadps4-emu/shadPS4', w('Renderizador Vulkan, tradução de shaders e caches de textura e de memória', 'Vulkan renderer, shader translation, and texture and buffer caches', 'Renderizador Vulkan, traducción de shaders y cachés de texturas y memoria')),
  ('UFC 3 PS4 Port', G + 'GNSB/UFC-3-PS4-PORT-LINUX-WINDOWS', w('GNSB. Renderizador integrado, leituras adiadas e cache de pipelines do driver', 'GNSB. Integrated renderer, deferred readbacks and driver pipeline cache', 'GNSB. Renderizador integrado, lecturas diferidas y caché de pipelines del driver')),
 ]),
 (w('Ideias e correções adaptadas', 'Ideas and adapted fixes', 'Ideas y correcciones adaptadas'), [
  ('UFC-4-PS4-PORT-LINUX', G + 'cgodoi/UFC-4-PS4-PORT-LINUX', w('cgodoi. Esperas do temporizador sem gastar processador e estado de ponto flutuante do console', 'cgodoi. Timer waits that do not burn CPU and the console\'s floating-point state', 'cgodoi. Esperas del temporizador sin gastar CPU y estado de coma flotante de la consola')),
  ('PORTHEON', G + 'XAndromedaXR/PORTHEON', w('XAndromedaXR. Origem do ajuste de ponto flutuante e referência de uso', 'XAndromedaXR. Origin of the floating-point setting and a usability reference', 'XAndromedaXR. Origen del ajuste de coma flotante y referencia de uso')),
  ('UFC4-Native-SteamDeck', G + 'DiM3NT0R/UFC4-Native-SteamDeck', w('DiM3NT0R. Hipóteses para processadores AMD com vídeo integrado', 'DiM3NT0R. Hypotheses for AMD chips with integrated graphics', 'DiM3NT0R. Hipótesis para chips AMD con gráficos integrados')),
  ('GOW3 Rehooked', G + 'cuesta4/GOW3rehooked', w('cuesta4. O menu do projeto dentro do menu do jogo, troféus, AppImage e estudo de desempenho', 'cuesta4. The project\'s menu inside the game\'s own menu, trophies, AppImage and performance study', 'cuesta4. El menú del proyecto dentro del menú del juego, trofeos, AppImage y estudio de rendimiento')),
  ('bloodborne_pc', G + 'deadinside28/bloodborne_pc', w('deadinside28. Desenho em etapas, gravação em várias threads e método de medição', 'deadinside28. Staged drawing, multi-thread recording and profiling method', 'deadinside28. Dibujo por etapas, grabación en varios hilos y método de medición')),
  ('UFC3MONS', G + 'monscriser/UFC3MONS', w('Launcher, divisão de tarefas entre os núcleos e o jeito desta página', 'Launcher, splitting work between cores and the shape of this page', 'Launcher, reparto de tareas entre núcleos y la forma de esta página')),
  ('RecompLauncher', G + 'elripalda/RecompLauncher', w('elripalda. Instalação, conquistas e saves pelo launcher da comunidade', 'elripalda. Install, achievements and saves from the community launcher', 'elripalda. Instalación, logros y partidas desde el launcher de la comunidad')),
 ]),
 (w('Ports que estudamos', 'Ports we studied', 'Ports que estudiamos'), [
  ('ps4_core', G + 'HayatoG/ps4_core', STUDY), ('tlou_pc', G + 'HayatoG/tlou_pc', STUDY), ('tlou-remastered-pc', G + 'ravencaio/tlou-remastered-pc', STUDY),
  ('gow3_pc', G + 'marcussacana/gow3_pc', STUDY), ('GOW3 Linux', '', STUDY), ('SpartanPort', G + 'FelipePrado0/SpartanPort', STUDY),
  ('bloodborne-runtime', G + 'bloodborne-native/bloodborne-runtime', STUDY), ('bloodborne-recomp', G + 'bloodborne-native/bloodborne-recomp', STUDY),
  ('bloodborne_linux', G + 'ayozetr/bloodborne_linux', STUDY), ('shadPS4 Bloodborne DLSS FSR', G + 'eFMann/shadPS4-Bloodborne-DLSS-FSR', STUDY),
  ('CTR-NitroFueled-PC', G + 'GetLostIn/CTR-NitroFueled-PC', STUDY), ('uncharted_pc', G + 'Supermedo/uncharted_pc', STUDY),
  ('Uncharted Collection PC port', G + 'bc160201983/Uncharted-The-Nathan-Drake-Collection-PC-port', STUDY), ('driveclub-recomp', G + 'overkilllabs3/driveclub-recomp', STUDY),
  ('NHL 21 PS4 Port', G + 'thegh0sts/NHL-21-PS4-PORT', STUDY), ('PS4Recomp', G + 'wie-project/PS4Recomp', STUDY),
 ]),
 (w('Bibliotecas e ferramentas', 'Libraries and tools', 'Bibliotecas y herramientas'), [
  ('AMD FidelityFX', G + 'GPUOpen-LibrariesAndSDKs/FidelityFX-SDK', w('nitidez e escala de imagem', 'sharpening and image scaling', 'nitidez y escala de imagen')),
  ('SMAA', G + 'iryoku/smaa', w('suavização padrão', 'the default anti-aliasing', 'el suavizado por defecto')),
  ('Dear ImGui', G + 'ocornut/imgui', w('interface do launcher', 'launcher interface', 'interfaz del launcher')),
  ('SDL', G + 'libsdl-org/SDL', w('janela, controles e som', 'window, controllers and sound', 'ventana, mandos y sonido')),
  ('Vulkan Memory Allocator', G + 'GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator', w('memória da placa', 'graphics memory', 'memoria de la tarjeta')),
  ('sirit', G + 'shadps4-emu/sirit', w('escrita de shaders SPIR-V', 'SPIR-V shader writer', 'escritura de shaders SPIR-V')),
  ('xbyak', G + 'herumi/xbyak', w('geração de código', 'code generation', 'generación de código')),
  ('Zydis', G + 'zyantific/zydis', w('leitura de instruções', 'instruction decoding', 'lectura de instrucciones')),
  ('LibAtrac9', G + 'Thealexbarney/LibAtrac9', w('áudio do console', 'console audio', 'audio de la consola')),
  ('minimp3', G + 'lieff/minimp3', w('áudio MP3', 'MP3 audio', 'audio MP3')),
  ('Boost, fmt, miniz, robin-map, magic_enum, xxHash, half', '', w('peças que sustentam o resto', 'the parts that hold up the rest', 'las piezas que sostienen el resto')),
  ('Mesa RADV', 'https://docs.mesa3d.org/drivers/radv.html', w('driver Vulkan do Ally e o compilador usado nas estimativas', 'the Ally\'s Vulkan driver and the compiler used for estimates', 'el driver Vulkan de la Ally y el compilador usado en las estimaciones')),
  ('CachyOS', 'https://cachyos.org/', w('sistema dos testes no ROG Ally', 'the system of the ROG Ally tests', 'el sistema de las pruebas en la ROG Ally')),
  ('GCC', 'https://gcc.gnu.org/', w('compilação guiada por perfil no Linux', 'profile-guided build on Linux', 'compilación guiada por perfil en Linux')),
  ('llvm-mingw', G + 'mstorsjo/llvm-mingw', w('compilação para Windows', 'Windows build', 'compilación para Windows')),
  ('XERJ', 'https://xerj.org/', w('busca local de código', 'local code search', 'búsqueda local de código')),
  ('Barlow', G + 'jpt/barlow', w('fonte do launcher e desta página', 'typeface of the launcher and of this page', 'tipografía del launcher y de esta página')),
  ('Mano Edits', '', w('desenho desta página, com lições do @jorgedaweb e guias de Emil Kowalski e Impeccable', 'design of this page, with lessons from @jorgedaweb and guides by Emil Kowalski and Impeccable', 'diseño de esta página, con lecciones de @jorgedaweb y guías de Emil Kowalski e Impeccable')),
 ]),
]


def markdown(lang):
    out = []
    for title, people in CREDITS:
        out.append(f'**{title[lang]}**\n')
        if people[0][2] is STUDY:
            out.append(' · '.join(f'[{n}]({u})' if u else n for n, u, _ in people) + '\n')
            continue
        out += [f'- {f"[{n}]({u})" if u else n}: {what[lang]}.' for n, u, what in people] + ['']
    return '\n'.join(out)
