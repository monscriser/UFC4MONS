# UFC4MONS: EA SPORTS UFC 4 on PC, Windows and Linux

**English** · [Português (Brasil)](README.pt-BR.md) · [Español](README.es.md)

### The PS4 version of UFC 4 running natively on Windows, Linux and the ROG Ally

[**Download**](https://github.com/monscriser/UFC4MONS/releases/latest) · [Website](https://monscriser.github.io/UFC4MONS/) · [Report a problem](https://github.com/monscriser/UFC4MONS/issues)

<p align="center">
  <img src="docs/img/banner.jpg" width="100%" alt="UFC4MONS">
</p>

**UFC4MONS** is an unofficial project that runs the PS4 version of EA SPORTS UFC 4 as a native PC program. It starts from [UFC4 Native Plus](https://github.com/abdullah-tech7/UFC4-Native-Plus) and adds its own menu inside the game, a full launcher, shaders prepared before the fight and a lot of work to use less CPU and less GPU.

> 🎯 **Main focus: the ROG Ally.** Every performance change is measured on the handheld, at 20 W and with high graphics. Windows PCs work too.
>
> The game is not included. You need your own extracted copy: CUSA14209 or CUSA14204, version 28.00.

<p align="center">
  <img src="docs/img/1.0/launcher-home.en.jpg" width="49%" alt="Launcher: Home">
  <img src="docs/img/home.jpg" width="49%" alt="UFC 4 main menu with the UFC4MONS entry">
</p>
<p align="center">
  <img src="docs/img/walkout.jpg" width="49%" alt="Fighter walkout">
  <img src="docs/img/fight.jpg" width="49%" alt="Exchange in the first round">
</p>
<p align="center"><sub>Home · Home screen with the career · Walkout · Fight</sub></p>

## Highlights

- **ROG Ally at 20 W, high graphics: 91.6 FPS at 720p and 69.2 at 1080p** on average, fight time only.
- **UFC4MONS menu inside the game itself**, in place of the online mode: picture, controls, audio, trophies and cheats, in the look of UFC 4.
- **Shaders prepared before the fight**, with the progress on screen, or straight from the launcher, without opening the game.
- **A full launcher** in English, Portuguese and Spanish, for mouse, touch and controller.
- **From 540p to 4K**, with SMAA, FXAA, MSAA, texture filtering up to 16x and uncapped FPS.
- **28 offline trophies**, a save editor with automatic backups, and saves brought from shadPS4 and UFC4 Native.

## Performance

**Real matches on a ROG Ally (Z1 Extreme, 16 GB, CachyOS) at 20 W**, with shadows, crowd and effects on, no frame limit, no FSR and no frame generation. Only fight time counts.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/img/1.0/ally.en.dark.svg">
  <img src="docs/img/1.0/ally.en.light.svg" alt="ROG Ally at 20 W: FPS in fights">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/img/1.0/ally-builds.en.dark.svg">
  <img src="docs/img/1.0/ally-builds.en.light.svg" alt="ROG Ally at 20 W: scenes of the same weight, one day later">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/img/1.0/pc.en.dark.svg">
  <img src="docs/img/1.0/pc.en.light.svg" alt="On the PC: each fix, before and after">
</picture>

<details>
<summary><b>All the Ally numbers: power, GPU use, memory and temperature</b></summary>

| In fights | 720p | 1080p |
| --- | --- | --- |
| Average in fights | 91.6 FPS | 69.2 FPS |
| 1% low | 58.8 FPS | 48.6 FPS |
| Measured power | 20.0 W | 20.0 W |
| GPU use | 94 % | 99 % |
| GPU clock | 1,506 MHz | 1,471 MHz |
| CPU threads busy | 5.7 / 16 | 4.6 / 16 |
| Game RAM | 5.2 GB | 5.1 GB |
| Video memory | 2.9 GB | 2.9 GB |
| GPU temperature | 62 °C | 61 °C |

</details>

- The worst stop was 34 ms at 720p and 108 ms at 1080p. With fighter selection, walkouts and the final scene counted too, the 1% low is 51.6 and 36.3 FPS.
- The matches were played, not replayed: the comparison between builds is an indication. Ranges with less than a minute were left out; in the heaviest, with 11 s, the average fell from 50.6 to 48.0.
- At 1080p the GPU is the limit. The gains on the PC do not repeat in the same way on the Ally.

## Inside the game

<p align="center">
  <img src="docs/img/1.0/menu-visual.jpg" width="49%" alt="Visual page of the UFC4MONS menu">
  <img src="docs/img/1.0/menu-cheats.jpg" width="49%" alt="Cheats page of the UFC4MONS menu">
</p>
<p align="center">
  <img src="docs/img/1.0/select.jpg" width="49%" alt="Fighter selection">
  <img src="docs/img/1.0/shaders.jpg" width="49%" alt="Title screen with the shaders ready">
</p>
<p align="center">
  <img src="docs/img/kick.jpg" width="32%" alt="Body kick">
  <img src="docs/img/corner.jpg" width="32%" alt="Fighter in the octagon">
  <img src="docs/img/arena_lights.jpg" width="32%" alt="Arena lights">
</p>
<p align="center"><sub>Visual page · Cheats page · Fighter selection · Shaders ready at the start · Body kick · Introduction · Arena</sub></p>

## Launcher

<p align="center">
  <img src="docs/img/1.0/launcher-graphics.en.jpg" width="49%" alt="Launcher: Graphics">
  <img src="docs/img/1.0/launcher-performance.en.jpg" width="49%" alt="Launcher: Performance">
</p>
<p align="center">
  <img src="docs/img/1.0/launcher-cheats.en.jpg" width="49%" alt="Launcher: Cheats and save editor">
  <img src="docs/img/1.0/launcher-trophies.en.jpg" width="49%" alt="Launcher: Trophies">
</p>
<p align="center"><sub>Graphics · Performance · Cheats and save editor · Trophies</sub></p>

## Quick overview

| Feature | Status |
| --- | --- |
| **Windows** | Windows 11, as a zip: extract and open |
| **Linux** | AppImage; ROG Ally in Steam Game Mode |
| **Editions** | CUSA14209 tested; CUSA14204 accepted, not tested with the game yet |
| **Resolution** | 540p, 720p, 900p, 1080p, 1440p and 4K, in a single option |
| **Picture** | SMAA, FXAA, MSAA 2x/4x; texture filtering 2x to 16x; brightness |
| **Effects** | Shadows, crowd, bloom, motion blur, film grain and vignette, one by one or by level |
| **FPS** | Uncapped, 60 or 30, with an optional counter |
| **Shaders** | Built once for your graphics card, with progress on screen |
| **Saves** | 5 automatic backups, export, import and a Career editor |
| **Trophies** | 28, offline, with notice and sound |
| **Input** | Xbox, DualSense, DualShock 4 and ROG Ally; two players; keyboard and mouse |
| **Steam** | Shortcut made by the launcher, with cover, banner, background, logo and icon |
| **RecompLauncher** | Integration file in the package: setup, settings, saves and achievements |
| **Out of scope** | Frame generation and PKG installer |

## Everything done so far

### Performance

- The game copied data into pages in use by the GPU and stopped the frame to wait for it. The copy is now made directly: on the PC, from 113.7 to 143.8 FPS in fights and from 62.6 to 82.1 in the 1% low (3 runs of 120 s).
- The draw thread waits only for the copy that holds the bytes it needs, found by address: from 160.2 to 191.7 FPS on the PC, at 720p. On the Ally, that search fell from 8.7% to 2.7% of the thread's time at 720p.
- Game writes next to GPU data no longer stop the picture: in the fighter selection on the PC, waits above 2 ms fell from 795 to 44 every 10 s.
- Game jobs that spun without work now sleep sooner: 18% fewer CPU cycles per frame at 60 FPS (PC).
- Linux: watching memory writes went from 129 µs to 6.8 µs each (isolated test).
- Linux: build guided by a profile recorded on the Ally itself, with 14% less CPU per draw.
- AMD graphics: whole memory reads, 49% fewer reads in fights by the compiler's estimate.
- Anti-aliasing writes straight to the final image, in the game's own precision; textures go up in batches; the driver cache is saved little by little.

### Shaders and stutter

- A list of 707 shaders, collected by playing. It only holds identifiers, with no game code: each machine builds its own.
- Freeze when entering the first fight, on the PC with an empty cache: from 1,534 to 1,638 ms down to 64 to 191 ms.
- New shaders are translated ahead on several threads, and the first start shows the progress.
- **Prepare shaders** in the launcher reads the game files without running the game, with a progress bar, and can be stopped.

### Picture

- A single resolution for scene and window, from 540p to 4K. The default is true 1080p.
- SMAA by default, with FXAA and MSAA 2x/4x; texture filtering off, 2x, 4x, 8x or 16x.
- High, Medium and Low levels, or each effect on its own, plus picture brightness.

### In-game menu

- The **UFC4MONS** entry takes the place of the online mode, with the pages Visual, Controls, Audio, Game, Trophies and Cheats.
- What can change at once does; what needs a restart asks now or later and goes straight back to the game.
- The home screen alternates trophies and career: your fighter, wins, next fight and their @.
- **Quit game** in the main menu, with a confirmation.
- Changing the fighter in the selection takes 398 ms, down from 865 ms (PC).

### Launcher

- Choose the folder and it prepares everything by itself. Your copy of the game is only read, never changed.
- Seven tabs: Home, Graphics, Performance, Trophies, Cheats, Controls and System.
- Closes when the game opens and comes back if something goes wrong, with the reason and a report in Downloads, without your name or save.
- Updates from the downloaded package, checks it first and returns to the previous version if it fails.
- Optional performance recording, off by default: makes a zip in Downloads, without video.

### Saves and cheats

- Automatic backup when the game opens and closes, if the save changed. The last 5 are kept.
- One button imports saves from shadPS4, UFC4 Native or an exported file, showing the fighter and the date first.
- Career editor: evolution points and money, with a copy before writing.
- Unlock fighters and store items, skip the opening video and skip the fighters' entrance. All off by default.

### Trophies and controls

- 28 trophies kept on your device, with notice and sound; those that depended on the servers have an offline equivalent.
- Xbox or PlayStation icons inside the game, vibration, and a second player who joins by pressing a button on another controller.
- Keyboard, and the mouse in place of the sticks.

### Fixed

- Green, purple or striped skin in the fighter selection.
- Server notices and the Career message that came back after training.
- Duplicated minimize and close buttons in the launcher.
- Texture copies and renderer stability, with fixes brought from shadPS4 and other ports.
- Folders with Russian, Chinese, Japanese or Korean names are shown correctly in the launcher.

## Timeline

```
Dec 25 ── automatic measurement of fights on Windows · first 120 s comparisons
Dec 28 ── driver pipeline cache · offline trophies · first launcher · fixes from shadPS4 and the UFC 3 port
Dec 29 ── true 1080p · SMAA, FXAA and MSAA · copies without stopping the frame · launcher by controller and touch · CUSA14204
Dec 30 ── UFC4MONS menu inside the game · RecompLauncher · the Ally's profile in the build · shaders before the fight
Dec 30 ── 540p and 720p · fighters' skin fixed · saves from shadPS4 · error report · faster selection
Dec 31 ── shaders without opening the game · draw thread waits cut · single resolution
1.0.0  ── first public release
```

## Install

1. Download [`UFC4MONS-Windows-x64.zip`](https://github.com/monscriser/UFC4MONS/releases/latest/download/UFC4MONS-Windows-x64.zip) or [`UFC4MONS-Linux-x64.AppImage`](https://github.com/monscriser/UFC4MONS/releases/latest/download/UFC4MONS-Linux-x64.AppImage).
2. **Windows:** extract the zip to a folder of its own and open `launcher.exe`.<br>**Linux and ROG Ally:** allow the AppImage to run (`chmod +x UFC4MONS*.AppImage`) and open it.
3. Point it to the folder of **your** copy, the one with `eboot.bin` and `sce_sys`. The preparation is automatic.
4. Optional: in **System**, prepare the shaders and create the Steam shortcut. Then, **Play**.

GitHub's **Download ZIP** button downloads the source code, not the ready program.

## Requirements

**Estimated minimum.** Worked out from the ROG Ally for an average near 60 FPS in fights, at 720p and high graphics. It is an estimate: apart from the Ally's Radeon 780M, nothing on this list was tested.

|   |   |
| --- | --- |
| **Game** | Your own extracted PS4 copy. No game file is included. |
| **Processor** | 6 cores and 12 threads with AVX2, such as Ryzen 5 3600 or Core i5-10400. |
| **Graphics card** | Vulkan 1.3 and 4 GB, such as GeForce GTX 1650 or Radeon RX 6400. Integrated: Radeon 780M. |
| **Memory** | 16 GB of RAM. |
| **Disk** | SSD with 35 GB free, counting the 30 GB of the extracted game. |
| **System** | Windows 11, or Linux with glibc 2.38 or newer. |

**Where it has run**

|   |   |
| --- | --- |
| **Handheld** | ROG Ally: Ryzen Z1 Extreme, Radeon 780M, 16 GB, CachyOS. |
| **PC** | GeForce RTX 5060 Ti, Windows 11. |
| **Memory** | On the Ally the game uses about 5 GB of RAM and 3 GB of video memory. |

## Known limitations

- Walkout scenes are heavier than the fight and stay below 60 FPS on the Ally.
- The CUSA14204 edition is accepted, but not tested with the game yet.
- Online play does not work.
- Changing the resolution needs a restart of the game.
- The commands, calibration, soundtrack and credits screens are still the game's own.

## Building from source

Windows and Linux are both built on Linux or WSL. Clone with the submodules: `git clone --recursive`.

|   |   |
| --- | --- |
| **Windows** | `bash scripts/build-windows.sh`, `python tools/package_ufc4mons_windows.py --strip --zip` |
| **Linux** | `bash scripts/build-appimage-ufc4mons.sh` |
| **Tests** | `tests/`, `tools/qa_ufc4_*.py` |

### Repository layout

| Path | Contents |
| --- | --- |
| `launcher/ufc4mons/` | Launcher, texts in the three languages and shader list |
| `src/` | Runtime that runs the game, in-game menu, input and trophies |
| `gpu/` | Vulkan renderer and shader translation |
| `tools/` | Saves, updates, measurement, in-game tests and the generator of this page |
| `scripts/`, `packaging/` | Builds and packages |
| `docs/` | RecompLauncher integration, pictures and charts |
| `tests/` | Automatic tests |

## Report a problem

Open an [issue](https://github.com/monscriser/UFC4MONS/issues) with the version, device, system, graphics card and driver, the scene and the steps. If the game closed by itself, attach the `UFC4MONS-erro-*.zip` the launcher left in Downloads. Never send game files.

## Credits and licensing

Thanks to the people and projects that gave the base, the ideas and the tools:

**The base**

- [UFC4 Native Plus](https://github.com/abdullah-tech7/UFC4-Native-Plus): abdullah-tech7. The code UFC4MONS started from, with both editions and the item unlock.
- [UFC4-PC-Port](https://github.com/schans-arg/UFC4-PC-Port): schans-arg. The original UFC 4 port to PC.
- SacredFire / bbport: T3CHNOLOG1C. The runtime that runs the PS4 game as a native program.
- [shadPS4](https://github.com/shadps4-emu/shadPS4): Vulkan renderer, shader translation, and texture and buffer caches.
- [UFC 3 PS4 Port](https://github.com/GNSB/UFC-3-PS4-PORT-LINUX-WINDOWS): GNSB. Integrated renderer, deferred readbacks and driver pipeline cache.

**Ideas and adapted fixes**

- [UFC-4-PS4-PORT-LINUX](https://github.com/cgodoi/UFC-4-PS4-PORT-LINUX): cgodoi. Timer waits that do not burn CPU and the console's floating-point state.
- [PORTHEON](https://github.com/XAndromedaXR/PORTHEON): XAndromedaXR. Origin of the floating-point setting and a usability reference.
- [UFC4-Native-SteamDeck](https://github.com/DiM3NT0R/UFC4-Native-SteamDeck): DiM3NT0R. Hypotheses for AMD chips with integrated graphics.
- [GOW3 Rehooked](https://github.com/cuesta4/GOW3rehooked): cuesta4. The project's menu inside the game's own menu, trophies, AppImage and performance study.
- [bloodborne_pc](https://github.com/deadinside28/bloodborne_pc): deadinside28. Staged drawing, multi-thread recording and profiling method.
- [UFC3MONS](https://github.com/monscriser/UFC3MONS): Launcher, splitting work between cores and the shape of this page.
- [RecompLauncher](https://github.com/elripalda/RecompLauncher): elripalda. Install, achievements and saves from the community launcher.

**Ports we studied**

[ps4_core](https://github.com/HayatoG/ps4_core) · [tlou_pc](https://github.com/HayatoG/tlou_pc) · [tlou-remastered-pc](https://github.com/ravencaio/tlou-remastered-pc) · [gow3_pc](https://github.com/marcussacana/gow3_pc) · GOW3 Linux · [SpartanPort](https://github.com/FelipePrado0/SpartanPort) · [bloodborne-runtime](https://github.com/bloodborne-native/bloodborne-runtime) · [bloodborne-recomp](https://github.com/bloodborne-native/bloodborne-recomp) · [bloodborne_linux](https://github.com/ayozetr/bloodborne_linux) · [shadPS4 Bloodborne DLSS FSR](https://github.com/eFMann/shadPS4-Bloodborne-DLSS-FSR) · [CTR-NitroFueled-PC](https://github.com/GetLostIn/CTR-NitroFueled-PC) · [uncharted_pc](https://github.com/Supermedo/uncharted_pc) · [Uncharted Collection PC port](https://github.com/bc160201983/Uncharted-The-Nathan-Drake-Collection-PC-port) · [driveclub-recomp](https://github.com/overkilllabs3/driveclub-recomp) · [NHL 21 PS4 Port](https://github.com/thegh0sts/NHL-21-PS4-PORT) · [PS4Recomp](https://github.com/wie-project/PS4Recomp)

**Libraries and tools**

- [AMD FidelityFX](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK): sharpening and image scaling.
- [SMAA](https://github.com/iryoku/smaa): the default anti-aliasing.
- [Dear ImGui](https://github.com/ocornut/imgui): launcher interface.
- [SDL](https://github.com/libsdl-org/SDL): window, controllers and sound.
- [Vulkan Memory Allocator](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator): graphics memory.
- [sirit](https://github.com/shadps4-emu/sirit): SPIR-V shader writer.
- [xbyak](https://github.com/herumi/xbyak): code generation.
- [Zydis](https://github.com/zyantific/zydis): instruction decoding.
- [LibAtrac9](https://github.com/Thealexbarney/LibAtrac9): console audio.
- [minimp3](https://github.com/lieff/minimp3): MP3 audio.
- Boost, fmt, miniz, robin-map, magic_enum, xxHash, half: the parts that hold up the rest.
- [Mesa RADV](https://docs.mesa3d.org/drivers/radv.html): the Ally's Vulkan driver and the compiler used for estimates.
- [CachyOS](https://cachyos.org/): the system of the ROG Ally tests.
- [GCC](https://gcc.gnu.org/): profile-guided build on Linux.
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw): Windows build.
- [XERJ](https://xerj.org/): local code search.
- [Barlow](https://github.com/jpt/barlow): typeface of the launcher and of this page.
- Mano Edits: design of this page, with lessons from @jorgedaweb and guides by Emil Kowalski and Impeccable.

The code follows the [GPL-2.0](LICENSE), like the projects it comes from. Each component keeps its own licence: see the [third-party notices](THIRD_PARTY_NOTICES.md).

UFC4MONS is a community project, not affiliated with or endorsed by Electronic Arts, the UFC or Sony. Game names, marks, artwork and content belong to their owners, and this repository grants no licence to them.

---

<h2 align="center">🎆 Happy 2027 🥊</h2>

<p align="center">May the new year find you with your guard up and a light heart. May every fall become a story, every hard round come to an end, and may there always be someone good in your corner.</p>
<p align="center">Thank you to everyone who tested, reported, taught and opened their own code. This project is yours too.</p>
<p align="center"><b>Happy New Year. UFC4MONS.</b></p>
