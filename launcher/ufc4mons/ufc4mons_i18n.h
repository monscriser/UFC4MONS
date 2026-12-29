// SPDX-License-Identifier: GPL-2.0-or-later
// UFC4MONS External Launcher — languages, system language detection and every text of the interface.
//
// A new text is one line of UFC4MONS_TEXTS with all the columns: the compiler refuses a missing one.
// A new language is one more column plus a line in kLanguages. Barlow draws Latin letters only.
#pragma once

#include <cctype>
#include <cstdlib>
#include <iterator>
#include <string>
#include <vector>

namespace ufc4mons {

/// Values of `language=` in ufc4mons_config.ini.
enum Language : int {
    kLangAuto = -1, // follow the system
    kLangPtBr = 0,
    kLangEn = 1,
    kLangEsLatam = 2,
    kLangEsSpain = 3, // the game's own Spanish for Spain; the launcher's texts are the same
    kLangCount = 4,
};

struct LanguageInfo {
    const char* code;
    const char* name;
    int column;        // in UFC4MONS_TEXTS
    int game_language; // SCE_SYSTEM_PARAM_LANG, read by the game through BB_LANGUAGE
};

// The game indexes its own table with the PS4 value: 17 is pt/br, 20 es/mx, 3 es/es. It has no
// European Portuguese texts, so every Portuguese system gets 17.
inline constexpr LanguageInfo kLanguages[] = {
    {"pt_BR", "Português (BR)", 0, 17},  {"en", "English", 1, 1},   {"es_419", "Español", 2, 20},
    {"es_ES", "Español (España)", 2, 3},
};
static_assert(std::size(kLanguages) == kLangCount);

/// Order of the options in the System tab.
inline constexpr int kLanguageOrder[] = {kLangAuto, kLangPtBr, kLangEn, kLangEsLatam};

/// "pt_BR.UTF-8" or "es-419" to a Language; kLangAuto if there is no translation for it.
inline int LanguageFromTag(const std::string& tag) {
    std::string lang, region;
    size_t i = 0;
    for (; i < tag.size() && std::isalpha(static_cast<unsigned char>(tag[i])); ++i)
        lang += static_cast<char>(std::tolower(static_cast<unsigned char>(tag[i])));
    if (i < tag.size() && (tag[i] == '_' || tag[i] == '-'))
        for (++i; i < tag.size() && std::isalnum(static_cast<unsigned char>(tag[i])); ++i)
            region += static_cast<char>(std::toupper(static_cast<unsigned char>(tag[i])));
    if (lang == "pt") return kLangPtBr;
    if (lang == "en") return kLangEn;
    if (lang == "es") return region.empty() || region == "ES" ? kLangEsSpain : kLangEsLatam;
    return kLangAuto;
}

/// The languages of the environment, for when SDL reports none.
inline std::vector<std::string> LanguageTagsFromEnv() {
    std::vector<std::string> tags;
    for (const char* key : {"LC_ALL", "LC_MESSAGES", "LANG", "LANGUAGE"}) {
        const char* value = std::getenv(key);
        std::string tag;
        for (const char* c = value ? value : "";; ++c) { // LANGUAGE is a list: "pt_BR:en"
            if (*c && *c != ':') {
                tag += *c;
                continue;
            }
            const std::string name = tag.substr(0, tag.find_first_of(".@"));
            if (!name.empty() && name != "C" && name != "POSIX") tags.push_back(name);
            tag.clear();
            if (!*c) break;
        }
    }
    return tags;
}

struct SystemLanguage {
    int language = kLangEn;  // English for a system language without a translation
    std::string tag;         // as the system names it; empty if it names none
    bool translated = false;
};

inline SystemLanguage PickSystemLanguage(const std::vector<std::string>& tags) {
    SystemLanguage res;
    for (const std::string& tag : tags) {
        if (const int language = LanguageFromTag(tag); language != kLangAuto) return {language, tag, true};
        if (res.tag.empty()) res.tag = tag;
    }
    return res;
}

/// What "Automatic" means here. The launcher replaces it at the start with what SDL reports.
inline SystemLanguage& DetectedLanguage() {
    static SystemLanguage detected = PickSystemLanguage(LanguageTagsFromEnv());
    return detected;
}

inline const LanguageInfo& ResolveLanguage(int language) {
    return kLanguages[language >= 0 && language < kLangCount ? language : DetectedLanguage().language];
}

// X(key, Portuguese, English, Spanish)
// clang-format off
#define UFC4MONS_TEXTS(X) \
    /* top and bottom bars */ \
    X(InputPad, "Controle conectado", "Controller active", "Mando conectado") \
    X(InputKeyboard, "Teclado e mouse", "Keyboard & mouse", "Teclado y ratón") \
    X(TabHome, "Início", "Home", "Inicio") \
    X(TabGraphics, "Gráficos", "Graphics", "Gráficos") \
    X(TabPerformance, "Desempenho", "Performance", "Rendimiento") \
    X(TabSaveEditor, "Editor de save", "Save editor", "Editor") \
    X(TrophiesTitle, "TROFÉUS", "TROPHIES", "TROFEOS") \
    X(SaveEditorTitle, "EDITOR DE SAVE", "SAVE EDITOR", "EDITOR DE PARTIDA") \
    X(EvoPoints, "Pontos de Evolução", "Evolution Points", "Puntos de evolución") \
    X(EvoPointsDesc, "Usados para melhorar os atributos do seu lutador na Carreira.", "Spent on your fighter's attributes in Career.", "Sirven para mejorar los atributos de tu peleador en Carrera.") \
    X(CareerMoney, "Dinheiro da Carreira", "Career money", "Dinero de la Carrera") \
    X(CareerMoneyDesc, "Usado para convidar parceiros e aprender golpes.", "Spent on inviting partners and learning moves.", "Sirve para invitar compañeros y aprender golpes.") \
    X(EditorHelp, "Esquerda/direita muda (segure para acelerar); confirmar ou clicar no número permite digitar. Máximo: ", "Left/right changes it (hold to speed up); confirm or click the number to type. Maximum: ", "Izquierda/derecha lo cambia (mantén para acelerar); confirmar o pulsar el número permite escribir. Máximo: ") \
    X(ApplyChanges, "Gravar no save", "Write to the save", "Guardar en la partida") \
    X(ApplyChangesDesc, "Com o jogo fechado. O save sem alterações fica guardado para você poder voltar a ele.", "With the game closed. The save without changes is kept, so you can go back to it.", "Con el juego cerrado. La partida sin cambios se conserva para poder volver a ella.") \
    X(Writing, "Gravando...", "Writing...", "Guardando...") \
    X(NothingToApply, "Nada a gravar", "Nothing to write", "Nada que guardar") \
    X(TabTrophies, "Troféus", "Trophies", "Trofeos") \
    X(TabControls, "Controles", "Controls", "Controles") \
    X(TabSystem, "Sistema", "System", "Sistema") \
    /* folder browser */ \
    X(BrowserTitle, "Selecionar pasta do UFC 4 (CUSA14209)", "Select the UFC 4 folder (CUSA14209)", "Seleccionar carpeta de UFC 4 (CUSA14209)") \
    X(BrowserUp, ".. (Subir)", ".. (Up)", ".. (Subir)") \
    X(BrowserHome, "Pasta pessoal", "Home", "Carpeta personal") \
    X(BrowserUseReady, "USAR ESTA PASTA [UFC 4 PRONTO]", "USE THIS FOLDER [UFC 4 READY]", "USAR ESTA CARPETA [UFC 4 LISTO]") \
    X(BrowserUse, "Usar esta pasta", "Use this folder", "Usar esta carpeta") \
    X(BrowserReadyTag, "[UFC 4 PRONTO]", "[UFC 4 READY]", "[UFC 4 LISTO]") \
    X(BrowserClose, "Fechar (B / Esc)", "Close (B / Esc)", "Cerrar (B / Esc)") \
    X(BrowserError, "Não foi possível abrir esta pasta: ", "Could not open this folder: ", "No se pudo abrir esta carpeta: ") \
    /* home */ \
    X(GameFolderCaption, "PASTA DO JOGO (PS4)", "GAME FOLDER (PS4)", "CARPETA DEL JUEGO (PS4)") \
    X(SelectGameFolder, "Selecionar pasta CUSA14209...", "Select CUSA14209 folder...", "Seleccionar carpeta CUSA14209...") \
    X(Play, "JOGAR", "PLAY", "JUGAR") \
    X(HintsPad, "LB/RB  Trocar aba      A  Jogar / Selecionar      Y  Jogar", "LB/RB  Switch tab      A  Play / Select      Y  Play", "LB/RB  Cambiar pestaña      A  Jugar / Seleccionar      Y  Jugar") \
    X(HintsKeyboard, "Tab  Trocar aba      Enter  Jogar      F5  Iniciar", "Tab  Switch tab      Enter  Play      F5  Launch", "Tab  Cambiar pestaña      Enter  Jugar      F5  Iniciar") \
    X(NavHelp, "Use as setas, o direcional ou a roda do mouse para navegar.", "Use the arrows, the D-pad or the mouse wheel to navigate.", "Usa las flechas, la cruceta o la rueda del ratón para navegar.") \
    /* shared values */ \
    X(Enabled, "Ativado", "Enabled", "Activado") \
    X(Disabled, "Desativado", "Disabled", "Desactivado") \
    X(DisabledDefault, "Desativado (padrão)", "Disabled (default)", "Desactivado (predeterminado)") \
    X(Automatic, "Automático", "Automatic", "Automático") \
    /* graphics */ \
    X(GraphicsTitle, "GRÁFICOS", "GRAPHICS", "GRÁFICOS") \
    X(DisplayMode, "Modo de exibição", "Display mode", "Modo de pantalla") \
    X(Fullscreen, "Tela cheia", "Fullscreen", "Pantalla completa") \
    X(Windowed, "Janela", "Windowed", "Ventana") \
    X(DisplayModeDesc, "Como o jogo ocupa a tela (recomendado Tela cheia no Game Mode).", "How the game fills the display (Fullscreen is recommended in Game Mode).", "Cómo ocupa el juego la pantalla (en Game Mode se recomienda Pantalla completa).") \
    X(SceneResolution, "Resolução da cena 3D", "3D scene resolution", "Resolución de la escena 3D") \
    X(Scene1080, "1920x1080 (PS4 Pro)", "1920x1080 (PS4 Pro)", "1920x1080 (PS4 Pro)") \
    X(Scene900, "1600x900 (PS4 base)", "1600x900 (base PS4)", "1600x900 (PS4 base)") \
    X(SceneResolutionDesc, "1080p nativo real, ou 900p como no PS4 base (mais FPS, menos nitidez).", "Real native 1080p, or 900p as on a base PS4 (more FPS, less sharp).", "1080p nativo real, o 900p como en la PS4 base (más FPS, menos nitidez).") \
    X(MsaaOriginal, "MSAA 4x (original)", "MSAA 4x (original)", "MSAA 4x (original)") \
    X(AntiAliasingOff, "Desligada", "Off", "Desactivado") \
    X(AntiAliasing, "Suavização (anti-aliasing)", "Anti-aliasing", "Suavizado (anti-aliasing)") \
    X(AntiAliasingDesc, "SMAA é o recomendado; MSAA 4x é o original, mais pesado. Vale na próxima vez que abrir o jogo.", "SMAA is recommended; MSAA 4x is the original and heavier. Applies at the next start of the game.", "SMAA es el recomendado; MSAA 4x es el original, más pesado. Se aplica al abrir el juego de nuevo.") \
    X(TextureFilter, "Filtro de textura", "Texture filtering", "Filtro de texturas") \
    X(Aniso16, "Anisotrópico 16x", "Anisotropic 16x", "Anisotrópico 16x") \
    X(GameOwn, "Original do jogo", "Game's own", "Original del juego") \
    X(FpsCounter, "Contador de FPS", "FPS counter", "Contador de FPS") \
    X(FpsCounterDesc, "Mostra o FPS no canto da tela durante o jogo.", "Shows the FPS in the corner of the screen while playing.", "Muestra los FPS en la esquina de la pantalla durante el juego.") \
    X(TextureFilterDesc, "Original do jogo rende mais FPS; 16x deixa superfícies inclinadas mais nítidas.", "The game's own gives more FPS; 16x makes slanted surfaces sharper.", "El original del juego da más FPS; 16x hace más nítidas las superficies inclinadas.") \
    X(OutputResolution, "Resolução de saída", "Output resolution", "Resolución de salida") \
    X(OutputResolutionDesc, "Tamanho da janela e da interface; a cena 3D tem a opção acima.", "Size of the window and the interface; the 3D scene has the option above.", "Tamaño de la ventana y la interfaz; la escena 3D tiene su propia opción más arriba.") \
    X(FrameLimit, "Limite de quadros", "Frame rate limit", "Límite de cuadros") \
    X(Uncapped, "Desbloqueado", "Uncapped", "Sin límite") \
    X(FrameLimitDesc, "60 FPS real ou Desbloqueado; 30 FPS preservado como alternativa.", "Real 60 FPS or Uncapped; 30 FPS is kept as a fallback.", "60 FPS reales o Sin límite; 30 FPS se conserva como alternativa.") \
    X(FrameGen, "Frame Generation (FSR 3.1)", "Frame Generation (FSR 3.1)", "Generación de cuadros (FSR 3.1)") \
    X(ComingSoon, "Em breve", "Coming soon", "Próximamente") \
    X(FrameGenDesc, "Ainda não disponível. O desempenho mostrado é sempre de quadros reais.", "Not available yet. The performance shown is always from real frames.", "Aún no disponible. El rendimiento mostrado es siempre de cuadros reales.") \
    X(GraphicsPreset, "Qualidade gráfica", "Graphics preset", "Calidad gráfica") \
    X(PresetHigh, "Alto (original PS4)", "High (PS4 original)", "Alto (original de PS4)") \
    X(GraphicsPresetDesc, "Preserva a integridade visual completa (pele, sangue, suor, sombras).", "Preserves the full visual fidelity (skin, blood, sweat, shadows).", "Conserva toda la calidad visual (piel, sangre, sudor, sombras).") \
    /* performance */ \
    X(PerformanceTitle, "DESEMPENHO", "PERFORMANCE", "RENDIMIENTO") \
    X(DeferredReadback, "Leitura adiada de imagens", "Deferred image readback", "Lectura diferida de imágenes") \
    X(EnabledFps5, "Ativado (+5% FPS)", "Enabled (+5% FPS)", "Activado (+5% FPS)") \
    X(DeferredReadbackDesc, "Adia a leitura de imagens até a CPU realmente precisar delas (validado por 240 s no Ally).", "Delays image readbacks until the CPU really reads them (validated for 240 s on the Ally).", "Aplaza la lectura de imágenes hasta que la CPU las necesita de verdad (validado 240 s en el Ally).") \
    X(LinearReadback, "Leitura linear de imagens", "Linear image readback", "Lectura lineal de imágenes") \
    X(LinearStorage, "Storage-only (Max FPS)", "Storage-only (Max FPS)", "Storage-only (máx. FPS)") \
    X(LinearAll, "Todos (compat. Carreira)", "All (Career compat.)", "Todas (compat. Carrera)") \
    X(LinearReadbackDesc, "Storage-only maximiza os FPS em combate; 'Todos' melhora a compatibilidade no modo Carreira.", "Storage-only gives the most FPS in fights; 'All' improves compatibility in Career mode.", "Storage-only maximiza los FPS en combate; 'Todas' mejora la compatibilidad en el modo Carrera.") \
    X(WriteWindow, "Escrita rápida na memória", "Fast memory writes", "Escritura rápida en memoria") \
    X(Enabled256, "Ativado (256 B seguro)", "Enabled (256 B safe)", "Activado (256 B seguro)") \
    X(WriteWindowDesc, "Elimina o falso compartilhamento de páginas de 4 KiB sem risco de travamento.", "Removes false sharing of 4 KiB pages without a risk of crashes.", "Elimina la compartición falsa de páginas de 4 KiB sin riesgo de cierres.") \
    X(PrepWorkers, "Núcleos auxiliares da CPU", "CPU helper cores", "Núcleos auxiliares de la CPU") \
    X(PrepWorkersDesc, "4 núcleos venceram em 240 s no Z1 Extreme (69-71 FPS contra 66 FPS com 0).", "4 cores won the 240 s benchmark on the Z1 Extreme (69-71 FPS against 66 FPS with 0).", "4 núcleos ganaron la prueba de 240 s en el Z1 Extreme (69-71 FPS frente a 66 FPS con 0).") \
    X(WarmShaders, "Preparar shaders ao abrir", "Prepare shaders at start", "Preparar shaders al abrir") \
    X(EnabledFastBoot, "Ativado (início rápido)", "Enabled (fast boot)", "Activado (inicio rápido)") \
    X(WarmShadersDesc, "Salva o cache de shaders do driver e prepara os shaders em paralelo, em segundo plano.", "Saves the driver's shader cache and prepares the shaders in parallel, in the background.", "Guarda la caché de shaders del controlador y prepara los shaders en paralelo, en segundo plano.") \
    X(TimerSleep, "Economia de energia da CPU", "CPU power saving", "Ahorro de energía de la CPU") \
    X(EnabledNoSpin, "Ativado (sem espera ativa)", "Enabled (no busy wait)", "Activado (sin espera activa)") \
    X(TimerSleepDesc, "A CPU dorme enquanto espera: sobra energia e calor para a GPU RDNA3 em 20 W e 15 W.", "The CPU sleeps while it waits: more power and heat budget for the RDNA3 GPU at 20 W and 15 W.", "La CPU duerme mientras espera: queda más energía y margen térmico para la GPU RDNA3 a 20 W y 15 W.") \
    X(Dcc, "Compressão de cor da GPU (DCC)", "GPU colour compression (DCC)", "Compresión de color de la GPU (DCC)") \
    X(EnabledLow63, "Ativado (+6,3% 1% low)", "Enabled (+6.3% 1% low)", "Activado (+6,3% 1% low)") \
    X(DccDesc, "Ativa a compressão DCC da GPU nas imagens com MSAA 4x (reduz o P99 em 1,3 ms no Ally).", "Enables the GPU's DCC compression on 4x MSAA images (-1.3 ms P99 on the Ally).", "Activa la compresión DCC de la GPU en las imágenes con MSAA 4x (reduce el P99 en 1,3 ms en el Ally).") \
    X(FusedMad, "Shaders com MAD fundido", "Fused MAD shaders", "Shaders con MAD fusionado") \
    X(FusedMadDesc, "Uma instrução por MAD do PS4 (~1% de FPS). Trocar refaz o cache de shaders.", "One instruction per PS4 MAD (~1% FPS). Changing it rebuilds the shader cache.", "Una instrucción por cada MAD de la PS4 (~1% de FPS). Cambiarlo rehace la caché de shaders.") \
    X(Wave32, "Shaders Wave32 (RDNA3)", "Wave32 shaders (RDNA3)", "Shaders Wave32 (RDNA3)") \
    X(EnabledP99, "Ativado (menor P99)", "Enabled (lower P99)", "Activado (menor P99)") \
    X(Wave32Desc, "Opcional: Wave32 na RDNA3 para shaders sem operações de subgrupo (reduz o P99 para 21,2 ms).", "Optional: RDNA3 Wave32 for shaders without subgroup operations (lowers P99 to 21.2 ms).", "Opcional: Wave32 en RDNA3 para shaders sin operaciones de subgrupo (reduce el P99 a 21,2 ms).") \
    X(EarlyZ, "Teste de profundidade antecipado", "Early depth test", "Prueba de profundidad anticipada") \
    X(EnabledExperimental, "Ativado (experimental)", "Enabled (experimental)", "Activado (experimental)") \
    X(EarlyZDesc, "Opção experimental; desligada por padrão após o teste A/B no Z1 Extreme.", "Experimental option; off by default after the A/B test on the Z1 Extreme.", "Opción experimental; desactivada por defecto tras la prueba A/B en el Z1 Extreme.") \
    X(DlcUnlock, "Desbloquear DLC e itens da loja", "Unlock DLC and store items", "Desbloquear DLC y objetos de la tienda") \
    X(DlcUnlockDesc, "Libera lutadores de DLC e roupas e acessórios da loja, ignorando a checagem de compra do jogo.", "Unlocks DLC fighters and store clothing and accessories by skipping the game's ownership check.", "Libera luchadores de DLC y ropa y accesorios de la tienda, omitiendo la comprobación de compra del juego.") \
    /* measurement */ \
    /* trophies and cheats */ \
    X(NoCareerSave, "Nenhum CAREERSAVE0 encontrado", "No CAREERSAVE0 found", "No se encontró CAREERSAVE0") \
    X(CareerSave, "Save do modo Carreira", "Career mode save", "Partida del modo Carrera") \
    X(CareerSaveDesc, "Pressione Confirmar para recarregar o status do save CAREERSAVE0.", "Press Confirm to reload the status of the CAREERSAVE0 save.", "Pulsa Confirmar para recargar el estado de la partida CAREERSAVE0.") \
    X(ApplyBackup, "Aplicar (backup .bak)", "Apply (.bak backup)", "Aplicar (copia .bak)") \
    X(RestoreCareer, "Restaurar backup .bak do Carreira", "Restore the Career .bak backup", "Restaurar la copia .bak de Carrera") \
    X(Restore, "Restaurar", "Restore", "Restaurar") \
    X(RestoreCareerDesc, "Desfaz alterações de cheats restaurando o CAREERSAVE0.bak intacto.", "Undoes cheat changes by restoring the untouched CAREERSAVE0.bak.", "Deshace los cambios de los trucos restaurando el CAREERSAVE0.bak intacto.") \
    /* controls */ \
    X(ControlsTitle, "CONTROLES", "CONTROLS", "CONTROLES") \
    X(Gamepads, "Controles detectados (SDL3)", "Detected gamepads (SDL3)", "Mandos detectados (SDL3)") \
    X(Player2Pad, "Controle do jogador 2", "Player 2's controller", "Mando del jugador 2") \
    X(Player2PadNone, "Nenhum", "None", "Ninguno") \
    X(Player2PadDesc, "Escolha o controle de quem vai jogar com você na mesma tela.", "Choose the controller of whoever plays with you on the same screen.", "Elige el mando de quien juega contigo en la misma pantalla.") \
    X(NoGamepads, "Nenhum (Teclado/Mouse)", "None (Keyboard/Mouse)", "Ninguno (Teclado/Ratón)") \
    X(GamepadsDesc, "Suporte nativo a ROG Ally, Xbox, DualSense e DualShock 4 via SDL3.", "Native support for ROG Ally, Xbox, DualSense and DualShock 4 through SDL3.", "Soporte nativo para ROG Ally, Xbox, DualSense y DualShock 4 mediante SDL3.") \
    X(Rumble, "Vibração do controle", "Controller rumble", "Vibración del mando") \
    X(RumbleOn, "Ativada", "Enabled", "Activada") \
    X(RumbleOff, "Desativada", "Disabled", "Desactivada") \
    X(RumbleDesc, "Resposta tátil durante golpes e quedas.", "Haptic feedback during strikes and takedowns.", "Respuesta háptica durante golpes y derribos.") \
    X(Volume, "Volume geral", "Master volume", "Volumen general") \
    X(VolumeDesc, "Ajusta o volume padrão de saída.", "Adjusts the default output volume.", "Ajusta el volumen de salida predeterminado.") \
    /* system */ \
    X(SystemTitle, "SISTEMA", "SYSTEM", "SISTEMA") \
    X(GameFolder, "Pasta do jogo de PS4 (CUSA14209)", "PS4 game folder (CUSA14209)", "Carpeta del juego de PS4 (CUSA14209)") \
    X(SelectEllipsis, "Selecionar...", "Select...", "Seleccionar...") \
    X(GameFolderDesc, "Abre o seletor interno de pastas operável por controle, touch ou mouse.", "Opens the built-in folder browser, for controller, touch or mouse.", "Abre el selector interno de carpetas, para mando, pantalla táctil o ratón.") \
    X(AddToSteam, "Adicionar à Steam (com capas UFC 4)", "Add to Steam (with UFC 4 cover art)", "Añadir a Steam (con portadas de UFC 4)") \
    X(Run, "Executar", "Run", "Ejecutar") \
    X(AddToSteamDesc, "Cria um atalho não Steam em shortcuts.vdf (com backup .bak) e instala as capas.", "Creates a non-Steam shortcut in shortcuts.vdf (with a .bak backup) and installs the cover art.", "Crea un acceso directo ajeno a Steam en shortcuts.vdf (con copia .bak) e instala las portadas.") \
    X(LanguageRow, "Idioma", "Language", "Idioma") \
    X(LanguageDesc, "Idioma do launcher e do jogo. Automático segue o idioma do sistema: ", "Language of the launcher and the game. Automatic follows the system language: ", "Idioma del launcher y del juego. Automático sigue el idioma del sistema: ") \
    X(LanguageNotTranslated, "sem tradução, usa English", "no translation, uses English", "sin traducción, usa English") \
    X(LanguageUnknown, "não informado", "not reported", "no informado") \
    X(ValidateFolder, "Validar pasta extraída (sem duplicar)", "Validate extracted folder (no copies)", "Validar carpeta extraída (sin duplicar)") \
    X(Verify, "Verificar", "Verify", "Verificar") \
    X(ValidateFolderDesc, "Valida eboot.bin e sce_sys/param.sfo na própria pasta, sem cópias extras.", "Validates eboot.bin and sce_sys/param.sfo in place, without extra copies.", "Valida eboot.bin y sce_sys/param.sfo en la propia carpeta, sin copias adicionales.") \
    X(SelectFolderFirst, "Selecione a pasta do jogo primeiro.", "Select the game folder first.", "Selecciona primero la carpeta del juego.") \
    X(ValidatePkg, "Validar arquivos .pkg (Downloads)", "Validate .pkg files (Downloads)", "Validar archivos .pkg (Downloads)") \
    X(Plan, "Planejar", "Plan", "Planificar") \
    X(ValidatePkgDesc, "Verifica cabeçalho PS4 PKG, Title ID e espaço em disco; NUNCA apaga PKGs.", "Checks the PS4 PKG header, Title ID and free space; NEVER deletes PKGs.", "Comprueba la cabecera PS4 PKG, el Title ID y el espacio en disco; NUNCA borra los PKG.") \
    X(NoPkg, "Nenhum arquivo .pkg encontrado em ~/Downloads.", "No .pkg files found in ~/Downloads.", "No se encontraron archivos .pkg en ~/Downloads.") \
    X(RuntimeRow, "Runtime detectado", "Detected runtime", "Runtime detectado") \
    X(Missing, "Ausente", "Missing", "Ausente") \
    X(RuntimeDesc, "Binário nativo Linux com PGO + LTO + x86-64-v3 + UFC-89/90/91.", "Native Linux binary with PGO + LTO + x86-64-v3 + UFC-89/90/91.", "Binario nativo de Linux con PGO + LTO + x86-64-v3 + UFC-89/90/91.") \
    X(ClearCache, "Limpar cache de shaders", "Clear the shader cache", "Limpiar la caché de shaders") \
    X(ConfirmClear, "Confirmar limpeza?", "Confirm clear?", "¿Confirmar limpieza?") \
    X(ClearSuffix, " (Limpar)", " (Clear)", " (Limpiar)") \
    X(ClearCacheDesc, "Remove apenas user/cache (SPIR-V + VkPipelineCache). Nunca altera saves ou troféus.", "Removes only user/cache (SPIR-V + VkPipelineCache). Never touches saves or trophies.", "Elimina solo user/cache (SPIR-V + VkPipelineCache). Nunca toca partidas ni trofeos.") \
    X(PressAgainClear, "Pressione novamente para confirmar a limpeza do cache.", "Press again to confirm clearing the shader cache.", "Pulsa de nuevo para confirmar la limpieza de la caché.") \
    X(DataFolder, "Pasta de saves e cache", "Saves and cache folder", "Carpeta de partidas y caché") \
    X(DataFolderDesc, "Seus saves ficam isolados em ~/.local/share/UFC4MONS/user/savedata.", "Your saves are kept apart in ~/.local/share/UFC4MONS/user/savedata.", "Tus partidas se guardan aparte en ~/.local/share/UFC4MONS/user/savedata.") \
    /* status of a session */ \
    X(SelectBeforePlay, "Selecione a pasta CUSA14209 (eboot.bin) antes de jogar.", "Select the CUSA14209 folder (eboot.bin) before playing.", "Selecciona la carpeta CUSA14209 (eboot.bin) antes de jugar.") \
    X(RuntimeNotFound, "Runtime sacredfire-game não encontrado.", "Runtime sacredfire-game not found.", "No se encontró el runtime sacredfire-game.") \
    X(SessionEnded, "Sessão encerrada (código ", "Session ended (code ", "Sesión finalizada (código ") \
    X(GameExited, "Jogo encerrado (código ", "Game exited (code ", "Juego cerrado (código ") \
    X(PrepareMissing, "Scripts de preparação (prepare.py / aerolib.inl) não encontrados.", "Preparation scripts (prepare.py / aerolib.inl) not found.", "No se encontraron los scripts de preparación (prepare.py / aerolib.inl).") \
    X(PrepareFailed, "Falha na preparação do binário do jogo (python3 prepare.py).", "Preparing the game binary failed (python3 prepare.py).", "Falló la preparación del binario del juego (python3 prepare.py).") \
    X(PrepareCacheMissing, "Cache de preparação ausente.", "Preparation cache missing.", "Falta la caché de preparación.") \
    X(StartFailed, "Não foi possível iniciar o processo", "Could not start the process", "No se pudo iniciar el proceso") \
    X(ClearCacheEmpty, "O cache de shaders já está vazio.", "The shader cache is already empty.", "La caché de shaders ya está vacía.") \
    X(ClearCacheDone, "Cache limpo; saves e troféus intactos. Itens removidos: ", "Cache cleared; saves and trophies untouched. Items removed: ", "Caché limpia; partidas y trofeos intactos. Elementos eliminados: ") \
    /* helper tools and Steam */ \
    X(ToolLinuxOnly, "Disponível somente no Linux.", "Available on Linux only.", "Disponible solo en Linux.") \
    X(ToolNotFound, "Arquivo não encontrado: ", "File not found: ", "Archivo no encontrado: ") \
    X(ToolDone, "Concluído.", "Done.", "Completado.") \
    X(ToolError, "ERRO:", "ERROR:", "ERROR:") \
    X(ToolValidated, "validado na própria pasta", "validated in place", "validado en la propia carpeta") \
    X(ToolNoCopies, "0 cópias", "0 copies", "0 copias") \
    X(ToolSpaceOk, "espaço OK, PKGs preservados", "space OK, PKGs kept", "espacio OK, PKG conservados") \
    X(ToolRestored, "save restaurado de .bak para", "save restored from .bak to", "partida restaurada de .bak a") \
    X(ToolBackupSaved, "backup .bak salvo", ".bak backup saved", "copia .bak guardada") \
    X(SteamNotFound, "Steam não encontrada em ~/.local/share/Steam/userdata.", "Steam not found in ~/.local/share/Steam/userdata.", "No se encontró Steam en ~/.local/share/Steam/userdata.") \
    X(WriteFailed, "Falha ao gravar ", "Could not write ", "No se pudo escribir ") \
    X(SteamAdded, "Adicionado à Steam com capas UFC 4. Reinicie a Steam para aparecer no Game Mode. Perfis: ", "Added to Steam with UFC 4 cover art. Restart Steam to see it in Game Mode. Profiles: ", "Añadido a Steam con portadas de UFC 4. Reinicia Steam para verlo en Game Mode. Perfiles: ") \
// clang-format on

enum class Text : int {
#define UFC4MONS_TEXT_KEY(key, pt, en, es) key,
    UFC4MONS_TEXTS(UFC4MONS_TEXT_KEY)
#undef UFC4MONS_TEXT_KEY
    Count
};

inline constexpr const char* kTexts[static_cast<int>(Text::Count)][3] = {
#define UFC4MONS_TEXT_ROW(key, pt, en, es) {pt, en, es},
    UFC4MONS_TEXTS(UFC4MONS_TEXT_ROW)
#undef UFC4MONS_TEXT_ROW
};
static_assert([] {
    for (const auto& row : kTexts)
        for (const char* text : row)
            if (!*text) return false;
    return true;
}(), "a text of the launcher has no translation");

/// Column of kTexts on screen; set from Config::language before the interface is drawn.
inline int& ActiveTextColumn() {
    static int column = ResolveLanguage(kLangAuto).column;
    return column;
}

inline const char* T(Text key) { return kTexts[static_cast<int>(key)][ActiveTextColumn()]; }

/// The helper scripts answer in Portuguese: their fixed phrases in the language of the interface.
inline std::string TranslateToolOutput(std::string text) {
    constexpr struct { const char* from; Text to; } phrases[] = {
        {"ERRO:", Text::ToolError},
        {"validado in-place", Text::ToolValidated},
        {"0 copias", Text::ToolNoCopies},
        {"espaco OK, PKGs preservados", Text::ToolSpaceOk},
        {"save restaurado de .bak para", Text::ToolRestored},
        {"backup .bak salvo", Text::ToolBackupSaved},
    };
    for (const auto& p : phrases) {
        const std::string from = p.from;
        if (const auto at = text.find(from); at != std::string::npos) text.replace(at, from.size(), T(p.to));
    }
    for (char& c : text) // shown on one line
        if (c == '\n' || c == '\r') c = ' ';
    return text;
}

} // namespace ufc4mons
