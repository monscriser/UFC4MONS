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

/// Values of `language=` in ufc4mons_config.ini. 0, 1 and 2 are the ones of the first version.
enum Language : int {
    kLangAuto = -1, // follow the system
    kLangPtBr = 0,
    kLangEn = 1,
    kLangEsLatam = 2,
    kLangFr = 3,
    kLangIt = 4,
    kLangDe = 5,
    kLangEsSpain = 6,
    kLangCount = 7,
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
    {"pt_BR", "Português (BR)", 0, 17},  {"en", "English", 1, 1},   {"es_419", "Español (LATAM)", 2, 20},
    {"fr", "Français", 3, 2},            {"it", "Italiano", 4, 5},  {"de", "Deutsch", 5, 4},
    {"es_ES", "Español (España)", 2, 3},
};
static_assert(std::size(kLanguages) == kLangCount);

/// Order of the options in the System tab.
inline constexpr int kLanguageOrder[] = {kLangAuto, kLangPtBr, kLangEn, kLangEsLatam,
                                         kLangEsSpain, kLangFr, kLangIt, kLangDe};

/// "pt_BR.UTF-8", "es-419" or "de" to a Language; kLangAuto if there is no translation for it.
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
    if (lang == "fr") return kLangFr;
    if (lang == "it") return kLangIt;
    if (lang == "de") return kLangDe;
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

// X(key, Portuguese, English, Spanish, French, Italian, German)
// clang-format off
#define UFC4MONS_TEXTS(X) \
    /* top and bottom bars */ \
    X(InputPad, "Controle conectado", "Controller active", "Mando conectado", "Manette connectée", "Controller collegato", "Controller verbunden") \
    X(InputKeyboard, "Teclado e mouse", "Keyboard & mouse", "Teclado y ratón", "Clavier et souris", "Tastiera e mouse", "Tastatur und Maus") \
    X(TabHome, "Início", "Home", "Inicio", "Accueil", "Home", "Start") \
    X(TabGraphics, "Gráficos", "Graphics", "Gráficos", "Graphismes", "Grafica", "Grafik") \
    X(TabPerformance, "Desempenho", "Performance", "Rendimiento", "Performances", "Prestazioni", "Leistung") \
    X(TabMeasurement, "Medição", "Benchmark", "Medición", "Mesures", "Misurazioni", "Messung") \
    X(TabTrophies, "Troféus", "Trophies", "Trofeos", "Trophées", "Trofei", "Trophäen") \
    X(TabControls, "Controles", "Controls", "Controles", "Commandes", "Comandi", "Steuerung") \
    X(TabSystem, "Sistema", "System", "Sistema", "Système", "Sistema", "System") \
    /* folder browser */ \
    X(BrowserTitle, "Selecionar pasta do UFC 4 (CUSA14209)", "Select the UFC 4 folder (CUSA14209)", "Seleccionar carpeta de UFC 4 (CUSA14209)", "Choisir le dossier d'UFC 4 (CUSA14209)", "Seleziona la cartella di UFC 4 (CUSA14209)", "UFC-4-Ordner auswählen (CUSA14209)") \
    X(BrowserUp, ".. (Subir)", ".. (Up)", ".. (Subir)", ".. (Remonter)", ".. (Su)", ".. (Nach oben)") \
    X(BrowserHome, "Pasta pessoal", "Home", "Carpeta personal", "Dossier personnel", "Cartella home", "Home-Ordner") \
    X(BrowserUseReady, "USAR ESTA PASTA [UFC 4 PRONTO]", "USE THIS FOLDER [UFC 4 READY]", "USAR ESTA CARPETA [UFC 4 LISTO]", "UTILISER CE DOSSIER [UFC 4 PRÊT]", "USA QUESTA CARTELLA [UFC 4 PRONTO]", "DIESEN ORDNER NUTZEN [UFC 4 BEREIT]") \
    X(BrowserUse, "Usar esta pasta", "Use this folder", "Usar esta carpeta", "Utiliser ce dossier", "Usa questa cartella", "Diesen Ordner nutzen") \
    X(BrowserReadyTag, "[UFC 4 PRONTO]", "[UFC 4 READY]", "[UFC 4 LISTO]", "[UFC 4 PRÊT]", "[UFC 4 PRONTO]", "[UFC 4 BEREIT]") \
    X(BrowserClose, "Fechar (B / Esc)", "Close (B / Esc)", "Cerrar (B / Esc)", "Fermer (B / Échap)", "Chiudi (B / Esc)", "Schließen (B / Esc)") \
    X(BrowserError, "Não foi possível abrir esta pasta: ", "Could not open this folder: ", "No se pudo abrir esta carpeta: ", "Impossible d'ouvrir ce dossier : ", "Impossibile aprire la cartella: ", "Ordner kann nicht geöffnet werden: ") \
    /* home */ \
    X(GameFolderCaption, "PASTA DO JOGO (PS4)", "GAME FOLDER (PS4)", "CARPETA DEL JUEGO (PS4)", "DOSSIER DU JEU (PS4)", "CARTELLA DEL GIOCO (PS4)", "SPIELORDNER (PS4)") \
    X(SelectGameFolder, "Selecionar pasta CUSA14209...", "Select CUSA14209 folder...", "Seleccionar carpeta CUSA14209...", "Choisir le dossier CUSA14209...", "Seleziona cartella CUSA14209...", "CUSA14209-Ordner wählen...") \
    X(Play, "JOGAR", "PLAY", "JUGAR", "JOUER", "GIOCA", "SPIELEN") \
    X(HintsPad, "LB/RB  Trocar aba      A  Jogar / Selecionar      Y  Jogar", "LB/RB  Switch tab      A  Play / Select      Y  Play", "LB/RB  Cambiar pestaña      A  Jugar / Seleccionar      Y  Jugar", "LB/RB  Changer d'onglet      A  Jouer / Choisir      Y  Jouer", "LB/RB  Cambia scheda      A  Gioca / Seleziona      Y  Gioca", "LB/RB  Tab wechseln      A  Spielen / Auswählen      Y  Spielen") \
    X(HintsKeyboard, "Tab  Trocar aba      Enter  Jogar      F5  Iniciar", "Tab  Switch tab      Enter  Play      F5  Launch", "Tab  Cambiar pestaña      Enter  Jugar      F5  Iniciar", "Tab  Changer d'onglet      Entrée  Jouer      F5  Lancer", "Tab  Cambia scheda      Invio  Gioca      F5  Avvia", "Tab  Tab wechseln      Enter  Spielen      F5  Starten") \
    X(NavHelp, "Use as setas, o direcional ou a roda do mouse para navegar.", "Use the arrows, the D-pad or the mouse wheel to navigate.", "Usa las flechas, la cruceta o la rueda del ratón para navegar.", "Utilisez les flèches, la croix directionnelle ou la molette pour naviguer.", "Usa le frecce, il D-pad o la rotellina del mouse per spostarti.", "Mit den Pfeiltasten, dem Steuerkreuz oder dem Mausrad navigieren.") \
    /* shared values */ \
    X(Enabled, "Ativado", "Enabled", "Activado", "Activé", "Attivo", "Aktiviert") \
    X(Disabled, "Desativado", "Disabled", "Desactivado", "Désactivé", "Disattivato", "Deaktiviert") \
    X(DisabledDefault, "Desativado (padrão)", "Disabled (default)", "Desactivado (predeterminado)", "Désactivé (par défaut)", "Disattivato (predefinito)", "Deaktiviert (Standard)") \
    X(Automatic, "Automático", "Automatic", "Automático", "Automatique", "Automatico", "Automatisch") \
    /* graphics */ \
    X(GraphicsTitle, "GRÁFICOS", "GRAPHICS", "GRÁFICOS", "GRAPHISMES", "GRAFICA", "GRAFIK") \
    X(DisplayMode, "Modo de exibição", "Display mode", "Modo de pantalla", "Mode d'affichage", "Modalità schermo", "Anzeigemodus") \
    X(Fullscreen, "Tela cheia", "Fullscreen", "Pantalla completa", "Plein écran", "Schermo intero", "Vollbild") \
    X(Windowed, "Janela", "Windowed", "Ventana", "Fenêtré", "Finestra", "Fenster") \
    X(DisplayModeDesc, "Como o jogo ocupa a tela (recomendado Tela cheia no Game Mode).", "How the game fills the display (Fullscreen is recommended in Game Mode).", "Cómo ocupa el juego la pantalla (en Game Mode se recomienda Pantalla completa).", "Façon dont le jeu occupe l'écran (Plein écran recommandé en Game Mode).", "Come il gioco occupa lo schermo (in Game Mode è consigliato Schermo intero).", "Wie das Spiel den Bildschirm füllt (im Game Mode wird Vollbild empfohlen).") \
    X(SceneResolution, "Resolução da cena 3D", "3D scene resolution", "Resolución de la escena 3D", "Résolution de la scène 3D", "Risoluzione della scena 3D", "Auflösung der 3D-Szene") \
    X(Scene1080, "1920x1080 (PS4 Pro)", "1920x1080 (PS4 Pro)", "1920x1080 (PS4 Pro)", "1920x1080 (PS4 Pro)", "1920x1080 (PS4 Pro)", "1920x1080 (PS4 Pro)") \
    X(Scene900, "1600x900 (PS4 base)", "1600x900 (base PS4)", "1600x900 (PS4 base)", "1600x900 (PS4 standard)", "1600x900 (PS4 base)", "1600x900 (Standard-PS4)") \
    X(SceneResolutionDesc, "1080p nativo real, ou 900p como no PS4 base (mais FPS, menos nitidez).", "Real native 1080p, or 900p as on a base PS4 (more FPS, less sharp).", "1080p nativo real, o 900p como en la PS4 base (más FPS, menos nitidez).", "Vrai 1080p natif, ou 900p comme sur PS4 standard (plus de FPS, moins de netteté).", "Vero 1080p nativo, oppure 900p come su PS4 base (più FPS, meno nitidezza).", "Echtes natives 1080p oder 900p wie auf der Standard-PS4 (mehr FPS, weniger scharf).") \
    X(MsaaOriginal, "MSAA 4x (original)", "MSAA 4x (original)", "MSAA 4x (original)", "MSAA 4x (d'origine)", "MSAA 4x (originale)", "MSAA 4x (Original)") \
    X(AntiAliasingOff, "Desligada", "Off", "Desactivado", "Désactivé", "Disattivato", "Aus") \
    X(AntiAliasing, "Suavização (anti-aliasing)", "Anti-aliasing", "Suavizado (anti-aliasing)", "Anticrénelage", "Anti-aliasing", "Kantenglättung") \
    X(AntiAliasingDesc, "SMAA é o recomendado; MSAA 4x é o original, mais pesado. Vale na próxima vez que abrir o jogo.", "SMAA is recommended; MSAA 4x is the original and heavier. Applies at the next start of the game.", "SMAA es el recomendado; MSAA 4x es el original, más pesado. Se aplica al abrir el juego de nuevo.", "SMAA est recommandé ; MSAA 4x est l'original, plus lourd. Appliqué au prochain lancement du jeu.", "SMAA è consigliato; MSAA 4x è l'originale, più pesante. Si applica al prossimo avvio del gioco.", "SMAA wird empfohlen; MSAA 4x ist das Original und aufwendiger. Gilt ab dem nächsten Spielstart.") \
    X(TextureFilter, "Filtro de textura", "Texture filtering", "Filtro de texturas", "Filtrage des textures", "Filtro texture", "Texturfilterung") \
    X(Aniso16, "Anisotrópico 16x", "Anisotropic 16x", "Anisotrópico 16x", "Anisotrope 16x", "Anisotropico 16x", "Anisotrop 16x") \
    X(GameOwn, "Original do jogo", "Game's own", "Original del juego", "Celui du jeu", "Originale del gioco", "Wie im Spiel") \
    X(FpsCounter, "Contador de FPS", "FPS counter", "Contador de FPS", "Compteur de FPS", "Contatore FPS", "FPS-Anzeige") \
    X(FpsCounterDesc, "Mostra o FPS no canto da tela durante o jogo.", "Shows the FPS in the corner of the screen while playing.", "Muestra los FPS en la esquina de la pantalla durante el juego.", "Affiche les FPS dans le coin de l'écran pendant le jeu.", "Mostra gli FPS nell'angolo dello schermo durante il gioco.", "Zeigt die FPS während des Spiels in der Bildschirmecke.") \
    X(TextureFilterDesc, "Original do jogo rende mais FPS; 16x deixa superfícies inclinadas mais nítidas.", "The game's own gives more FPS; 16x makes slanted surfaces sharper.", "El original del juego da más FPS; 16x hace más nítidas las superficies inclinadas.", "Celui du jeu donne plus de FPS ; 16x rend les surfaces inclinées plus nettes.", "L'originale del gioco dà più FPS; 16x rende più nitide le superfici inclinate.", "Die Filterung des Spiels bringt mehr FPS; 16x macht schräge Flächen schärfer.") \
    X(OutputResolution, "Resolução de saída", "Output resolution", "Resolución de salida", "Résolution de sortie", "Risoluzione di uscita", "Ausgabeauflösung") \
    X(OutputResolutionDesc, "Tamanho da janela e da interface; a cena 3D tem a opção acima.", "Size of the window and the interface; the 3D scene has the option above.", "Tamaño de la ventana y la interfaz; la escena 3D tiene su propia opción más arriba.", "Taille de la fenêtre et de l'interface ; la scène 3D a sa propre option plus haut.", "Dimensione della finestra e dell'interfaccia; la scena 3D ha la sua opzione più in alto.", "Größe des Fensters und der Oberfläche; die 3D-Szene hat eine eigene Option weiter oben.") \
    X(FrameLimit, "Limite de quadros", "Frame rate limit", "Límite de cuadros", "Limite d'images par seconde", "Limite di fotogrammi", "Bildratenlimit") \
    X(Uncapped, "Desbloqueado", "Uncapped", "Sin límite", "Illimité", "Senza limite", "Unbegrenzt") \
    X(FrameLimitDesc, "60 FPS real ou Desbloqueado; 30 FPS preservado como alternativa.", "Real 60 FPS or Uncapped; 30 FPS is kept as a fallback.", "60 FPS reales o Sin límite; 30 FPS se conserva como alternativa.", "60 FPS réels ou Illimité ; 30 FPS reste disponible en solution de repli.", "60 FPS reali o Senza limite; 30 FPS resta come alternativa.", "Echte 60 FPS oder Unbegrenzt; 30 FPS bleibt als Ausweichlösung.") \
    X(FrameGen, "Frame Generation (FSR 3.1)", "Frame Generation (FSR 3.1)", "Generación de cuadros (FSR 3.1)", "Génération d'images (FSR 3.1)", "Generazione di fotogrammi (FSR 3.1)", "Frame Generation (FSR 3.1)") \
    X(ComingSoon, "Em breve", "Coming soon", "Próximamente", "Bientôt", "In arrivo", "Demnächst") \
    X(FrameGenDesc, "Ainda não disponível. O desempenho mostrado é sempre de quadros reais.", "Not available yet. The performance shown is always from real frames.", "Aún no disponible. El rendimiento mostrado es siempre de cuadros reales.", "Pas encore disponible. Les performances affichées sont toujours celles d'images réelles.", "Non ancora disponibile. Le prestazioni mostrate sono sempre di fotogrammi reali.", "Noch nicht verfügbar. Die angezeigte Leistung stammt immer von echten Bildern.") \
    X(GraphicsPreset, "Qualidade gráfica", "Graphics preset", "Calidad gráfica", "Qualité graphique", "Qualità grafica", "Grafikqualität") \
    X(PresetHigh, "Alto (original PS4)", "High (PS4 original)", "Alto (original de PS4)", "Élevée (d'origine PS4)", "Alta (originale PS4)", "Hoch (PS4-Original)") \
    X(GraphicsPresetDesc, "Preserva a integridade visual completa (pele, sangue, suor, sombras).", "Preserves the full visual fidelity (skin, blood, sweat, shadows).", "Conserva toda la calidad visual (piel, sangre, sudor, sombras).", "Conserve toute la fidélité visuelle (peau, sang, sueur, ombres).", "Mantiene tutta la fedeltà visiva (pelle, sangue, sudore, ombre).", "Erhält die volle Bildqualität (Haut, Blut, Schweiß, Schatten).") \
    /* performance */ \
    X(PerformanceTitle, "DESEMPENHO", "PERFORMANCE", "RENDIMIENTO", "PERFORMANCES", "PRESTAZIONI", "LEISTUNG") \
    X(DeferredReadback, "Leitura adiada de imagens", "Deferred image readback", "Lectura diferida de imágenes", "Relecture différée des images", "Lettura differita delle immagini", "Verzögertes Zurücklesen von Bildern") \
    X(EnabledFps5, "Ativado (+5% FPS)", "Enabled (+5% FPS)", "Activado (+5% FPS)", "Activé (+5 % FPS)", "Attivo (+5% FPS)", "Aktiviert (+5 % FPS)") \
    X(DeferredReadbackDesc, "Adia a leitura de imagens até a CPU realmente precisar delas (validado por 240 s no Ally).", "Delays image readbacks until the CPU really reads them (validated for 240 s on the Ally).", "Aplaza la lectura de imágenes hasta que la CPU las necesita de verdad (validado 240 s en el Ally).", "Retarde la relecture des images jusqu'à ce que le CPU en ait vraiment besoin (validé 240 s sur l'Ally).", "Rimanda la lettura delle immagini finché la CPU non ne ha davvero bisogno (verificato per 240 s su Ally).", "Verzögert das Zurücklesen von Bildern, bis die CPU sie wirklich braucht (240 s auf dem Ally geprüft).") \
    X(LinearReadback, "Leitura linear de imagens", "Linear image readback", "Lectura lineal de imágenes", "Relecture linéaire des images", "Lettura lineare delle immagini", "Lineares Zurücklesen von Bildern") \
    X(LinearStorage, "Storage-only (Max FPS)", "Storage-only (Max FPS)", "Storage-only (máx. FPS)", "Storage-only (FPS max.)", "Storage-only (FPS max)", "Storage-only (max. FPS)") \
    X(LinearAll, "Todos (compat. Carreira)", "All (Career compat.)", "Todas (compat. Carrera)", "Toutes (compat. Carrière)", "Tutte (compat. Carriera)", "Alle (Karriere-kompatibel)") \
    X(LinearReadbackDesc, "Storage-only maximiza os FPS em combate; 'Todos' melhora a compatibilidade no modo Carreira.", "Storage-only gives the most FPS in fights; 'All' improves compatibility in Career mode.", "Storage-only maximiza los FPS en combate; 'Todas' mejora la compatibilidad en el modo Carrera.", "Storage-only maximise les FPS en combat ; « Toutes » améliore la compatibilité du mode Carrière.", "Storage-only massimizza gli FPS in combattimento; 'Tutte' migliora la compatibilità in modalità Carriera.", "Storage-only bringt die meisten FPS im Kampf; „Alle“ verbessert die Kompatibilität im Karrieremodus.") \
    X(WriteWindow, "Escrita rápida na memória", "Fast memory writes", "Escritura rápida en memoria", "Écriture mémoire rapide", "Scrittura rapida in memoria", "Schnelles Schreiben in den Speicher") \
    X(Enabled256, "Ativado (256 B seguro)", "Enabled (256 B safe)", "Activado (256 B seguro)", "Activé (256 o, sûr)", "Attivo (256 B sicuro)", "Aktiviert (256 B, sicher)") \
    X(WriteWindowDesc, "Elimina o falso compartilhamento de páginas de 4 KiB sem risco de travamento.", "Removes false sharing of 4 KiB pages without a risk of crashes.", "Elimina la compartición falsa de páginas de 4 KiB sin riesgo de cierres.", "Élimine le faux partage des pages de 4 Kio sans risque de plantage.", "Elimina la falsa condivisione delle pagine da 4 KiB senza rischio di crash.", "Beseitigt False Sharing von 4-KiB-Seiten ohne Absturzrisiko.") \
    X(PrepWorkers, "Núcleos auxiliares da CPU", "CPU helper cores", "Núcleos auxiliares de la CPU", "Cœurs CPU auxiliaires", "Core ausiliari della CPU", "CPU-Hilfskerne") \
    X(PrepWorkersDesc, "4 núcleos venceram em 240 s no Z1 Extreme (69-71 FPS contra 66 FPS com 0).", "4 cores won the 240 s benchmark on the Z1 Extreme (69-71 FPS against 66 FPS with 0).", "4 núcleos ganaron la prueba de 240 s en el Z1 Extreme (69-71 FPS frente a 66 FPS con 0).", "4 cœurs ont gagné le test de 240 s sur le Z1 Extreme (69-71 FPS contre 66 FPS avec 0).", "4 core hanno vinto il test di 240 s su Z1 Extreme (69-71 FPS contro 66 FPS con 0).", "4 Kerne gewannen den 240-s-Test auf dem Z1 Extreme (69-71 FPS gegenüber 66 FPS mit 0).") \
    X(WarmShaders, "Preparar shaders ao abrir", "Prepare shaders at start", "Preparar shaders al abrir", "Préparer les shaders au lancement", "Prepara gli shader all'avvio", "Shader beim Start vorbereiten") \
    X(EnabledFastBoot, "Ativado (início rápido)", "Enabled (fast boot)", "Activado (inicio rápido)", "Activé (démarrage rapide)", "Attivo (avvio rapido)", "Aktiviert (schneller Start)") \
    X(WarmShadersDesc, "Salva o cache de shaders do driver e prepara os shaders em paralelo, em segundo plano.", "Saves the driver's shader cache and prepares the shaders in parallel, in the background.", "Guarda la caché de shaders del controlador y prepara los shaders en paralelo, en segundo plano.", "Enregistre le cache de shaders du pilote et prépare les shaders en parallèle, en arrière-plan.", "Salva la cache degli shader del driver e prepara gli shader in parallelo, in background.", "Speichert den Shader-Cache des Treibers und bereitet die Shader parallel im Hintergrund vor.") \
    X(TimerSleep, "Economia de energia da CPU", "CPU power saving", "Ahorro de energía de la CPU", "Économie d'énergie du CPU", "Risparmio energetico della CPU", "CPU-Energiesparen") \
    X(EnabledNoSpin, "Ativado (sem espera ativa)", "Enabled (no busy wait)", "Activado (sin espera activa)", "Activé (sans attente active)", "Attivo (senza attesa attiva)", "Aktiviert (kein aktives Warten)") \
    X(TimerSleepDesc, "A CPU dorme enquanto espera: sobra energia e calor para a GPU RDNA3 em 20 W e 15 W.", "The CPU sleeps while it waits: more power and heat budget for the RDNA3 GPU at 20 W and 15 W.", "La CPU duerme mientras espera: queda más energía y margen térmico para la GPU RDNA3 a 20 W y 15 W.", "Le CPU dort pendant l'attente : plus de puissance et de marge thermique pour le GPU RDNA3 à 20 W et 15 W.", "La CPU dorme mentre aspetta: più energia e margine termico per la GPU RDNA3 a 20 W e 15 W.", "Die CPU schläft beim Warten: mehr Energie- und Wärmebudget für die RDNA3-GPU bei 20 W und 15 W.") \
    X(Dcc, "Compressão de cor da GPU (DCC)", "GPU colour compression (DCC)", "Compresión de color de la GPU (DCC)", "Compression des couleurs du GPU (DCC)", "Compressione colore della GPU (DCC)", "GPU-Farbkompression (DCC)") \
    X(EnabledLow63, "Ativado (+6,3% 1% low)", "Enabled (+6.3% 1% low)", "Activado (+6,3% 1% low)", "Activé (+6,3 % 1% low)", "Attivo (+6,3% 1% low)", "Aktiviert (+6,3 % 1% low)") \
    X(DccDesc, "Ativa a compressão DCC da GPU nas imagens com MSAA 4x (reduz o P99 em 1,3 ms no Ally).", "Enables the GPU's DCC compression on 4x MSAA images (-1.3 ms P99 on the Ally).", "Activa la compresión DCC de la GPU en las imágenes con MSAA 4x (reduce el P99 en 1,3 ms en el Ally).", "Active la compression DCC du GPU sur les images en MSAA 4x (réduit le P99 de 1,3 ms sur l'Ally).", "Attiva la compressione DCC della GPU sulle immagini con MSAA 4x (riduce il P99 di 1,3 ms su Ally).", "Aktiviert die DCC-Kompression der GPU für Bilder mit MSAA 4x (senkt P99 auf dem Ally um 1,3 ms).") \
    X(FusedMad, "Shaders com MAD fundido", "Fused MAD shaders", "Shaders con MAD fusionado", "Shaders à MAD fusionné", "Shader con MAD fuso", "Shader mit fusioniertem MAD") \
    X(FusedMadDesc, "Uma instrução por MAD do PS4 (~1% de FPS). Trocar refaz o cache de shaders.", "One instruction per PS4 MAD (~1% FPS). Changing it rebuilds the shader cache.", "Una instrucción por cada MAD de la PS4 (~1% de FPS). Cambiarlo rehace la caché de shaders.", "Une instruction par MAD de la PS4 (~1 % de FPS). Le changer reconstruit le cache de shaders.", "Un'istruzione per ogni MAD della PS4 (~1% di FPS). Cambiarlo ricostruisce la cache degli shader.", "Ein Befehl pro MAD der PS4 (~1 % FPS). Eine Änderung baut den Shader-Cache neu auf.") \
    X(Wave32, "Shaders Wave32 (RDNA3)", "Wave32 shaders (RDNA3)", "Shaders Wave32 (RDNA3)", "Shaders Wave32 (RDNA3)", "Shader Wave32 (RDNA3)", "Wave32-Shader (RDNA3)") \
    X(EnabledP99, "Ativado (menor P99)", "Enabled (lower P99)", "Activado (menor P99)", "Activé (P99 réduit)", "Attivo (P99 più basso)", "Aktiviert (niedrigeres P99)") \
    X(Wave32Desc, "Opcional: Wave32 na RDNA3 para shaders sem operações de subgrupo (reduz o P99 para 21,2 ms).", "Optional: RDNA3 Wave32 for shaders without subgroup operations (lowers P99 to 21.2 ms).", "Opcional: Wave32 en RDNA3 para shaders sin operaciones de subgrupo (reduce el P99 a 21,2 ms).", "Facultatif : Wave32 sur RDNA3 pour les shaders sans opérations de sous-groupe (ramène le P99 à 21,2 ms).", "Facoltativo: Wave32 su RDNA3 per gli shader senza operazioni di sottogruppo (porta il P99 a 21,2 ms).", "Optional: RDNA3-Wave32 für Shader ohne Subgroup-Operationen (senkt P99 auf 21,2 ms).") \
    X(EarlyZ, "Teste de profundidade antecipado", "Early depth test", "Prueba de profundidad anticipada", "Test de profondeur anticipé", "Test di profondità anticipato", "Früher Tiefentest") \
    X(EnabledExperimental, "Ativado (experimental)", "Enabled (experimental)", "Activado (experimental)", "Activé (expérimental)", "Attivo (sperimentale)", "Aktiviert (experimentell)") \
    X(EarlyZDesc, "Opção experimental; desligada por padrão após o teste A/B no Z1 Extreme.", "Experimental option; off by default after the A/B test on the Z1 Extreme.", "Opción experimental; desactivada por defecto tras la prueba A/B en el Z1 Extreme.", "Option expérimentale ; désactivée par défaut après le test A/B sur le Z1 Extreme.", "Opzione sperimentale; disattivata per impostazione predefinita dopo il test A/B su Z1 Extreme.", "Experimentelle Option; nach dem A/B-Test auf dem Z1 Extreme standardmäßig aus.") \
    /* measurement */ \
    X(MeasurementTitle, "MEDIÇÃO", "BENCHMARK", "MEDICIÓN", "MESURES", "MISURAZIONI", "MESSUNG") \
    X(MeasureMode, "Modo Medição (telemetria 1 Hz)", "Measurement mode (1 Hz telemetry)", "Modo Medición (telemetría 1 Hz)", "Mode Mesures (télémétrie 1 Hz)", "Modalità Misurazione (telemetria 1 Hz)", "Messmodus (1-Hz-Telemetrie)") \
    X(MeasureModeDesc, "Grava frames.csv, telemetry.csv (GPU%/VRAM/GTT/W) e summary.json.", "Records frames.csv, telemetry.csv (GPU%/VRAM/GTT/W) and summary.json.", "Graba frames.csv, telemetry.csv (GPU%/VRAM/GTT/W) y summary.json.", "Enregistre frames.csv, telemetry.csv (GPU%/VRAM/GTT/W) et summary.json.", "Registra frames.csv, telemetry.csv (GPU%/VRAM/GTT/W) e summary.json.", "Zeichnet frames.csv, telemetry.csv (GPU%/VRAM/GTT/W) und summary.json auf.") \
    X(AbPreset, "Cenário A/B", "A/B preset", "Escenario A/B", "Scénario A/B", "Scenario A/B", "A/B-Szenario") \
    X(AbPresetDesc, "Alterna entre B1_opt, A_control, B2_prep0, B3_earlyz, C30_timing e D720_diag.", "Switches between B1_opt, A_control, B2_prep0, B3_earlyz, C30_timing and D720_diag.", "Alterna entre B1_opt, A_control, B2_prep0, B3_earlyz, C30_timing y D720_diag.", "Alterne entre B1_opt, A_control, B2_prep0, B3_earlyz, C30_timing et D720_diag.", "Passa tra B1_opt, A_control, B2_prep0, B3_earlyz, C30_timing e D720_diag.", "Wechselt zwischen B1_opt, A_control, B2_prep0, B3_earlyz, C30_timing und D720_diag.") \
    X(TdpLabel, "Rótulo TDP do Ally", "Ally TDP label", "Etiqueta TDP del Ally", "Étiquette TDP de l'Ally", "Etichetta TDP dell'Ally", "TDP-Bezeichnung des Ally") \
    X(TdpLabelDesc, "Identifica o perfil de potência usado na pasta da medição (20W / 25W / 15W).", "Names the power profile in the measurement folder (20W / 25W / 15W).", "Identifica el perfil de potencia en la carpeta de la medición (20W / 25W / 15W).", "Indique le profil de puissance dans le dossier de la mesure (20W / 25W / 15W).", "Indica il profilo di potenza nella cartella della misurazione (20W / 25W / 15W).", "Nennt das Leistungsprofil im Ordner der Messung (20W / 25W / 15W).") \
    X(MeasureFolder, "Pasta de medições", "Measurements folder", "Carpeta de mediciones", "Dossier des mesures", "Cartella delle misurazioni", "Ordner der Messungen") \
    X(MeasureFolderDesc, "Apenas dados técnicos sanitizados, sem saves ou arquivos do jogo.", "Sanitized technical data only, without saves or game files.", "Solo datos técnicos depurados, sin partidas ni archivos del juego.", "Uniquement des données techniques nettoyées, sans sauvegardes ni fichiers du jeu.", "Solo dati tecnici ripuliti, senza salvataggi né file del gioco.", "Nur bereinigte technische Daten, ohne Spielstände oder Spieldateien.") \
    /* trophies and cheats */ \
    X(TrophiesTitle, "TROFÉUS E CHEATS", "TROPHIES & CHEATS", "TROFEOS Y TRUCOS", "TROPHÉES ET TRICHES", "TROFEI E TRUCCHI", "TROPHÄEN UND CHEATS") \
    X(LocalTrophies, "Conquistas locais", "Local achievements", "Trofeos locales", "Trophées locaux", "Trofei locali", "Lokale Trophäen") \
    X(LocalTrophiesDesc, "Conquistas online desbloqueiam por metas offline equivalentes + Platina automática.", "Online trophies unlock through equivalent offline goals + automatic Platinum.", "Los trofeos online se desbloquean con metas offline equivalentes + Platino automático.", "Les trophées en ligne se débloquent par des objectifs hors ligne équivalents + Platine automatique.", "I trofei online si sbloccano con obiettivi offline equivalenti + Platino automatico.", "Online-Trophäen werden durch gleichwertige Offline-Ziele freigeschaltet + Platin automatisch.") \
    X(NoCareerSave, "Nenhum CAREERSAVE0 encontrado", "No CAREERSAVE0 found", "No se encontró CAREERSAVE0", "Aucun CAREERSAVE0 trouvé", "Nessun CAREERSAVE0 trovato", "Kein CAREERSAVE0 gefunden") \
    X(CareerSave, "Save do modo Carreira", "Career mode save", "Partida del modo Carrera", "Sauvegarde du mode Carrière", "Salvataggio modalità Carriera", "Karriere-Spielstand") \
    X(CareerSaveDesc, "Pressione Confirmar para recarregar o status do save CAREERSAVE0.", "Press Confirm to reload the status of the CAREERSAVE0 save.", "Pulsa Confirmar para recargar el estado de la partida CAREERSAVE0.", "Appuyez sur Confirmer pour recharger l'état de la sauvegarde CAREERSAVE0.", "Premi Conferma per ricaricare lo stato del salvataggio CAREERSAVE0.", "Bestätigen drücken, um den Status des Spielstands CAREERSAVE0 neu zu laden.") \
    X(CheatAddEvo, "Cheat Carreira: +5.000 Pontos de Evolução", "Career cheat: +5,000 Evolution Points", "Truco Carrera: +5.000 puntos de evolución", "Triche Carrière : +5 000 points d'évolution", "Trucco Carriera: +5.000 punti evoluzione", "Karriere-Cheat: +5.000 Entwicklungspunkte") \
    X(ApplyBackup, "Aplicar (backup .bak)", "Apply (.bak backup)", "Aplicar (copia .bak)", "Appliquer (copie .bak)", "Applica (backup .bak)", "Anwenden (.bak-Sicherung)") \
    X(CheatAddEvoDesc, "Adiciona 5.000 Pontos de Evolução no CAREERSAVE0 offline com CRC-64 e backup .bak.", "Adds 5,000 Evolution Points to the offline CAREERSAVE0 with CRC-64 and a .bak backup.", "Añade 5.000 puntos de evolución al CAREERSAVE0 offline con CRC-64 y copia .bak.", "Ajoute 5 000 points d'évolution au CAREERSAVE0 hors ligne, avec CRC-64 et copie .bak.", "Aggiunge 5.000 punti evoluzione al CAREERSAVE0 offline con CRC-64 e backup .bak.", "Fügt dem Offline-CAREERSAVE0 5.000 Entwicklungspunkte hinzu, mit CRC-64 und .bak-Sicherung.") \
    X(CheatSetEvo, "Cheat Carreira: Definir 50.000 Pontos de Evolução", "Career cheat: Set 50,000 Evolution Points", "Truco Carrera: Fijar 50.000 puntos de evolución", "Triche Carrière : Fixer 50 000 points d'évolution", "Trucco Carriera: Imposta 50.000 punti evoluzione", "Karriere-Cheat: 50.000 Entwicklungspunkte setzen") \
    X(CheatSetEvoDesc, "Define 50.000 Pontos de Evolução no CAREERSAVE0 offline (backup .bak automático).", "Sets 50,000 Evolution Points in the offline CAREERSAVE0 (automatic .bak backup).", "Fija 50.000 puntos de evolución en el CAREERSAVE0 offline (copia .bak automática).", "Fixe 50 000 points d'évolution dans le CAREERSAVE0 hors ligne (copie .bak automatique).", "Imposta 50.000 punti evoluzione nel CAREERSAVE0 offline (backup .bak automatico).", "Setzt 50.000 Entwicklungspunkte im Offline-CAREERSAVE0 (automatische .bak-Sicherung).") \
    X(CheatRatings, "Cheat Carreira: Atributos 100 (opcional)", "Career cheat: Ratings at 100 (optional)", "Truco Carrera: Atributos a 100 (opcional)", "Triche Carrière : Attributs à 100 (facultatif)", "Trucco Carriera: Attributi a 100 (facoltativo)", "Karriere-Cheat: Attribute auf 100 (optional)") \
    X(CheatRatingsDesc, "Eleva os atributos de combate do lutador para 100 no CAREERSAVE0 offline.", "Raises the fighter's combat ratings to 100 in the offline CAREERSAVE0.", "Sube los atributos de combate del luchador a 100 en el CAREERSAVE0 offline.", "Porte les attributs de combat du combattant à 100 dans le CAREERSAVE0 hors ligne.", "Porta a 100 gli attributi di combattimento del lottatore nel CAREERSAVE0 offline.", "Setzt die Kampfattribute des Kämpfers im Offline-CAREERSAVE0 auf 100.") \
    X(RestoreCareer, "Restaurar backup .bak do Carreira", "Restore the Career .bak backup", "Restaurar la copia .bak de Carrera", "Restaurer la copie .bak de la Carrière", "Ripristina il backup .bak della Carriera", "Karriere-Sicherung (.bak) wiederherstellen") \
    X(Restore, "Restaurar", "Restore", "Restaurar", "Restaurer", "Ripristina", "Wiederherstellen") \
    X(RestoreCareerDesc, "Desfaz alterações de cheats restaurando o CAREERSAVE0.bak intacto.", "Undoes cheat changes by restoring the untouched CAREERSAVE0.bak.", "Deshace los cambios de los trucos restaurando el CAREERSAVE0.bak intacto.", "Annule les modifications des triches en restaurant le CAREERSAVE0.bak intact.", "Annulla le modifiche dei trucchi ripristinando il CAREERSAVE0.bak intatto.", "Macht Cheat-Änderungen rückgängig, indem das unberührte CAREERSAVE0.bak wiederhergestellt wird.") \
    X(TrophyNumber, "Troféu #", "Trophy #", "Trofeo #", "Trophée #", "Trofeo #", "Trophäe #") \
    X(TrophyDesc, "Desbloqueado em gameplay local (CUSA14209).", "Unlocked in local gameplay (CUSA14209).", "Desbloqueado en partida local (CUSA14209).", "Débloqué en jeu local (CUSA14209).", "Sbloccato nel gioco locale (CUSA14209).", "Im lokalen Spiel freigeschaltet (CUSA14209).") \
    /* controls */ \
    X(ControlsTitle, "CONTROLES", "CONTROLS", "CONTROLES", "COMMANDES", "COMANDI", "STEUERUNG") \
    X(Gamepads, "Controles detectados (SDL3)", "Detected gamepads (SDL3)", "Mandos detectados (SDL3)", "Manettes détectées (SDL3)", "Controller rilevati (SDL3)", "Erkannte Controller (SDL3)") \
    X(Player2Pad, "Controle do jogador 2", "Player 2's controller", "Mando del jugador 2", "Manette du joueur 2", "Controller del giocatore 2", "Controller von Spieler 2") \
    X(Player2PadNone, "Nenhum", "None", "Ninguno", "Aucune", "Nessuno", "Keiner") \
    X(Player2PadDesc, "Escolha o controle de quem vai jogar com você na mesma tela.", "Choose the controller of whoever plays with you on the same screen.", "Elige el mando de quien juega contigo en la misma pantalla.", "Choisissez la manette de la personne qui joue avec vous sur le même écran.", "Scegli il controller di chi gioca con te sullo stesso schermo.", "Wähle den Controller der Person, die mit dir am selben Bildschirm spielt.") \
    X(NoGamepads, "Nenhum (Teclado/Mouse)", "None (Keyboard/Mouse)", "Ninguno (Teclado/Ratón)", "Aucune (Clavier/Souris)", "Nessuno (Tastiera/Mouse)", "Keine (Tastatur/Maus)") \
    X(GamepadsDesc, "Suporte nativo a ROG Ally, Xbox, DualSense e DualShock 4 via SDL3.", "Native support for ROG Ally, Xbox, DualSense and DualShock 4 through SDL3.", "Soporte nativo para ROG Ally, Xbox, DualSense y DualShock 4 mediante SDL3.", "Prise en charge native de ROG Ally, Xbox, DualSense et DualShock 4 via SDL3.", "Supporto nativo per ROG Ally, Xbox, DualSense e DualShock 4 tramite SDL3.", "Native Unterstützung für ROG Ally, Xbox, DualSense und DualShock 4 über SDL3.") \
    X(Rumble, "Vibração do controle", "Controller rumble", "Vibración del mando", "Vibration de la manette", "Vibrazione del controller", "Controller-Vibration") \
    X(RumbleOn, "Ativada", "Enabled", "Activada", "Activée", "Attiva", "Aktiviert") \
    X(RumbleOff, "Desativada", "Disabled", "Desactivada", "Désactivée", "Disattivata", "Deaktiviert") \
    X(RumbleDesc, "Resposta tátil durante golpes e quedas.", "Haptic feedback during strikes and takedowns.", "Respuesta háptica durante golpes y derribos.", "Retour haptique pendant les frappes et les amenées au sol.", "Feedback aptico durante colpi e atterramenti.", "Haptisches Feedback bei Schlägen und Takedowns.") \
    X(Volume, "Volume geral", "Master volume", "Volumen general", "Volume général", "Volume generale", "Gesamtlautstärke") \
    X(VolumeDesc, "Ajusta o volume padrão de saída.", "Adjusts the default output volume.", "Ajusta el volumen de salida predeterminado.", "Règle le volume de sortie par défaut.", "Regola il volume di uscita predefinito.", "Stellt die Standard-Ausgabelautstärke ein.") \
    /* system */ \
    X(SystemTitle, "SISTEMA", "SYSTEM", "SISTEMA", "SYSTÈME", "SISTEMA", "SYSTEM") \
    X(GameFolder, "Pasta do jogo de PS4 (CUSA14209)", "PS4 game folder (CUSA14209)", "Carpeta del juego de PS4 (CUSA14209)", "Dossier du jeu PS4 (CUSA14209)", "Cartella del gioco PS4 (CUSA14209)", "PS4-Spielordner (CUSA14209)") \
    X(SelectEllipsis, "Selecionar...", "Select...", "Seleccionar...", "Choisir...", "Seleziona...", "Auswählen...") \
    X(GameFolderDesc, "Abre o seletor interno de pastas operável por controle, touch ou mouse.", "Opens the built-in folder browser, for controller, touch or mouse.", "Abre el selector interno de carpetas, para mando, pantalla táctil o ratón.", "Ouvre le sélecteur de dossiers intégré, utilisable à la manette, au toucher ou à la souris.", "Apre il selettore di cartelle interno, utilizzabile con controller, touch o mouse.", "Öffnet die eingebaute Ordnerauswahl für Controller, Touch oder Maus.") \
    X(AddToSteam, "Adicionar à Steam (com capas UFC 4)", "Add to Steam (with UFC 4 cover art)", "Añadir a Steam (con portadas de UFC 4)", "Ajouter à Steam (avec jaquettes UFC 4)", "Aggiungi a Steam (con copertine UFC 4)", "Zu Steam hinzufügen (mit UFC-4-Covern)") \
    X(Run, "Executar", "Run", "Ejecutar", "Exécuter", "Esegui", "Ausführen") \
    X(AddToSteamDesc, "Cria um atalho não Steam em shortcuts.vdf (com backup .bak) e instala as capas.", "Creates a non-Steam shortcut in shortcuts.vdf (with a .bak backup) and installs the cover art.", "Crea un acceso directo ajeno a Steam en shortcuts.vdf (con copia .bak) e instala las portadas.", "Crée un raccourci non Steam dans shortcuts.vdf (avec copie .bak) et installe les jaquettes.", "Crea un collegamento non di Steam in shortcuts.vdf (con backup .bak) e installa le copertine.", "Erstellt eine Steam-fremde Verknüpfung in shortcuts.vdf (mit .bak-Sicherung) und installiert die Cover.") \
    X(LanguageRow, "Idioma", "Language", "Idioma", "Langue", "Lingua", "Sprache") \
    X(LanguageDesc, "Idioma do launcher e do jogo. Automático segue o idioma do sistema: ", "Language of the launcher and the game. Automatic follows the system language: ", "Idioma del launcher y del juego. Automático sigue el idioma del sistema: ", "Langue du launcher et du jeu. Automatique suit la langue du système : ", "Lingua del launcher e del gioco. Automatico segue la lingua del sistema: ", "Sprache des Launchers und des Spiels. Automatisch folgt der Systemsprache: ") \
    X(LanguageNotTranslated, "sem tradução, usa English", "no translation, uses English", "sin traducción, usa English", "pas de traduction, utilise English", "senza traduzione, usa English", "keine Übersetzung, nutzt English") \
    X(LanguageUnknown, "não informado", "not reported", "no informado", "non indiquée", "non indicata", "nicht angegeben") \
    X(ValidateFolder, "Validar pasta extraída (sem duplicar)", "Validate extracted folder (no copies)", "Validar carpeta extraída (sin duplicar)", "Valider le dossier extrait (sans copie)", "Convalida cartella estratta (senza copie)", "Entpackten Ordner prüfen (ohne Kopie)") \
    X(Verify, "Verificar", "Verify", "Verificar", "Vérifier", "Verifica", "Prüfen") \
    X(ValidateFolderDesc, "Valida eboot.bin e sce_sys/param.sfo na própria pasta, sem cópias extras.", "Validates eboot.bin and sce_sys/param.sfo in place, without extra copies.", "Valida eboot.bin y sce_sys/param.sfo en la propia carpeta, sin copias adicionales.", "Valide eboot.bin et sce_sys/param.sfo sur place, sans copie supplémentaire.", "Convalida eboot.bin e sce_sys/param.sfo sul posto, senza copie aggiuntive.", "Prüft eboot.bin und sce_sys/param.sfo direkt im Ordner, ohne zusätzliche Kopien.") \
    X(SelectFolderFirst, "Selecione a pasta do jogo primeiro.", "Select the game folder first.", "Selecciona primero la carpeta del juego.", "Choisissez d'abord le dossier du jeu.", "Seleziona prima la cartella del gioco.", "Zuerst den Spielordner auswählen.") \
    X(ValidatePkg, "Validar arquivos .pkg (Downloads)", "Validate .pkg files (Downloads)", "Validar archivos .pkg (Downloads)", "Valider les fichiers .pkg (Downloads)", "Convalida i file .pkg (Downloads)", ".pkg-Dateien prüfen (Downloads)") \
    X(Plan, "Planejar", "Plan", "Planificar", "Planifier", "Pianifica", "Planen") \
    X(ValidatePkgDesc, "Verifica cabeçalho PS4 PKG, Title ID e espaço em disco; NUNCA apaga PKGs.", "Checks the PS4 PKG header, Title ID and free space; NEVER deletes PKGs.", "Comprueba la cabecera PS4 PKG, el Title ID y el espacio en disco; NUNCA borra los PKG.", "Vérifie l'en-tête PS4 PKG, le Title ID et l'espace disque ; ne supprime JAMAIS les PKG.", "Controlla l'intestazione PS4 PKG, il Title ID e lo spazio su disco; NON elimina MAI i PKG.", "Prüft PS4-PKG-Header, Title ID und freien Speicherplatz; löscht NIEMALS PKGs.") \
    X(NoPkg, "Nenhum arquivo .pkg encontrado em ~/Downloads.", "No .pkg files found in ~/Downloads.", "No se encontraron archivos .pkg en ~/Downloads.", "Aucun fichier .pkg trouvé dans ~/Downloads.", "Nessun file .pkg trovato in ~/Downloads.", "Keine .pkg-Dateien in ~/Downloads gefunden.") \
    X(RuntimeRow, "Runtime detectado", "Detected runtime", "Runtime detectado", "Runtime détecté", "Runtime rilevato", "Erkannte Runtime") \
    X(Missing, "Ausente", "Missing", "Ausente", "Absent", "Assente", "Fehlt") \
    X(RuntimeDesc, "Binário nativo Linux com PGO + LTO + x86-64-v3 + UFC-89/90/91.", "Native Linux binary with PGO + LTO + x86-64-v3 + UFC-89/90/91.", "Binario nativo de Linux con PGO + LTO + x86-64-v3 + UFC-89/90/91.", "Binaire Linux natif avec PGO + LTO + x86-64-v3 + UFC-89/90/91.", "Binario nativo Linux con PGO + LTO + x86-64-v3 + UFC-89/90/91.", "Natives Linux-Programm mit PGO + LTO + x86-64-v3 + UFC-89/90/91.") \
    X(ClearCache, "Limpar cache de shaders", "Clear the shader cache", "Limpiar la caché de shaders", "Vider le cache de shaders", "Svuota la cache degli shader", "Shader-Cache leeren") \
    X(ConfirmClear, "Confirmar limpeza?", "Confirm clear?", "¿Confirmar limpieza?", "Confirmer ?", "Confermi?", "Wirklich leeren?") \
    X(ClearSuffix, " (Limpar)", " (Clear)", " (Limpiar)", " (Vider)", " (Svuota)", " (Leeren)") \
    X(ClearCacheDesc, "Remove apenas user/cache (SPIR-V + VkPipelineCache). Nunca altera saves ou troféus.", "Removes only user/cache (SPIR-V + VkPipelineCache). Never touches saves or trophies.", "Elimina solo user/cache (SPIR-V + VkPipelineCache). Nunca toca partidas ni trofeos.", "Supprime uniquement user/cache (SPIR-V + VkPipelineCache). Ne touche jamais aux sauvegardes ni aux trophées.", "Rimuove solo user/cache (SPIR-V + VkPipelineCache). Non tocca mai salvataggi o trofei.", "Entfernt nur user/cache (SPIR-V + VkPipelineCache). Spielstände und Trophäen bleiben unberührt.") \
    X(PressAgainClear, "Pressione novamente para confirmar a limpeza do cache.", "Press again to confirm clearing the shader cache.", "Pulsa de nuevo para confirmar la limpieza de la caché.", "Appuyez à nouveau pour confirmer le vidage du cache.", "Premi di nuovo per confermare lo svuotamento della cache.", "Zum Bestätigen des Leerens erneut drücken.") \
    X(DataFolder, "Pasta de saves e cache", "Saves and cache folder", "Carpeta de partidas y caché", "Dossier des sauvegardes et du cache", "Cartella di salvataggi e cache", "Ordner für Spielstände und Cache") \
    X(DataFolderDesc, "Seus saves ficam isolados em ~/.local/share/UFC4MONS/user/savedata.", "Your saves are kept apart in ~/.local/share/UFC4MONS/user/savedata.", "Tus partidas se guardan aparte en ~/.local/share/UFC4MONS/user/savedata.", "Vos sauvegardes sont conservées à part dans ~/.local/share/UFC4MONS/user/savedata.", "I tuoi salvataggi restano separati in ~/.local/share/UFC4MONS/user/savedata.", "Deine Spielstände liegen getrennt in ~/.local/share/UFC4MONS/user/savedata.") \
    /* status of a session */ \
    X(SelectBeforePlay, "Selecione a pasta CUSA14209 (eboot.bin) antes de jogar.", "Select the CUSA14209 folder (eboot.bin) before playing.", "Selecciona la carpeta CUSA14209 (eboot.bin) antes de jugar.", "Choisissez le dossier CUSA14209 (eboot.bin) avant de jouer.", "Seleziona la cartella CUSA14209 (eboot.bin) prima di giocare.", "Vor dem Spielen den Ordner CUSA14209 (eboot.bin) auswählen.") \
    X(RuntimeNotFound, "Runtime sacredfire-game não encontrado.", "Runtime sacredfire-game not found.", "No se encontró el runtime sacredfire-game.", "Runtime sacredfire-game introuvable.", "Runtime sacredfire-game non trovato.", "Runtime sacredfire-game nicht gefunden.") \
    X(SessionEnded, "Sessão encerrada (código ", "Session ended (code ", "Sesión finalizada (código ", "Session terminée (code ", "Sessione terminata (codice ", "Sitzung beendet (Code ") \
    X(GameExited, "Jogo encerrado (código ", "Game exited (code ", "Juego cerrado (código ", "Jeu fermé (code ", "Gioco chiuso (codice ", "Spiel beendet (Code ") \
    X(PrepareMissing, "Scripts de preparação (prepare.py / aerolib.inl) não encontrados.", "Preparation scripts (prepare.py / aerolib.inl) not found.", "No se encontraron los scripts de preparación (prepare.py / aerolib.inl).", "Scripts de préparation (prepare.py / aerolib.inl) introuvables.", "Script di preparazione (prepare.py / aerolib.inl) non trovati.", "Vorbereitungsskripte (prepare.py / aerolib.inl) nicht gefunden.") \
    X(PrepareFailed, "Falha na preparação do binário do jogo (python3 prepare.py).", "Preparing the game binary failed (python3 prepare.py).", "Falló la preparación del binario del juego (python3 prepare.py).", "Échec de la préparation du binaire du jeu (python3 prepare.py).", "Preparazione del binario del gioco non riuscita (python3 prepare.py).", "Vorbereitung der Spieldatei fehlgeschlagen (python3 prepare.py).") \
    X(PrepareCacheMissing, "Cache de preparação ausente.", "Preparation cache missing.", "Falta la caché de preparación.", "Cache de préparation absent.", "Cache di preparazione assente.", "Vorbereitungs-Cache fehlt.") \
    X(StartFailed, "Não foi possível iniciar o processo", "Could not start the process", "No se pudo iniciar el proceso", "Impossible de démarrer le processus", "Impossibile avviare il processo", "Prozess konnte nicht gestartet werden") \
    X(ClearCacheEmpty, "O cache de shaders já está vazio.", "The shader cache is already empty.", "La caché de shaders ya está vacía.", "Le cache de shaders est déjà vide.", "La cache degli shader è già vuota.", "Der Shader-Cache ist bereits leer.") \
    X(ClearCacheDone, "Cache limpo; saves e troféus intactos. Itens removidos: ", "Cache cleared; saves and trophies untouched. Items removed: ", "Caché limpia; partidas y trofeos intactos. Elementos eliminados: ", "Cache vidé ; sauvegardes et trophées intacts. Éléments supprimés : ", "Cache svuotata; salvataggi e trofei intatti. Elementi rimossi: ", "Cache geleert; Spielstände und Trophäen unberührt. Entfernte Elemente: ") \
    /* helper tools and Steam */ \
    X(ToolLinuxOnly, "Disponível somente no Linux.", "Available on Linux only.", "Disponible solo en Linux.", "Disponible uniquement sous Linux.", "Disponibile solo su Linux.", "Nur unter Linux verfügbar.") \
    X(ToolNotFound, "Arquivo não encontrado: ", "File not found: ", "Archivo no encontrado: ", "Fichier introuvable : ", "File non trovato: ", "Datei nicht gefunden: ") \
    X(ToolDone, "Concluído.", "Done.", "Completado.", "Terminé.", "Completato.", "Fertig.") \
    X(ToolError, "ERRO:", "ERROR:", "ERROR:", "ERREUR :", "ERRORE:", "FEHLER:") \
    X(ToolValidated, "validado na própria pasta", "validated in place", "validado en la propia carpeta", "validé sur place", "convalidato sul posto", "im Ordner geprüft") \
    X(ToolNoCopies, "0 cópias", "0 copies", "0 copias", "0 copie", "0 copie", "0 Kopien") \
    X(ToolSpaceOk, "espaço OK, PKGs preservados", "space OK, PKGs kept", "espacio OK, PKG conservados", "espace OK, PKG conservés", "spazio OK, PKG conservati", "Speicherplatz OK, PKGs behalten") \
    X(ToolRestored, "save restaurado de .bak para", "save restored from .bak to", "partida restaurada de .bak a", "sauvegarde restaurée du .bak vers", "salvataggio ripristinato da .bak a", "Spielstand aus .bak wiederhergestellt nach") \
    X(ToolBackupSaved, "backup .bak salvo", ".bak backup saved", "copia .bak guardada", "copie .bak enregistrée", "backup .bak salvato", ".bak-Sicherung gespeichert") \
    X(SteamNotFound, "Steam não encontrada em ~/.local/share/Steam/userdata.", "Steam not found in ~/.local/share/Steam/userdata.", "No se encontró Steam en ~/.local/share/Steam/userdata.", "Steam introuvable dans ~/.local/share/Steam/userdata.", "Steam non trovato in ~/.local/share/Steam/userdata.", "Steam nicht gefunden in ~/.local/share/Steam/userdata.") \
    X(WriteFailed, "Falha ao gravar ", "Could not write ", "No se pudo escribir ", "Échec de l'écriture de ", "Impossibile scrivere ", "Schreiben fehlgeschlagen: ") \
    X(SteamAdded, "Adicionado à Steam com capas UFC 4. Reinicie a Steam para aparecer no Game Mode. Perfis: ", "Added to Steam with UFC 4 cover art. Restart Steam to see it in Game Mode. Profiles: ", "Añadido a Steam con portadas de UFC 4. Reinicia Steam para verlo en Game Mode. Perfiles: ", "Ajouté à Steam avec jaquettes UFC 4. Redémarrez Steam pour le voir en Game Mode. Profils : ", "Aggiunto a Steam con copertine UFC 4. Riavvia Steam per vederlo in Game Mode. Profili: ", "Mit UFC-4-Covern zu Steam hinzugefügt. Steam neu starten, damit es im Game Mode erscheint. Profile: ")
// clang-format on

enum class Text : int {
#define UFC4MONS_TEXT_KEY(key, pt, en, es, fr, it, de) key,
    UFC4MONS_TEXTS(UFC4MONS_TEXT_KEY)
#undef UFC4MONS_TEXT_KEY
    Count
};

inline constexpr const char* kTexts[static_cast<int>(Text::Count)][6] = {
#define UFC4MONS_TEXT_ROW(key, pt, en, es, fr, it, de) {pt, en, es, fr, it, de},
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
