# UFC4MONS: EA SPORTS UFC 4 en PC, Windows y Linux

[English](README.md) · [Português (Brasil)](README.pt-BR.md) · **Español**

### El UFC 4 de PS4 funcionando de forma nativa en Windows, Linux y la ROG Ally

[**Descargar**](https://github.com/monscriser/UFC4MONS/releases/latest) · [Sitio web](https://monscriser.github.io/UFC4MONS/es/) · [Informar de un problema](https://github.com/monscriser/UFC4MONS/issues)

<p align="center">
  <img src="docs/img/banner.jpg" width="100%" alt="UFC4MONS">
</p>

**UFC4MONS** es un proyecto no oficial que ejecuta la versión de PS4 de EA SPORTS UFC 4 como programa nativo de PC. Parte de [UFC4 Native Plus](https://github.com/abdullah-tech7/UFC4-Native-Plus) y añade un menú propio dentro del juego, un launcher completo, shaders preparados antes de la pelea y mucho trabajo para gastar menos procesador y menos tarjeta gráfica.

> 🎯 **Foco principal: la ROG Ally.** Cada cambio de rendimiento se mide en la portátil, a 20 W y con gráficos en alto. Los PC con Windows también funcionan.
>
> El juego no está incluido. Necesitas tu propia copia extraída: CUSA14209 o CUSA14204, versión 28.00.

<p align="center">
  <img src="docs/img/1.0/launcher-home.es.jpg" width="49%" alt="Launcher: Inicio">
  <img src="docs/img/home.jpg" width="49%" alt="Menú principal de UFC 4 con la entrada UFC4MONS">
</p>
<p align="center">
  <img src="docs/img/walkout.jpg" width="49%" alt="Entrada del luchador en la arena">
  <img src="docs/img/fight.jpg" width="49%" alt="Intercambio de golpes en el primer asalto">
</p>
<p align="center"><sub>Inicio · Pantalla inicial con la carrera · Entrada · Pelea</sub></p>

## Lo más destacado

- **ROG Ally a 20 W, gráficos en alto: 91,6 FPS en 720p y 69,2 en 1080p** de media, solo el tiempo de pelea.
- **Menú UFC4MONS dentro del propio juego**, en lugar del modo en línea: imagen, controles, audio, trofeos y trucos, con el aspecto de UFC 4.
- **Shaders preparados antes de la pelea**, con el progreso en pantalla, o directamente desde el launcher, sin abrir el juego.
- **Un launcher completo** en español, inglés y portugués, para ratón, pantalla táctil y mando.
- **De 540p a 4K**, con SMAA, FXAA, MSAA, filtro de texturas hasta 16x y FPS sin límite.
- **28 trofeos sin conexión**, editor de partida con copias automáticas e importación desde shadPS4 y UFC4 Native.

## Rendimiento

**Partidas reales en una ROG Ally (Z1 Extreme, 16 GB, CachyOS) a 20 W**, con sombras, público y efectos activados, sin límite de FPS, sin FSR y sin frame generation. Solo cuenta el tiempo de pelea.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/img/1.0/ally.es.dark.svg">
  <img src="docs/img/1.0/ally.es.light.svg" alt="ROG Ally a 20 W: FPS en la pelea">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/img/1.0/ally-builds.es.dark.svg">
  <img src="docs/img/1.0/ally-builds.es.light.svg" alt="ROG Ally a 20 W: escenas del mismo peso, un día después">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/img/1.0/pc.es.dark.svg">
  <img src="docs/img/1.0/pc.es.light.svg" alt="En el PC: cada corrección, antes y después">
</picture>

<details>
<summary><b>Todos los números de la Ally: consumo, uso de la tarjeta, memoria y temperatura</b></summary>

| En la pelea | 720p | 1080p |
| --- | --- | --- |
| Media en la pelea | 91,6 FPS | 69,2 FPS |
| 1% peores | 58,8 FPS | 48,6 FPS |
| Consumo medido | 20,0 W | 20,0 W |
| Uso de la GPU | 94 % | 99 % |
| Reloj de la GPU | 1.506 MHz | 1.471 MHz |
| Hilos de CPU ocupados | 5,7 / 16 | 4,6 / 16 |
| RAM del juego | 5,2 GB | 5,1 GB |
| Memoria de vídeo | 2,9 GB | 2,9 GB |
| Temperatura de la GPU | 62 °C | 61 °C |

</details>

- El peor parón fue de 34 ms en 720p y de 108 ms en 1080p. Contando también selección, entrada y escena final, el 1% peor es de 51,6 y 36,3 FPS.
- Las partidas se jugaron, no se repitieron: la comparación entre builds es una indicación. Se dejaron fuera los rangos de menos de un minuto; en el más pesado, con 11 s, la media bajó de 50,6 a 48,0.
- En 1080p el límite es la tarjeta gráfica. Las mejoras del PC no se repiten igual en la Ally.

## Dentro del juego

<p align="center">
  <img src="docs/img/1.0/menu-visual.jpg" width="49%" alt="Página Visual del menú UFC4MONS">
  <img src="docs/img/1.0/menu-cheats.jpg" width="49%" alt="Página Trucos del menú UFC4MONS">
</p>
<p align="center">
  <img src="docs/img/1.0/select.jpg" width="49%" alt="Selección de luchador">
  <img src="docs/img/1.0/shaders.jpg" width="49%" alt="Pantalla de título con los shaders listos">
</p>
<p align="center">
  <img src="docs/img/kick.jpg" width="32%" alt="Patada al cuerpo">
  <img src="docs/img/corner.jpg" width="32%" alt="Luchador en el octágono">
  <img src="docs/img/arena_lights.jpg" width="32%" alt="Luces de la arena">
</p>
<p align="center"><sub>Página Visual · Página Trucos · Selección de luchador · Shaders listos al inicio · Patada al cuerpo · Presentación · Arena</sub></p>

## Launcher

<p align="center">
  <img src="docs/img/1.0/launcher-graphics.es.jpg" width="49%" alt="Launcher: Gráficos">
  <img src="docs/img/1.0/launcher-performance.es.jpg" width="49%" alt="Launcher: Rendimiento">
</p>
<p align="center">
  <img src="docs/img/1.0/launcher-cheats.es.jpg" width="49%" alt="Launcher: Trucos y editor de partida">
  <img src="docs/img/1.0/launcher-trophies.es.jpg" width="49%" alt="Launcher: Trofeos">
</p>
<p align="center"><sub>Gráficos · Rendimiento · Trucos y editor de partida · Trofeos</sub></p>

## Vista rápida

| Función | Estado |
| --- | --- |
| **Windows** | Windows 11, en zip: extrae y abre |
| **Linux** | AppImage; ROG Ally en el modo de juego de Steam |
| **Ediciones** | CUSA14209 probada; CUSA14204 aceptada, aún sin probar con el juego |
| **Resolución** | 540p, 720p, 900p, 1080p, 1440p y 4K, en una sola opción |
| **Imagen** | SMAA, FXAA, MSAA 2x/4x; filtro de texturas 2x a 16x; brillo |
| **Efectos** | Sombras, público, bloom, desenfoque, grano y viñeta, uno a uno o por nivel |
| **FPS** | Sin límite, 60 o 30, con contador opcional |
| **Shaders** | Montados una vez para tu tarjeta, con progreso en pantalla |
| **Partidas** | 5 copias automáticas, exportar, importar y editor de la Carrera |
| **Trofeos** | 28, sin conexión, con aviso y sonido |
| **Controles** | Xbox, DualSense, DualShock 4 y ROG Ally; dos jugadores; teclado y ratón |
| **Steam** | Acceso directo creado por el launcher, con portada, banner, fondo, logo e icono |
| **RecompLauncher** | Archivo de integración en el paquete: preparación, ajustes, partidas y logros |
| **Fuera del proyecto** | Frame generation e instalador de PKG |

## Todo lo que ya se hizo

### Rendimiento

- El juego copiaba datos a páginas usadas por la tarjeta y paraba el cuadro para esperarla. Ahora la copia se hace directamente: en el PC, de 113,7 a 143,8 FPS en la pelea y de 62,6 a 82,1 en el 1% peor (3 rondas de 120 s).
- El hilo de dibujos espera solo la copia que contiene los bytes que necesita, encontrada por su dirección: de 160,2 a 191,7 FPS en el PC, en 720p. En la Ally, esa búsqueda bajó del 8,7% al 2,7% del tiempo del hilo en 720p.
- Las escrituras del juego junto a datos de la tarjeta ya no paran la imagen: en la selección de luchadores en el PC, las esperas de más de 2 ms bajaron de 795 a 44 cada 10 s.
- Las tareas del juego que giraban sin trabajo ahora duermen antes: un 18% menos de ciclos de procesador por cuadro a 60 FPS (PC).
- Linux: vigilar cada escritura de memoria pasó de 129 µs a 6,8 µs (prueba aislada).
- Linux: compilación guiada por un perfil grabado en la propia Ally, con un 14% menos de procesador por dibujo.
- Tarjetas AMD: lecturas de memoria enteras, un 49% menos de lecturas en la pelea según la estimación del compilador.
- El suavizado escribe directamente en la imagen final, con la precisión del propio juego; las texturas suben en lotes; la caché del driver se guarda poco a poco.

### Shaders y parones

- Una lista propia de 707 shaders, recogida jugando. Solo lleva identificadores, sin código del juego: cada máquina monta los suyos.
- Parón al entrar en la primera pelea, en el PC y sin caché: de 1.534 a 1.638 ms a entre 64 y 191 ms.
- Los shaders nuevos se traducen por adelantado en varios hilos, y el primer inicio muestra el progreso.
- **Preparar shaders** en el launcher lee los archivos del juego sin ejecutarlo, con barra de progreso, y se puede detener.

### Imagen

- Una sola resolución para la escena y la ventana, de 540p a 4K. Por defecto, 1080p reales.
- SMAA por defecto, con FXAA y MSAA 2x/4x; filtro de texturas desactivado, 2x, 4x, 8x o 16x.
- Niveles Alto, Medio y Bajo, o cada efecto por separado, además del brillo de la imagen.

### Menú dentro del juego

- La entrada **UFC4MONS** ocupa el lugar del modo en línea, con las páginas Visual, Controles, Audio, Juego, Trofeos y Trucos.
- Lo que puede cambiar al momento, cambia; lo que necesita reiniciar pregunta si ahora o después y vuelve directo al juego.
- La pantalla inicial alterna trofeos y carrera: tu luchador, victorias, próxima pelea y su @.
- **Salir del juego** en el menú principal, con confirmación.
- Cambiar de luchador en la selección tarda 398 ms, antes 865 ms (PC).

### Launcher

- Elige la carpeta y lo prepara todo solo. Tu copia del juego solo se lee, nunca se modifica.
- Siete pestañas: Inicio, Gráficos, Rendimiento, Trofeos, Trucos, Controles y Sistema.
- Se cierra al abrir el juego y vuelve si algo falla, con el motivo y un informe en Descargas, sin tu nombre ni tu partida.
- Se actualiza con el paquete descargado, lo comprueba antes y vuelve a la versión anterior si falla.
- Registro de rendimiento opcional, desactivado por defecto: genera un zip en Descargas, sin vídeo.

### Partidas y trucos

- Copia automática al abrir y al cerrar el juego, si la partida cambió. Se guardan las 5 últimas.
- Un botón importa partidas de shadPS4, UFC4 Native o un archivo exportado, y antes muestra el luchador y la fecha.
- Editor de la Carrera: puntos de evolución y dinero, con copia antes de escribir.
- Desbloquear luchadores y objetos de la tienda, saltar el vídeo de apertura y saltar la entrada de los luchadores. Todo desactivado por defecto.

### Trofeos y controles

- 28 trofeos guardados en tu equipo, con aviso y sonido; los que dependían de los servidores tienen un equivalente sin conexión.
- Iconos de Xbox o PlayStation dentro del juego, vibración y un segundo jugador que entra pulsando un botón en otro mando.
- Teclado, y el ratón en lugar de los sticks.

### Corregido

- Piel verde, morada o a rayas en la selección de luchador.
- Avisos de servidor y el mensaje de la Carrera que volvía tras el entrenamiento.
- Botones de minimizar y cerrar duplicados en el launcher.
- Copias de texturas y estabilidad del renderizador, con correcciones traídas de shadPS4 y de otros ports.
- Las carpetas con nombres en ruso, chino, japonés o coreano se ven bien en el launcher.

## Línea de tiempo

```
25/12 ── medición automática de peleas en Windows · primeras comparaciones de 120 s
28/12 ── caché de pipelines del driver · trofeos sin conexión · primer launcher · correcciones de shadPS4 y del port de UFC 3
29/12 ── 1080p reales · SMAA, FXAA y MSAA · copias sin parar el cuadro · launcher con mando y pantalla táctil · CUSA14204
30/12 ── menú UFC4MONS dentro del juego · RecompLauncher · perfil de la Ally en la compilación · shaders antes de la pelea
30/12 ── 540p y 720p · piel de los luchadores corregida · partidas de shadPS4 · informe de error · selección más rápida
31/12 ── shaders sin abrir el juego · esperas del hilo de dibujos recortadas · resolución única
1.0.0 ── primera versión pública
```

## Cómo instalar

1. Descarga [`UFC4MONS-Windows-x64.zip`](https://github.com/monscriser/UFC4MONS/releases/latest/download/UFC4MONS-Windows-x64.zip) o [`UFC4MONS-Linux-x64.AppImage`](https://github.com/monscriser/UFC4MONS/releases/latest/download/UFC4MONS-Linux-x64.AppImage).
2. **Windows:** extrae el zip en una carpeta propia y abre `launcher.exe`.<br>**Linux y ROG Ally:** permite ejecutar el AppImage (`chmod +x UFC4MONS*.AppImage`) y ábrelo.
3. Indica la carpeta de **tu** copia, la que tiene `eboot.bin` y `sce_sys`. La preparación es automática.
4. Opcional: en **Sistema**, prepara los shaders y crea el acceso directo de Steam. Después, **Jugar**.

El botón **Download ZIP** de GitHub descarga el código, no el programa listo.

## Requisitos

**Mínimo estimado.** Cálculo hecho a partir de la ROG Ally para una media cercana a 60 FPS en la pelea, a 720p y gráficos en alto. Es una estimación: salvo la Radeon 780M de la Ally, nada de esta lista se probó.

|   |   |
| --- | --- |
| **Juego** | Tu propia copia de PS4 extraída. Aquí no viene ningún archivo del juego. |
| **Procesador** | 6 núcleos y 12 hilos con AVX2, como Ryzen 5 3600 o Core i5-10400. |
| **Tarjeta gráfica** | Vulkan 1.3 y 4 GB, como GeForce GTX 1650 o Radeon RX 6400. Integrada: Radeon 780M. |
| **Memoria** | 16 GB de RAM. |
| **Disco** | SSD con 35 GB libres, contando los 30 GB del juego extraído. |
| **Sistema** | Windows 11, o Linux con glibc 2.38 o más nuevo. |

**Dónde ya funcionó**

|   |   |
| --- | --- |
| **Portátil** | ROG Ally: Ryzen Z1 Extreme, Radeon 780M, 16 GB, CachyOS. |
| **PC** | GeForce RTX 5060 Ti, Windows 11. |
| **Memoria** | En la Ally el juego usa unos 5 GB de RAM y 3 GB de vídeo. |

## Limitaciones conocidas

- Las escenas de entrada son más pesadas que la pelea y quedan por debajo de 60 FPS en la Ally.
- La edición CUSA14204 se acepta, pero aún no se ha probado con el juego.
- El modo en línea no funciona.
- Cambiar la resolución requiere reiniciar el juego.
- Las pantallas de comandos, calibración, banda sonora y créditos siguen siendo las del juego.

## Compilar desde el código

Windows y Linux se compilan en Linux o en WSL. Clona con los submódulos: `git clone --recursive`.

|   |   |
| --- | --- |
| **Windows** | `bash scripts/build-windows.sh`, `python tools/package_ufc4mons_windows.py --strip --zip` |
| **Linux** | `bash scripts/build-appimage-ufc4mons.sh` |
| **Pruebas** | `tests/`, `tools/qa_ufc4_*.py` |

### Qué hay en cada carpeta

| Carpeta | Contenido |
| --- | --- |
| `launcher/ufc4mons/` | Launcher, textos en los tres idiomas y lista de shaders |
| `src/` | Runtime que ejecuta el juego, menú dentro del juego, controles y trofeos |
| `gpu/` | Renderizador Vulkan y traducción de shaders |
| `tools/` | Partidas, actualización, medición, pruebas dentro del juego y generación de esta página |
| `scripts/`, `packaging/` | Compilación y paquetes |
| `docs/` | Integración con RecompLauncher, imágenes y gráficos |
| `tests/` | Pruebas automáticas |

## Informar de un problema

Abre una [issue](https://github.com/monscriser/UFC4MONS/issues) con la versión, el equipo, el sistema, la tarjeta y el driver, la escena y los pasos. Si el juego se cerró solo, adjunta el `UFC4MONS-erro-*.zip` que el launcher dejó en Descargas. Nunca envíes archivos del juego.

## Créditos y licencias

Gracias a las personas y los proyectos que dieron la base, las ideas y las herramientas:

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

El código sigue la [GPL-2.0](LICENSE), como los proyectos de los que viene. Cada componente mantiene su propia licencia: consulta los [avisos de terceros](THIRD_PARTY_NOTICES.md).

UFC4MONS es un proyecto de la comunidad, sin relación con Electronic Arts, UFC o Sony, ni aprobado por ellos. Los nombres, marcas, artes y contenido del juego pertenecen a sus dueños, y este repositorio no concede licencia sobre ellos.

---

<h2 align="center">🎆 Feliz 2027 🥊</h2>

<p align="center">Que el año nuevo te encuentre con la guardia alta y el corazón ligero. Que cada caída se vuelva historia, que todo asalto difícil termine y que siempre haya alguien bueno en tu esquina.</p>
<p align="center">Gracias a quien probó, avisó, enseñó y abrió su propio código. Este proyecto también es de ustedes.</p>
<p align="center"><b>Feliz Año Nuevo. UFC4MONS.</b></p>
