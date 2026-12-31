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
    X(TabHome, "Início", "Home", "Inicio") \
    X(TabGraphics, "Gráficos", "Graphics", "Gráficos") \
    X(TabPerformance, "Desempenho", "Performance", "Rendimiento") \
    X(TabSaveEditor, "Cheats", "Cheats", "Trucos") \
    X(TrophiesTitle, "TROFÉUS", "TROPHIES", "TROFEOS") \
    X(SaveEditorTitle, "CHEATS E EDITOR DE SAVE", "CHEATS AND SAVE EDITOR", "TRUCOS Y EDITOR DE PARTIDA") \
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
    X(BrowserTitle, "Selecionar pasta do UFC 4 (CUSA14209/14204)", "Select the UFC 4 folder (CUSA14209/14204)", "Seleccionar carpeta de UFC 4 (CUSA14209/14204)") \
    X(BrowserUp, ".. (Subir)", ".. (Up)", ".. (Subir)") \
    X(BrowserHome, "Pasta pessoal", "Home", "Carpeta personal") \
    X(BrowserUseReady, "USAR ESTA PASTA [UFC 4 PRONTO]", "USE THIS FOLDER [UFC 4 READY]", "USAR ESTA CARPETA [UFC 4 LISTO]") \
    X(BrowserUse, "Usar esta pasta", "Use this folder", "Usar esta carpeta") \
    X(BrowserReadyTag, "[UFC 4 PRONTO]", "[UFC 4 READY]", "[UFC 4 LISTO]") \
    X(BrowserClose, "Fechar (B / Esc)", "Close (B / Esc)", "Cerrar (B / Esc)") \
    X(BrowserError, "Não foi possível abrir esta pasta: ", "Could not open this folder: ", "No se pudo abrir esta carpeta: ") \
    /* home */ \
    X(GameFolderCaption, "PASTA DO JOGO (PS4)", "GAME FOLDER (PS4)", "CARPETA DEL JUEGO (PS4)") \
    X(SelectGameFolder, "Selecionar pasta do jogo...", "Select the game folder...", "Seleccionar carpeta del juego...") \
    X(Play, "JOGAR", "PLAY", "JUGAR") \
    X(HintsPad, "LB/RB  Trocar aba      A  Selecionar      Y  Jogar", "LB/RB  Switch tab      A  Select      Y  Play", "LB/RB  Cambiar pestaña      A  Seleccionar      Y  Jugar") \
    X(NavHelpPad, "Direcional  Navegar      A  Mudar      B  Início      LB/RB  Trocar aba      Y  Jogar", "D-pad  Navigate      A  Change      B  Home      LB/RB  Switch tab      Y  Play", "Cruceta  Navegar      A  Cambiar      B  Inicio      LB/RB  Cambiar pestaña      Y  Jugar") \
    X(BrowserPadHelp, "A  Abrir      Esquerda  Voltar pasta      X  Usar esta pasta      B  Fechar", "A  Open      Left  Parent folder      X  Use this folder      B  Close", "A  Abrir      Izquierda  Carpeta superior      X  Usar esta carpeta      B  Cerrar") \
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
    X(SceneResolutionDesc, "1080p é o recomendado. 900p (PS4 base), 720p e 540p rendem mais FPS com menos nitidez; 1440p e 4K são mais nítidos e pesam muito na GPU.", "1080p is recommended. 900p (base PS4), 720p and 540p give more FPS and a softer picture; 1440p and 4K are sharper and much heavier for the GPU.", "1080p es lo recomendado. 900p (PS4 base), 720p y 540p dan más FPS con menos nitidez; 1440p y 4K son más nítidos y pesan mucho en la GPU.") \
    X(MsaaOriginal, "MSAA 4x (original)", "MSAA 4x (original)", "MSAA 4x (original)") \
    X(AntiAliasingOff, "Desligada", "Off", "Desactivado") \
    X(AntiAliasing, "Suavização (anti-aliasing)", "Anti-aliasing", "Suavizado (anti-aliasing)") \
    X(AntiAliasingDesc, "SMAA é o recomendado; MSAA 4x é o original, mais pesado. Vale na próxima vez que abrir o jogo.", "SMAA is recommended; MSAA 4x is the original and heavier. Applies at the next start of the game.", "SMAA es el recomendado; MSAA 4x es el original, más pesado. Se aplica al abrir el juego de nuevo.") \
    X(Brightness, "Brilho da imagem", "Picture brightness", "Brillo de la imagen") \
    X(BrightnessDesc, "100% é a imagem do próprio jogo. Também muda dentro do jogo, na hora.", "100% is the game's own picture. It can also be changed inside the game, at once.", "100% es la imagen del propio juego. También se cambia dentro del juego, al momento.") \
    X(TextureFilter, "Filtro de textura", "Texture filtering", "Filtro de texturas") \
    X(AnisoTimes, "Anisotrópico ", "Anisotropic ", "Anisotrópico ") \
    X(FpsCounter, "Contador de FPS", "FPS counter", "Contador de FPS") \
    X(FpsCounterDesc, "Mostra o FPS no canto da tela durante o jogo.", "Shows the FPS in the corner of the screen while playing.", "Muestra los FPS en la esquina de la pantalla durante el juego.") \
    X(TextureFilterDesc, "Desligado usa o filtro do próprio jogo e rende mais FPS; quanto maior, mais nítidas as superfícies inclinadas.", "Off uses the game's own filter and gives more FPS; higher makes slanted surfaces sharper.", "Desactivado usa el filtro del juego y da más FPS; cuanto mayor, más nítidas las superficies inclinadas.") \
    X(OutputResolution, "Resolução de saída", "Output resolution", "Resolución de salida") \
    X(OutputResolutionDesc, "Tamanho da janela e da interface; a cena 3D tem a opção acima.", "Size of the window and the interface; the 3D scene has the option above.", "Tamaño de la ventana y la interfaz; la escena 3D tiene su propia opción más arriba.") \
    X(FrameLimit, "Limite de quadros", "Frame rate limit", "Límite de cuadros") \
    X(Uncapped, "Desbloqueado", "Uncapped", "Sin límite") \
    X(FrameLimitDesc, "60 FPS real ou Desbloqueado; 30 FPS preservado como alternativa.", "Real 60 FPS or Uncapped; 30 FPS is kept as a fallback.", "60 FPS reales o Sin límite; 30 FPS se conserva como alternativa.") \
    X(GraphicsPreset, "Qualidade gráfica", "Graphics preset", "Calidad gráfica") \
    X(PresetHigh, "Alto (original PS4)", "High (PS4 original)", "Alto (original de PS4)") \
    X(GraphicsPresetDesc, "Preserva a integridade visual completa (pele, sangue, suor, sombras).", "Preserves the full visual fidelity (skin, blood, sweat, shadows).", "Conserva toda la calidad visual (piel, sangre, sudor, sombras).") \
    /* performance */ \
    X(PerformanceTitle, "DESEMPENHO", "PERFORMANCE", "RENDIMIENTO") \
    X(GraphicsLevelRow, "Nível gráfico", "Graphics level", "Nivel gráfico") \
    X(LevelLow, "Baixo", "Low", "Bajo") \
    X(LevelMedium, "Médio", "Medium", "Medio") \
    X(LevelHigh, "Alto (padrão)", "High (default)", "Alto (predeterminado)") \
    X(LevelCustom, "Personalizado", "Custom", "Personalizado") \
    X(GraphicsLevelDesc, "Alto: tudo ligado. Médio: sem desfoque, granulado e vinheta. Baixo: também sem sombras, público e bloom. Vale na próxima vez que o jogo abrir.", "High: everything on. Medium: no blur, grain or vignette. Low: no shadows, crowd or bloom either. Applies the next time the game starts.", "Alto: todo activado. Medio: sin desenfoque, grano ni viñeta. Bajo: tampoco sombras, público ni bloom. Se aplica la próxima vez que se abra el juego.") \
    X(Shadows, "Sombras", "Shadows", "Sombras") \
    X(ShadowsDesc, "Sombras projetadas pelos lutadores e pela luz da arena. Desligar alivia a GPU e a CPU. Vale na próxima vez que o jogo abrir.", "Shadows cast by the fighters and the arena lights. Off takes load from the GPU and CPU. Applies the next time the game starts.", "Sombras de los luchadores y de las luces de la arena. Desactivarlas alivia la GPU y la CPU. Se aplica la próxima vez que se abra el juego.") \
    X(Crowd, "Público", "Crowd", "Público") \
    X(CrowdDesc, "Torcida nas arquibancadas. Desligar deixa a arena vazia e reduz os desenhos por quadro. Vale na próxima vez que o jogo abrir.", "People in the stands. Off leaves the arena empty and lowers the draws per frame. Applies the next time the game starts.", "Gente en las gradas. Desactivarlo deja la arena vacía y reduce los dibujos por cuadro. Se aplica la próxima vez que se abra el juego.") \
    X(Bloom, "Brilho das luzes (bloom)", "Bloom", "Brillo de las luces (bloom)") \
    X(BloomDesc, "Halo ao redor das luzes fortes. Vale na próxima vez que o jogo abrir.", "Glow around bright lights. Applies the next time the game starts.", "Halo alrededor de las luces fuertes. Se aplica la próxima vez que se abra el juego.") \
    X(MotionBlur, "Desfoque de movimento", "Motion blur", "Desenfoque de movimiento") \
    X(MotionBlurDesc, "Borra a imagem em movimentos rápidos. Vale na próxima vez que o jogo abrir.", "Blurs the picture in fast movement. Applies the next time the game starts.", "Difumina la imagen en movimientos rápidos. Se aplica la próxima vez que se abra el juego.") \
    X(FilmGrain, "Granulado de filme", "Film grain", "Grano de película") \
    X(FilmGrainDesc, "Ruído de câmera sobre a imagem. Vale na próxima vez que o jogo abrir.", "Camera noise over the picture. Applies the next time the game starts.", "Ruido de cámara sobre la imagen. Se aplica la próxima vez que se abra el juego.") \
    X(Vignette, "Bordas escurecidas (vinheta)", "Vignette", "Bordes oscurecidos (viñeta)") \
    X(VignetteDesc, "Escurece os cantos da tela. Vale na próxima vez que o jogo abrir.", "Darkens the corners of the screen. Applies the next time the game starts.", "Oscurece las esquinas de la pantalla. Se aplica la próxima vez que se abra el juego.") \
    X(DlcUnlock, "Desbloquear DLC e itens da loja", "Unlock DLC and store items", "Desbloquear DLC y objetos de la tienda") \
    X(DlcUnlockDesc, "Libera lutadores de DLC e roupas e acessórios da loja, ignorando a checagem de compra do jogo.", "Unlocks DLC fighters and store clothing and accessories by skipping the game's ownership check.", "Libera luchadores de DLC y ropa y accesorios de la tienda, omitiendo la comprobación de compra del juego.") \
    X(SkipIntro, "Pular abertura do jogo", "Skip opening video", "Saltar vídeo de apertura") \
    X(SkipIntroDesc, "Pula o vídeo que toca quando o jogo abre.", "Skips the video that plays when the game opens.", "Salta el vídeo que se reproduce al abrir el juego.") \
    X(SkipEntrance, "Pular entrada dos lutadores", "Skip fighters' entrance", "Saltar entrada de los luchadores") \
    X(SkipEntranceDesc, "Vai direto para o octógono, sem a caminhada antes da luta.", "Goes straight to the octagon, without the walk before a fight.", "Va directo al octágono, sin la caminata antes de la pelea.") \
    /* measurement */ \
    X(Records, "Registros de desempenho", "Performance records", "Registros de rendimiento") \
    X(RecordsDesc, "Grava FPS, processador e GPU de cada sessão e deixa um .zip na pasta Downloads, para achar lentidões. Não grava vídeo nem envia nada.", "Records the FPS, processor and GPU of each session and leaves a .zip in your Downloads folder, to find slowdowns. No video, and nothing is sent.", "Graba los FPS, el procesador y la GPU de cada sesión y deja un .zip en Descargas, para encontrar ralentizaciones. No graba vídeo ni envía nada.") \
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
    X(NoGamepads, "Nenhum (Teclado/Mouse)", "None (Keyboard/Mouse)", "Ninguno (Teclado/Ratón)") \
    X(GamepadsDesc, "Suporte nativo a ROG Ally, Xbox, DualSense e DualShock 4 via SDL3.", "Native support for ROG Ally, Xbox, DualSense and DualShock 4 through SDL3.", "Soporte nativo para ROG Ally, Xbox, DualSense y DualShock 4 mediante SDL3.") \
    X(Rumble, "Vibração do controle", "Controller rumble", "Vibración del mando") \
    X(RumbleOn, "Ativada", "Enabled", "Activada") \
    X(RumbleOff, "Desativada", "Disabled", "Desactivada") \
    X(RumbleDesc, "Resposta tátil durante golpes e quedas.", "Haptic feedback during strikes and takedowns.", "Respuesta háptica durante golpes y derribos.") \
    X(ButtonIcons, "Botões mostrados no jogo", "Buttons shown in the game", "Botones que muestra el juego") \
    X(ButtonIconsDesc, "Desenho dos botões nos menus e na luta. Os arquivos do jogo não são alterados. Vale na próxima vez que o jogo abrir.", "Button pictures in menus and fights. The game's files are not changed. Applies the next time the game starts.", "Dibujo de los botones en los menús y el combate. Los archivos del juego no se modifican. Se aplica la próxima vez que se abra el juego.") \
    X(MouseSticks, "Mouse como analógicos", "Mouse as the sticks", "Ratón como palancas") \
    X(MouseSticksDesc, "Segure o clique esquerdo e mova o mouse: analógico esquerdo. Segure o clique direito: analógico direito. Soltar volta ao centro.", "Hold the left button and move the mouse: left stick. Hold the right button: right stick. Releasing returns it to the centre.", "Mantén el clic izquierdo y mueve el ratón: palanca izquierda. Con el clic derecho: palanca derecha. Al soltar vuelve al centro.") \
    X(TrophySound, "Som ao desbloquear conquista", "Trophy unlock sound", "Sonido al desbloquear un trofeo") \
    /* system */ \
    X(SystemTitle, "SISTEMA", "SYSTEM", "SISTEMA") \
    X(GameFolder, "Pasta do jogo de PS4 (CUSA14209/14204)", "PS4 game folder (CUSA14209/14204)", "Carpeta del juego de PS4 (CUSA14209/14204)") \
    X(SelectEllipsis, "Selecionar...", "Select...", "Seleccionar...") \
    X(GameFolderDesc, "Abre o seletor interno de pastas operável por controle, touch ou mouse.", "Opens the built-in folder browser, for controller, touch or mouse.", "Abre el selector interno de carpetas, para mando, pantalla táctil o ratón.") \
    X(AddToSteam, "Adicionar à Steam (com capas UFC 4)", "Add to Steam (with UFC 4 cover art)", "Añadir a Steam (con portadas de UFC 4)") \
    X(Run, "Executar", "Run", "Ejecutar") \
    X(UpdateRow, "Atualizar o UFC4MONS", "Update UFC4MONS", "Actualizar UFC4MONS") \
    X(UpdateNone, "Nenhum pacote encontrado", "No package found", "Ningún paquete encontrado") \
    X(UpdateDesc, "Instala o pacote UFC4MONS (.zip) que estiver ao lado do launcher ou em Downloads. Saves, troféus e ajustes não mudam.", "Installs the UFC4MONS package (.zip) found beside the launcher or in Downloads. Saves, trophies and settings stay as they are.", "Instala el paquete UFC4MONS (.zip) que esté junto al launcher o en Descargas. Partidas, trofeos y ajustes no cambian.") \
    X(RollbackRow, "Voltar à versão anterior", "Go back to the previous version", "Volver a la versión anterior") \
    X(RollbackDesc, "Desfaz a última atualização do UFC4MONS.", "Undoes the last UFC4MONS update.", "Deshace la última actualización de UFC4MONS.") \
    X(AddToSteamDesc, "Cria um atalho não Steam em shortcuts.vdf (com backup .bak) e instala as capas.", "Creates a non-Steam shortcut in shortcuts.vdf (with a .bak backup) and installs the cover art.", "Crea un acceso directo ajeno a Steam en shortcuts.vdf (con copia .bak) e instala las portadas.") \
    X(PlayerName, "Nome do jogador", "Player name", "Nombre del jugador") \
    X(PlayerNameDesc, "Aparece no menu do jogo no lugar de Player 1. Até 16 letras.", "Shown in the game's menu instead of Player 1. Up to 16 letters.", "Aparece en el menú del juego en lugar de Player 1. Hasta 16 letras.") \
    X(LanguageRow, "Idioma", "Language", "Idioma") \
    X(LanguageDesc, "Idioma do launcher e do jogo. Automático segue o idioma do sistema: ", "Language of the launcher and the game. Automatic follows the system language: ", "Idioma del launcher y del juego. Automático sigue el idioma del sistema: ") \
    X(LanguageNotTranslated, "sem tradução, usa English", "no translation, uses English", "sin traducción, usa English") \
    X(LanguageUnknown, "não informado", "not reported", "no informado") \
    X(ClearCache, "Limpar cache de shaders", "Clear the shader cache", "Limpiar la caché de shaders") \
    X(ConfirmClear, "Confirmar limpeza?", "Confirm clear?", "¿Confirmar limpieza?") \
    X(ClearSuffix, " (Limpar)", " (Clear)", " (Limpiar)") \
    X(ClearCacheDesc, "Remove apenas user/cache (SPIR-V + VkPipelineCache). Nunca altera saves ou troféus.", "Removes only user/cache (SPIR-V + VkPipelineCache). Never touches saves or trophies.", "Elimina solo user/cache (SPIR-V + VkPipelineCache). Nunca toca partidas ni trofeos.") \
    X(PressAgainClear, "Pressione novamente para confirmar a limpeza do cache.", "Press again to confirm clearing the shader cache.", "Pulsa de nuevo para confirmar la limpieza de la caché.") \
    X(DataFolder, "Pasta de saves e cache", "Saves and cache folder", "Carpeta de partidas y caché") \
    X(DataFolderDesc, "Seus saves ficam isolados em ~/.local/share/UFC4MONS/user/savedata.", "Your saves are kept apart in ~/.local/share/UFC4MONS/user/savedata.", "Tus partidas se guardan aparte en ~/.local/share/UFC4MONS/user/savedata.") \
    /* status of a session */ \
    X(SelectBeforePlay, "Selecione a pasta CUSA14209/14204 (eboot.bin) antes de jogar.", "Select the CUSA14209/14204 folder (eboot.bin) before playing.", "Selecciona la carpeta CUSA14209/14204 (eboot.bin) antes de jugar.") \
    X(RuntimeNotFound, "Runtime sacredfire-game não encontrado.", "Runtime sacredfire-game not found.", "No se encontró el runtime sacredfire-game.") \
    X(Preparing, "Preparando o jogo, leva alguns segundos", "Preparing the game, it takes a few seconds", "Preparando el juego, tarda unos segundos") \
    X(PrepareDone, "Jogo preparado. Pronto para jogar.", "Game prepared. Ready to play.", "Juego preparado. Listo para jugar.") \
    X(PrepareMissing, "A instalação do UFC4MONS está incompleta: extraia o pacote inteiro de novo.", "The UFC4MONS installation is incomplete: extract the whole package again.", "La instalación de UFC4MONS está incompleta: extrae de nuevo el paquete completo.") \
    X(PrepareFailed, "Falha na preparação do binário do jogo (python3 prepare.py).", "Preparing the game binary failed (python3 prepare.py).", "Falló la preparación del binario del juego (python3 prepare.py).") \
    X(PrepareCacheMissing, "Cache de preparação ausente.", "Preparation cache missing.", "Falta la caché de preparación.") \
    X(StartFailed, "Não foi possível iniciar o processo", "Could not start the process", "No se pudo iniciar el proceso") \
    X(ClearCacheEmpty, "O cache de shaders já está vazio.", "The shader cache is already empty.", "La caché de shaders ya está vacía.") \
    X(ClearCacheDone, "Cache limpo; saves e troféus intactos. Itens removidos: ", "Cache cleared; saves and trophies untouched. Items removed: ", "Caché limpia; partidas y trofeos intactos. Elementos eliminados: ") \
    /* saves: copies, export and import (tools/ufc4_saves.py) */ \
    X(SaveCopies, "Cópias do save", "Save copies", "Copias de la partida") \
    X(SaveCopiesDesc, "O save é copiado sozinho quando o jogo abre e fecha. Ficam as 5 últimas versões: escolha uma para voltar a ela.", "The save is copied on its own when the game opens and closes. The last 5 versions are kept: choose one to go back to it.", "La partida se copia sola al abrir y cerrar el juego. Se guardan las 5 últimas versiones: elige una para volver a ella.") \
    X(SaveCopiesTitle, "Voltar o save para qual versão?", "Go back to which version of the save?", "¿A qué versión de la partida quieres volver?") \
    X(SaveCopiesText, "O save atual é copiado antes. Os troféus continuam como estão.", "The current save is copied first. Trophies stay as they are.", "Antes se copia la partida actual. Los trofeos se quedan como están.") \
    X(NoSaveCopies, "Ainda não há cópias: jogue uma vez para o save existir.", "No copies yet: play once so that there is a save.", "Aún no hay copias: juega una vez para que exista la partida.") \
    X(ExportSave, "Exportar save", "Export save", "Exportar partida") \
    X(ExportSaveDesc, "Junta carreira, lutadores criados e troféus em um arquivo ao lado do UFC4MONS, para levar a outro aparelho.", "Puts career, created fighters and trophies in one file beside UFC4MONS, to take to another device.", "Reúne carrera, luchadores creados y trofeos en un archivo junto a UFC4MONS, para llevarlo a otro dispositivo.") \
    X(ImportSave, "Importar save", "Import save", "Importar partida") \
    X(ImportSaveDesc, "Procura saves do shadPS4, do UFC4 Native e arquivos exportados, e pergunta de onde trazer.", "Looks for saves of shadPS4, UFC4 Native and exported files, and asks where to bring it from.", "Busca partidas de shadPS4, UFC4 Native y archivos exportados, y pregunta de dónde traerla.") \
    X(ImportTitle, "De onde quer importar o save?", "Where do you want to import the save from?", "¿De dónde quieres importar la partida?") \
    X(ImportText, "O save atual é copiado antes e pode voltar em Cópias do save. O save de origem não muda.", "The current save is copied first and can come back in Save copies. The original one does not change.", "Antes se copia la partida actual y puede volver en Copias de la partida. La de origen no cambia.") \
    X(ImportNone, "Nenhum save encontrado sozinho. Escolha a pasta do shadPS4 ou do UFC4 Native.", "No save was found automatically. Choose the folder of shadPS4 or UFC4 Native.", "No se encontró ninguna partida. Elige la carpeta de shadPS4 o de UFC4 Native.") \
    X(ImportOther, "Escolher outra pasta...", "Choose another folder...", "Elegir otra carpeta...") \
    X(ExportedFile, "Arquivo exportado", "Exported file", "Archivo exportado") \
    X(NoCareer, "sem carreira", "no career", "sin carrera") \
    X(Cancel, "Cancelar", "Cancel", "Cancelar") \
    X(Looking, "Procurando saves...", "Looking for saves...", "Buscando partidas...") \
    X(SaveRestored, "Save restaurado. ", "Save restored. ", "Partida restaurada. ") \
    X(SaveImported, "Save importado. ", "Save imported. ", "Partida importada. ") \
    X(SaveExported, "Save exportado: ", "Save exported: ", "Partida exportada: ") \
    X(SaveBad, "Esse save está danificado e não foi usado. O seu continua como estava.", "That save is damaged and was not used. Yours is as it was.", "Esa partida está dañada y no se usó. La tuya sigue como estaba.") \
    X(SaveMissing, "Nenhum save do UFC 4 encontrado nesse lugar.", "No UFC 4 save was found there.", "No se encontró ninguna partida de UFC 4 ahí.") \
    X(SaveEmpty, "Ainda não há save para exportar.", "There is no save to export yet.", "Aún no hay partida para exportar.") \
    /* the game ended with an error */ \
    X(CrashTitle, "O jogo fechou por causa de um erro", "The game closed because of an error", "El juego se cerró por un error") \
    X(CrashGpu, "O driver da placa de vídeo parou de responder. Feche outros programas que usam a placa e atualize o driver se isso se repetir.", "The graphics driver stopped responding. Close other programs that use the graphics card, and update the driver if this happens again.", "El controlador gráfico dejó de responder. Cierra otros programas que usen la tarjeta gráfica y actualiza el controlador si se repite.") \
    X(CrashMemory, "O computador ficou sem memória para o jogo. Feche outros programas e tente de novo.", "The computer ran out of memory for the game. Close other programs and try again.", "El equipo se quedó sin memoria para el juego. Cierra otros programas e inténtalo de nuevo.") \
    X(CrashOther, "Foi um erro inesperado do UFC4MONS. Tente abrir de novo.", "It was an unexpected error of UFC4MONS. Try opening it again.", "Fue un error inesperado de UFC4MONS. Intenta abrirlo de nuevo.") \
    X(CrashSaveSafe, "O save foi copiado antes de o jogo abrir.", "Your save was copied before the game opened.", "Tu partida se copió antes de abrir el juego.") \
    X(CrashCode, "Código do erro: ", "Error code: ", "Código del error: ") \
    X(TryAgain, "Tentar de novo", "Try again", "Intentar de nuevo") \
    X(ReportSaved, "Um relatório do erro foi salvo em: ", "A report of the error was saved in: ", "Se guardó un informe del error en: ") \
    X(ReportPrivate, "Para ajudar a corrigir, abra uma issue no GitHub do projeto e anexe esse arquivo: github.com/monscriser/UFC4MONS/issues\nEle não leva seu nome, seu save nem arquivos do jogo, e nada é enviado sozinho.", "To help fix it, open an issue on the project's GitHub and attach this file: github.com/monscriser/UFC4MONS/issues\nIt does not have your name, your save or game files, and nothing is sent on its own.", "Para ayudar a corregirlo, abre una issue en el GitHub del proyecto y adjunta este archivo: github.com/monscriser/UFC4MONS/issues\nNo lleva tu nombre, tu partida ni archivos del juego, y nada se envía solo.") \
    X(ReportFailed, "Não foi possível salvar o relatório do erro.", "The report of the error could not be saved.", "No se pudo guardar el informe del error.") \
    X(BackToLauncher, "Voltar ao launcher", "Back to the launcher", "Volver al launcher") \
    /* shaders */ \
    X(PrepareShaders, "Preparar shaders", "Prepare shaders", "Preparar shaders") \
    X(PrepareShadersDesc, "Prepara os shaders aqui no launcher, sem abrir o jogo. Útil após limpar o cache ou atualizar o driver.", "Prepares the shaders here in the launcher, without opening the game. Useful after clearing the cache or updating the driver.", "Prepara los shaders aquí en el launcher, sin abrir el juego. Útil tras limpiar la caché o actualizar el controlador.") \
    X(PreparingShaders, "Preparando shaders", "Preparing shaders", "Preparando shaders") \
    X(ShadersNotFound, "Não encontrei os shaders nos arquivos do jogo. Eles serão preparados ao jogar.", "The shaders were not found in the game's files. They will be prepared as you play.", "No se encontraron los shaders en los archivos del juego. Se prepararán al jugar.") \
    X(ShadersDone, "Shaders prontos.", "Shaders ready.", "Shaders listos.") \
    /* helper tools and Steam */ \
    X(ToolLinuxOnly, "Disponível somente no Linux.", "Available on Linux only.", "Disponible solo en Linux.") \
    X(ToolNotFound, "Arquivo não encontrado: ", "File not found: ", "Archivo no encontrado: ") \
    X(ToolDone, "Concluído.", "Done.", "Completado.") \
    X(ToolError, "ERRO:", "ERROR:", "ERROR:") \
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
