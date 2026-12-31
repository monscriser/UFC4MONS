# EA SPORTS UFC 4 - UFC4MONS

[English](README.md) · [Português (Brasil)](README.pt-BR.md) · **Español**

### Proyecto experimental y nativo para Windows y Linux, medido en la ROG Ally

<p align="center">
  <img src="docs/img/banner.jpg" width="100%" alt="UFC4MONS">
</p>

> 🎯 **Foco principal: la ROG Ally.** UFC4MONS se hace primero para la portátil: cada cambio de rendimiento se mide en ella, en 1080p nativo y 20 W. El PC con Windows también funciona.

**UFC4MONS** ejecuta la versión de PS4 de EA SPORTS UFC 4 como programa nativo en Windows y Linux. Parte de [UFC4 Native Plus](https://github.com/abdullah-tech7/UFC4-Native-Plus) y suma un menú dentro del propio juego, un launcher, shaders preparados antes de la pelea y mucho trabajo para gastar menos procesador y menos tarjeta gráfica. Es un proyecto no oficial, y **aquí no viene ningún archivo del juego**: necesitas tu propia copia.

[Descargar](https://github.com/monscriser/UFC4MONS/releases) · [Sitio del proyecto](https://monscriser.github.io/UFC4MONS/es/) · [Informar de un problema](https://github.com/monscriser/UFC4MONS/issues)

<p align="center">
  <img src="docs/img/home.jpg" width="49%" alt="Menú principal de UFC 4 con la entrada UFC4MONS seleccionada">
  <img src="docs/img/launcher-cheats.es.jpg" width="49%" alt="Launcher de UFC4MONS">
</p>
<p align="center">
  <img src="docs/img/walkout.jpg" width="49%" alt="Entrada del peleador en la arena">
  <img src="docs/img/kick.jpg" width="49%" alt="Patada al cuerpo, primer asalto">
</p>
<p align="center"><sub>Menú UFC4MONS dentro del juego · Launcher · Entrada en la arena · Pelea. Capturas reales en 1920×1080.</sub></p>

## Vista rápida

| Función | Estado |
| --- | --- |
| Sistemas | Windows 11 (zip) y Linux (AppImage); ROG Ally en el modo de juego de Steam |
| Ediciones | CUSA14209, probada; CUSA14204, aceptada y aún sin probar con el juego. Versión 28.00 |
| Imagen | Resolución en 540p, 720p, 900p, 1080p, 1440p o 4K; SMAA, FXAA, MSAA 2x/4x; filtro de texturas hasta 16x; brillo |
| Efectos | Sombras, público, brillo de luces, desenfoque, grano y bordes oscuros, uno a uno o por nivel |
| FPS | Sin límite, 60 o 30. La pelea mantiene su velocidad en cualquiera |
| Shaders | Se montan en el primer arranque, con progreso en pantalla, a partir de una lista sin código del juego |
| Menú en el juego | Entrada UFC4MONS en el menú principal: visual, controles, audio, juego, trofeos y trucos |
| Trucos y partida | Puntos de evolución, dinero, peleadores liberados, salto de la apertura y de la entrada de peleadores, copia y restauración de la partida |
| Trofeos | Lista sin conexión con aviso y sonido |
| Controles | Iconos de Xbox o PlayStation, dos jugadores, vibración, teclado y ratón como palancas |
| Steam | Acceso con portada, banner, fondo, logo e icono |
| RecompLauncher | Compatible, con ajustes, partidas y logros |
| Fuera del proyecto | Generación de fotogramas e instalador de PKG |
| Archivos del juego | No incluidos |

## Rendimiento

**Probado en la ROG Ally a 1080p y 720p, gráficos en alto.** Ryzen Z1 Extreme y 16 GB, CachyOS, sombras, público y efectos activados, sin límite de FPS, sin FSR y sin generación de fotogramas. Build 163 a 20 W, solo el tiempo de pelea.

| En la pelea | 1080p | 720p |
| --- | --- | --- |
| Media en la pelea | 69,2 FPS | 91,6 FPS |
| 1% peores | 48,6 FPS | 58,8 FPS |
| Consumo medido | 20,0 W | 20,0 W |
| Uso de la GPU | 99 % | 94 % |
| Reloj de la GPU | 1.471 MHz | 1.506 MHz |
| Hilos de CPU ocupados | 4,6 / 16 | 5,7 / 16 |
| RAM del juego | 5,1 GB | 5,2 GB |
| Memoria de vídeo | 2,9 GB | 2,9 GB |
| Temperatura de la GPU | 61 °C | 62 °C |

### Los mismos 20 W, de la build 116 a la 123

| Dibujos por fotograma | Build 116 | Build 123 | Diferencia |
| --- | --- | --- | --- |
| 500 a 749 | 69,4 FPS | 73,9 FPS | +6,5% |
| 750 a 999 | 66,5 FPS | 68,4 FPS | +2,9% |
| 1000 a 1249 | 62,8 FPS | 66,6 FPS | +6,1% |
| 1250 a 1499 | 58,4 FPS | 64,1 FPS | +9,8% |

- Las partidas se jugaron, no se repitieron: comparar por dibujos iguala el peso de las escenas, y aun así es una indicación.
- Quedaron fuera los rangos con menos de un minuto de muestra. En el más pesado, con 11 segundos, la media bajó de 50,6 a 48,0.
- Son 253 s de pelea a 1080p y 626 s a 720p, en partidas distintas, con repeticiones y descansos. El peor parón fue de 108 ms a 1080p y de 34 ms a 720p. Contando también la selección, la entrada y la escena final, el 1% peor es de 36,3 y 51,6 FPS.
- A 1080p el límite es la tarjeta gráfica. Pasar de 20 W a 25 W, en la build 123, rindió entre 2% y 13%, según la escena.

## Lo que mejoramos

### Rendimiento
- Parón al entrar en la pelea por primera vez (PC, sin caché): de 1.534 a 1.638 ms a solo 64 a 191 ms.
- Copias del propio juego que paraban el fotograma esperando a la tarjeta: de 113,7 a 143,8 FPS en la pelea y de 62,6 a 82,1 en el 1% peor (PC, 3 rondas de 120 s).
- Escrituras en memoria vigilada en Linux: de 129 a 6,8 µs cada una (prueba aislada).
- Tareas del juego que giraban sin trabajo: 18% menos ciclos de procesador por fotograma a 60 FPS (PC).
- Compilación guiada por perfil en Linux, con el perfil de la propia Ally: 14% menos procesador por dibujo.
- Lecturas de memoria enteras en tarjetas AMD: 49% menos lecturas en la pelea, según la estimación del compilador.
- Suavizado escrito directo en la imagen final, sin una copia de por medio.

### Dentro del juego
- Menú UFC4MONS en lugar del modo online, con el aspecto del juego, en portugués, inglés y español.
- Elección de peleador más rápida: de 865 a 498 ms.
- El peleador de la carrera en la pantalla inicial, con victorias, próxima pelea y su @.
- Avisos de servidor fuera del camino, incluido el que volvía después del entrenamiento.
- Opción de saltar el vídeo de apertura y, aparte, la entrada de los peleadores.

### Launcher
- Prepara el juego solo al elegir la carpeta.
- Prepara los shaders sin abrir el juego.
- Importa la partida de shadPS4 o de UFC4NATIVE.
- Si el juego se cierra por un error, deja un informe en Descargas, sin tu nombre ni tu partida.
- Funciona con ratón, toque y mando.
- Se cierra al abrir el juego; "Reiniciar ahora" vuelve directo a él.
- Se actualiza con el paquete descargado, lo revisa antes y vuelve a la versión anterior si algo falla.
- Registro de rendimiento opcional, apagado por defecto, sin vídeo.

## Requisitos

### Mínimo estimado

Cálculo hecho a partir de la ROG Ally para una media cercana a 60 FPS en la pelea, a 720p y gráficos en alto. Es una estimación: salvo la Radeon 780M de la Ally, nada de esta lista se probó.

|  |  |
| --- | --- |
| **Juego** | Tu propia copia de PS4 extraída. Aquí no viene ningún archivo del juego. |
| **Procesador** | 6 núcleos y 12 hilos con AVX2, como Ryzen 5 3600 o Core i5-10400. |
| **Tarjeta gráfica** | Vulkan 1.3 y 4 GB, como GeForce GTX 1650 o Radeon RX 6400. Integrada: Radeon 780M. |
| **Memoria** | 16 GB de RAM. |
| **Disco** | SSD con 35 GB libres, contando los 30 GB del juego extraído. |
| **Sistema** | Windows 11, o Linux con glibc 2.38 o más nuevo. |

### Dónde ya funcionó

|  |  |
| --- | --- |
| **Portátil** | ROG Ally: Ryzen Z1 Extreme, Radeon 780M, 16 GB, CachyOS. |
| **PC** | GeForce RTX 5060 Ti, Windows 11. |
| **Memoria** | En la Ally el juego usa unos 5 GB de RAM y 3 GB de vídeo. |

La edición americana (CUSA14204) se acepta, pero todavía no se probó con el juego.

## Cómo empezar

1. Descarga el zip de Windows o el AppImage de Linux en [Releases](https://github.com/monscriser/UFC4MONS/releases) y comprueba el SHA-256.
2. Extrae el zip, o haz ejecutable el AppImage, y abre el launcher.
3. Señala la carpeta de **tu** copia, la que tiene `eboot.bin` y `sce_sys`. Solo se lee.
4. Pulsa **Jugar**. El primer arranque tarda más porque monta los shaders una vez.

El botón **Download ZIP** de GitHub baja el código, no un juego listo.

### Para quien desarrolla

- Windows: `bash scripts/build-windows.sh` en WSL, luego `python tools/package_ufc4mons_windows.py --strip --zip`.
- Linux: `bash scripts/build-appimage-ufc4mons.sh`.
- Pruebas: carpeta `tests/`; las que corren dentro del juego están en `tools/qa_ufc4_*.py`.

## Limitaciones conocidas

- Las escenas de entrada pesan más que la pelea y quedan por debajo de 60 FPS en la Ally.
- En la Ally la media supera los 60 FPS, pero a 1080p el 1% peor sigue cerca de 49.
- Las pantallas de controles, calibración, banda sonora y créditos siguen siendo las del juego.
- Al cambiar de página, el menú del juego repite la animación del arte durante medio segundo.
- El modo online no funciona.

## Informar de problemas

Abre una [issue](https://github.com/monscriser/UFC4MONS/issues) con la versión, el equipo, el sistema, el driver, la escena y los pasos. No envíes archivos del juego ni partidas.

## Créditos y licencias

Gracias a las personas y proyectos que dieron la base, las ideas y las herramientas:

**La base**

- [UFC4 Native Plus](https://github.com/abdullah-tech7/UFC4-Native-Plus): abdullah-tech7. El código del que partió UFC4MONS, con las dos ediciones y el desbloqueo de objetos.
- [UFC4-PC-Port](https://github.com/schans-arg/UFC4-PC-Port): schans-arg. El port original de UFC 4 para PC.
- SacredFire / bbport: T3CHNOLOG1C. El runtime que ejecuta el juego de PS4 como programa nativo.
- [shadPS4](https://github.com/shadps4-emu/shadPS4): Renderizador Vulkan, traducción de shaders y cachés de texturas y memoria.
- [UFC 3 PS4 Port](https://github.com/GNSB/UFC-3-PS4-PORT-LINUX-WINDOWS): GNSB. Renderizador integrado, lecturas diferidas y caché de pipelines del driver.

**Ideas y correcciones adaptadas**

- [UFC-4-PS4-PORT-LINUX](https://github.com/cgodoi/UFC-4-PS4-PORT-LINUX): cgodoi. Esperas del temporizador sin gastar CPU y estado de coma flotante de la consola.
- [PORTHEON](https://github.com/XAndromedaXR/PORTHEON): XAndromedaXR. Origen del ajuste de coma flotante y referencia de uso.
- [UFC4-Native-SteamDeck](https://github.com/DiM3NT0R/UFC4-Native-SteamDeck): DiM3NT0R. Hipótesis para chips AMD con gráficos integrados.
- [GOW3 Rehooked](https://github.com/cuesta4/GOW3rehooked): cuesta4. El menú del proyecto dentro del menú del juego, trofeos, AppImage y estudio de rendimiento.
- [bloodborne_pc](https://github.com/deadinside28/bloodborne_pc): deadinside28. Dibujo por etapas, grabación en varios hilos y método de medición.
- [UFC3MONS](https://github.com/monscriser/UFC3MONS): Launcher, reparto de tareas entre núcleos y la forma de esta página.
- [RecompLauncher](https://github.com/elripalda/RecompLauncher): elripalda. Instalación, logros y partidas desde el launcher de la comunidad.

**Ports que estudiamos**

[ps4_core](https://github.com/HayatoG/ps4_core) · [tlou_pc](https://github.com/HayatoG/tlou_pc) · [tlou-remastered-pc](https://github.com/ravencaio/tlou-remastered-pc) · [gow3_pc](https://github.com/marcussacana/gow3_pc) · GOW3 Linux · [SpartanPort](https://github.com/FelipePrado0/SpartanPort) · [bloodborne-runtime](https://github.com/bloodborne-native/bloodborne-runtime) · [bloodborne-recomp](https://github.com/bloodborne-native/bloodborne-recomp) · [bloodborne_linux](https://github.com/ayozetr/bloodborne_linux) · [shadPS4 Bloodborne DLSS FSR](https://github.com/eFMann/shadPS4-Bloodborne-DLSS-FSR) · [CTR-NitroFueled-PC](https://github.com/GetLostIn/CTR-NitroFueled-PC) · [uncharted_pc](https://github.com/Supermedo/uncharted_pc) · [Uncharted Collection PC port](https://github.com/bc160201983/Uncharted-The-Nathan-Drake-Collection-PC-port) · [driveclub-recomp](https://github.com/overkilllabs3/driveclub-recomp) · [NHL 21 PS4 Port](https://github.com/thegh0sts/NHL-21-PS4-PORT) · [PS4Recomp](https://github.com/wie-project/PS4Recomp)

**Bibliotecas y herramientas**

- [AMD FidelityFX](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK): nitidez y escala de imagen.
- [SMAA](https://github.com/iryoku/smaa): el suavizado por defecto.
- [Dear ImGui](https://github.com/ocornut/imgui): interfaz del launcher.
- [SDL](https://github.com/libsdl-org/SDL): ventana, mandos y sonido.
- [Vulkan Memory Allocator](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator): memoria de la tarjeta.
- [sirit](https://github.com/shadps4-emu/sirit): escritura de shaders SPIR-V.
- [xbyak](https://github.com/herumi/xbyak): generación de código.
- [Zydis](https://github.com/zyantific/zydis): lectura de instrucciones.
- [LibAtrac9](https://github.com/Thealexbarney/LibAtrac9): audio de la consola.
- [minimp3](https://github.com/lieff/minimp3): audio MP3.
- Boost, fmt, miniz, robin-map, magic_enum, xxHash, half: las piezas que sostienen el resto.
- [Mesa RADV](https://docs.mesa3d.org/drivers/radv.html): el driver Vulkan de la Ally y el compilador usado en las estimaciones.
- [CachyOS](https://cachyos.org/): el sistema de las pruebas en la ROG Ally.
- [GCC](https://gcc.gnu.org/): compilación guiada por perfil en Linux.
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw): compilación para Windows.
- [XERJ](https://xerj.org/): búsqueda local de código.
- [Barlow](https://github.com/jpt/barlow): tipografía del launcher y de esta página.
- Mano Edits: diseño de esta página, con lecciones de @jorgedaweb y guías de Emil Kowalski e Impeccable.

El código sigue la [GPL-2.0](LICENSE), como los proyectos de los que viene. Cada componente de terceros mantiene su licencia: mira los [avisos de terceros](THIRD_PARTY_NOTICES.md).

UFC4MONS es un proyecto de la comunidad, sin relación con Electronic Arts, UFC o Sony, ni aprobado por ellos. Los nombres, marcas, arte y contenido del juego pertenecen a sus dueños, y este repositorio no concede licencia sobre ellos.

---

<h2 align="center">🎆 Feliz 2027 🥊</h2>

<p align="center">Que el año nuevo te encuentre con la guardia alta y el corazón ligero. Que cada caída se vuelva historia, que todo asalto difícil termine y que siempre haya alguien bueno en tu esquina.</p>
<p align="center">Gracias a quien probó, avisó, enseñó y abrió su propio código. Este proyecto también es de ustedes.</p>
<p align="center"><b>Feliz Año Nuevo. UFC4MONS.</b></p>
