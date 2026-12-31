# UFC4MONS — Inventário de Licenças, Créditos e Proveniência (Módulo 23)

Projeto **não oficial**, independente e sem afiliação com EA Sports, UFC ou Sony Interactive Entertainment.
Nenhuma build ou release do UFC4MONS distribui arquivos proprietários do jogo (`eboot.bin`, `.big`, `.pkg`, conteúdos adicionais, chaves, saves ou caches com conteúdo do jogo). O usuário fornece sua própria instalação local de PS4 externamente.

## 1. Base e Submódulos
| Componente | Origem / Repositório | Commit / Versão | Licença | Notas |
|---|---|---|---|---|
| **SacredFire / UFC4-Native-Plus** | `abdullah-tech7/UFC4-Native-Plus` (derivado de SacredFire / bbport) | `28d14e6` (base auditoria) | GPL-2.0-or-later | Runtime principal e tradutor de syscalls |
| **shadPS4 (vendored `gpu/shadps4`)** | `shadps4-emu/shadPS4` | `b4e7ae7` + backports seletivos | GPL-2.0-or-later | Core Vulkan, shader recompiler, texture/buffer cache |
| **Dear ImGui** | `ocornut/imgui` (`gpu/third_party/imgui`) | `f1cc2ae` | MIT | Launcher externo e menu in-game Vulkan |
| **fsr-vulkan** | `gpu/third_party/fsr-vulkan` | `c64f093` | MIT | Biblioteca Vulkan FidelityFX (upscaling/contratos) |
| **LibAtrac9** | `third_party/LibAtrac9` | `efca2e3` | MIT | Decodificador de áudio ATRAC9 |
| **Sirit** | `gpu/third_party/sirit` (in-tree) | vendored | BSD-3-Clause | Emissor SPIR-V |
| **SDL3** | Sistema / AppImage | 3.x | Zlib | Janela, entrada de controle, vídeo e áudio |
| **VulkanMemoryAllocator (VMA)** | `GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator` | `v3.3.0` | MIT | Alocador Vulkan |
| **xbyak** | `herumi/xbyak` | `v7.30` | BSD-3-Clause | Assembler JIT x86-64 |
| **tsl::robin_map** | `Tessil/robin-map` | `v1.4.0` | MIT | Tabelas hash de baixa latência |
| **magic_enum** | `Neargye/magic_enum` | `v0.9.7` | MIT | Reflexão de enums C++ |
| **miniz** | `richgel999/miniz` | `3.1.0` | MIT | Compressão zlib |
| **Zstandard** | `facebook/zstd` | `v1.5.7` | BSD-3-Clause | Leitura dos shaders nos arquivos do jogo |
| **Boost (headers)** | `boostorg/boost` | `1.92.0` | BSL-1.0 | Containers e utilitários header-only |
| **Fontes Barlow** | Google Fonts (`launcher/ufc4mons/assets/Barlow-*.ttf`) | OFL | SIL OFL 1.1 | Tipografia do launcher externo |
| **DejaVu Sans** | `gpu/third_party/fonts` | embedded | Bitstream Vera / Public Domain | Fonte do overlay in-game |

## 2. Proveniência de Backports e Otimizações (`ufc4mons/auditoria`)
| Commit Local | Referência Upstream | Licença Upstream | Resumo Técnico |
|---|---|---|---|
| `2a70f07` | GNSB `287a6bc6` (UFC-91) | GPL-2.0-or-later | `BB_DEFERRED_READBACK` / `BB_STALE_READBACK` |
| `8083cbd` | GNSB `c90cb869` (UFC-90) | GPL-2.0-or-later | `BB_DRIVER_PIPELINE_CACHE` (FNV-1a/UUID), `BB_PARALLEL_WARMUP`, `BB_BACKGROUND_WARMUP` |
| `c44ef95` | shadPS4 `#5406`, `#5358`, `#5327`, `#5137`, `#5262` (via GNSB UFC-89) | GPL-2.0-or-later | CE/DE waits, null/unmapped index buffer, sampler clamp, input barriers |
| `8f5ef56` | UFC4MONS (autoral) | GPL-2.0-or-later | `BB_RECORD_SPIN_US=0` e padrões UMA zero-spin para ROG Ally Z1 Extreme |
| `6de4872` | UFC4MONS (autoral) | GPL-2.0-or-later | `BB_WAVE32_GFX` / `BB_WAVE32_CS` opt-in para RDNA3 |
| `f494756` | UFC4MONS (autoral) | GPL-2.0-or-later | `ufc4_net.c` POSIX sockets e fix de race `udev_monitor_get_fd` no SDL3 |
| `edc11bc` / `0897ea3` | UFC4MONS (autoral) | GPL-2.0-or-later | Launcher Linux (`ufc4mons-launcher`), troféus locais, validador seguro PKG e limpeza segura de cache |

## 3. Verificação de Distribuição
Antes de qualquer publicação, execute:
```bash
python3 tools/release_scanner.py <AppDir>
```
O scanner bloqueia automaticamente qualquer artefato proprietário (`eboot.bin`, `.big`, `.pkg`, `.sfo`, saves, troféus), caminhos pessoais (`/home/...`, `C:\Users\...`) ou segredos.
