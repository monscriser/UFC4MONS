# EA SPORTS UFC 4 - UFC4MONS

**English** · [Português (Brasil)](README.pt-BR.md) · [Español](README.es.md)

### Experimental native project for Windows and Linux, measured on the ROG Ally

<p align="center">
  <img src="docs/img/banner.jpg" width="100%" alt="UFC4MONS">
</p>

> 🎯 **Main focus: the ROG Ally.** UFC4MONS is built for the handheld first: every performance change is measured on it, at native 1080p and 20 W. Windows PCs work too.

**UFC4MONS** runs the PS4 version of EA SPORTS UFC 4 as a native program on Windows and Linux. It starts from [UFC4 Native Plus](https://github.com/abdullah-tech7/UFC4-Native-Plus) and adds a menu inside the game itself, a launcher, shaders prepared before the fight and a lot of work to use less CPU and less GPU. It is an unofficial project, and **no game file is included**: you need your own copy.

[Download](https://github.com/monscriser/UFC4MONS/releases) · [Project website](https://monscriser.github.io/UFC4MONS/) · [Report an issue](https://github.com/monscriser/UFC4MONS/issues)

<p align="center">
  <img src="docs/img/home.jpg" width="49%" alt="UFC 4 main menu with the UFC4MONS entry selected">
  <img src="docs/img/launcher-cheats.en.jpg" width="49%" alt="UFC4MONS launcher">
</p>
<p align="center">
  <img src="docs/img/walkout.jpg" width="49%" alt="A fighter walks into the arena">
  <img src="docs/img/kick.jpg" width="49%" alt="Body kick, first round">
</p>
<p align="center"><sub>UFC4MONS menu inside the game · Launcher · Arena walkout · Fight. Real captures at 1920×1080.</sub></p>

## Quick overview

| Feature | Status |
| --- | --- |
| Systems | Windows 11 (zip) and Linux (AppImage); ROG Ally in Steam Game Mode |
| Editions | CUSA14209, tested; CUSA14204, accepted and still untested with the game. Version 28.00 |
| Picture | Resolution at 540p, 720p, 900p, 1080p, 1440p or 4K; SMAA, FXAA, MSAA 2x/4x; texture filtering up to 16x; brightness |
| Effects | Shadows, crowd, bloom, motion blur, film grain and vignette, one by one or by level |
| FPS | Unlimited, 60 or 30. The fight keeps its speed at any of them |
| Shaders | Built on the first start, with progress on screen, from a list without game code |
| In-game menu | A UFC4MONS entry in the main menu: visual, controls, audio, game, trophies and cheats |
| Cheats and save | Evolution points, money, unlocked fighters, skipping the opening video and the fighters' entrance, save backup and restore |
| Trophies | Offline list with notice and sound |
| Controls | Xbox or PlayStation icons, two players, vibration, keyboard, and the mouse as sticks |
| Steam | Shortcut with cover, banner, background, logo and icon |
| RecompLauncher | Supported, with settings, saves and achievements |
| Out of scope | Frame generation and PKG installer |
| Game files | Not included |

## Performance

**Tested on the ROG Ally at 1080p and 720p, high graphics.** Ryzen Z1 Extreme and 16 GB, CachyOS, shadows, crowd and effects on, no frame limit, no FSR and no frame generation. Build 163 at 20 W, fight time only.

| In fights | 1080p | 720p |
| --- | --- | --- |
| Average in fights | 69.2 FPS | 91.6 FPS |
| 1% low | 48.6 FPS | 58.8 FPS |
| Measured power | 20.0 W | 20.0 W |
| GPU use | 99 % | 94 % |
| GPU clock | 1,471 MHz | 1,506 MHz |
| CPU threads busy | 4.6 / 16 | 5.7 / 16 |
| Game RAM | 5.1 GB | 5.2 GB |
| Video memory | 2.9 GB | 2.9 GB |
| GPU temperature | 61 °C | 62 °C |

### The same 20 W, from build 116 to 123

| Draws per frame | Build 116 | Build 123 | Difference |
| --- | --- | --- | --- |
| 500 to 749 | 69.4 FPS | 73.9 FPS | +6.5% |
| 750 to 999 | 66.5 FPS | 68.4 FPS | +2.9% |
| 1000 to 1249 | 62.8 FPS | 66.6 FPS | +6.1% |
| 1250 to 1499 | 58.4 FPS | 64.1 FPS | +9.8% |

- These matches were played, not replayed: comparing by draws per frame evens out how heavy the scenes are, and it is still an indication.
- Ranges with less than a minute of samples were left out. In the heaviest one, with 11 seconds, the average fell from 50.6 to 48.0.
- That is 253 s of fights at 1080p and 626 s at 720p, in different matches, replays and breaks included. The worst stop was 108 ms at 1080p and 34 ms at 720p. With fighter selection, walkouts and the final scene counted too, the 1% low is 36.3 and 51.6 FPS.
- At 1080p the GPU is the limit. Going from 20 W to 25 W, on build 123, gave 2% to 13%, depending on the scene.

## What we improved

### Performance
- Freeze when entering a fight for the first time (PC, empty cache): from 1,534 to 1,638 ms down to 64 to 191 ms.
- The game's own copies that stopped the frame to wait for the GPU: from 113.7 to 143.8 FPS in fights and from 62.6 to 82.1 in the 1% low (PC, 3 runs of 120 s).
- Writes to watched memory on Linux: from 129 to 6.8 µs each (isolated test).
- Game jobs that spun without work: 18% fewer CPU cycles per frame at 60 FPS (PC).
- Profile-guided build on Linux, with the Ally's own profile: 14% less CPU per draw.
- Whole memory reads on AMD graphics: 49% fewer reads in fights, by the compiler's estimate.
- Anti-aliasing written straight to the final image, without a copy in between.

### Inside the game
- UFC4MONS menu in place of the online mode, in the look of the game, in Portuguese, English and Spanish.
- Faster fighter selection: from 865 to 498 ms.
- The career fighter on the home screen, with wins, next fight and their @.
- Server notices out of the way, including the one that came back after training.
- Option to skip the opening video and, separately, the fighters' entrance.

### Launcher
- Prepares the game by itself once you choose the folder.
- Prepares the shaders without opening the game.
- Imports the save from shadPS4 or UFC4NATIVE.
- If the game closes with an error, it leaves a report in Downloads, without your name or save.
- Works with mouse, touch and controller.
- Closes when the game opens; "Restart now" goes straight back to it.
- Updates from the downloaded package, checks it first and returns to the previous version if anything fails.
- Optional performance recording, off by default, without video.

## Requirements

### Estimated minimum

Worked out from the ROG Ally for an average near 60 FPS in fights, at 720p and high graphics. It is an estimate: apart from the Ally's Radeon 780M, nothing on this list was tested.

|  |  |
| --- | --- |
| **Game** | Your own extracted PS4 copy. No game file is included. |
| **Processor** | 6 cores and 12 threads with AVX2, such as Ryzen 5 3600 or Core i5-10400. |
| **Graphics card** | Vulkan 1.3 and 4 GB, such as GeForce GTX 1650 or Radeon RX 6400. Integrated: Radeon 780M. |
| **Memory** | 16 GB of RAM. |
| **Disk** | SSD with 35 GB free, counting the 30 GB of the extracted game. |
| **System** | Windows 11, or Linux with glibc 2.38 or newer. |

### Where it has run

|  |  |
| --- | --- |
| **Handheld** | ROG Ally: Ryzen Z1 Extreme, Radeon 780M, 16 GB, CachyOS. |
| **PC** | GeForce RTX 5060 Ti, Windows 11. |
| **Memory** | On the Ally the game uses about 5 GB of RAM and 3 GB of video memory. |

The American edition (CUSA14204) is accepted but still untested with the game.

## Getting started

1. Get the Windows zip or the Linux AppImage from [Releases](https://github.com/monscriser/UFC4MONS/releases) and check its SHA-256.
2. Extract the zip, or make the AppImage executable, and open the launcher.
3. Point it to the folder of **your** copy, the one with `eboot.bin` and `sce_sys`. It is only read.
4. Press **Play**. The first start takes longer because it builds the shaders once.

GitHub's **Download ZIP** button gets the source code, not a playable game.

### For developers

- Windows: `bash scripts/build-windows.sh` in WSL, then `python tools/package_ufc4mons_windows.py --strip --zip`.
- Linux: `bash scripts/build-appimage-ufc4mons.sh`.
- Tests: the `tests/` folder; the ones that run inside the game are `tools/qa_ufc4_*.py`.

## Known limitations

- Walkout scenes are heavier than the fight and stay below 60 FPS on the Ally.
- On the Ally the average is above 60 FPS, but at 1080p the 1% low is still near 49.
- The controls, calibration, soundtrack and credits screens are still the game's own.
- When you change pages, the game's menu replays its artwork animation for about half a second.
- Online play does not work.

## Reporting issues

Open an [issue](https://github.com/monscriser/UFC4MONS/issues) with the version, device, system, driver, scene and steps. Do not send game files or saves.

## Credits and licences

Thank you to the people and projects that gave the base, the ideas and the tools:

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

The code follows the [GPL-2.0](LICENSE), like the projects it comes from. Each third-party component keeps its own licence: see the [third-party notices](THIRD_PARTY_NOTICES.md).

UFC4MONS is a community project, not affiliated with or endorsed by Electronic Arts, UFC or Sony. The names, marks, art and content of the game belong to their owners, and this repository grants no licence over them.

---

<h2 align="center">🎆 Happy 2027 🥊</h2>

<p align="center">May the new year find you with your guard up and a light heart. May every fall become a story, every hard round come to an end, and may there always be someone good in your corner.</p>
<p align="center">Thank you to everyone who tested, reported, taught and opened their own code. This project is yours too.</p>
<p align="center"><b>Happy New Year. UFC4MONS.</b></p>
