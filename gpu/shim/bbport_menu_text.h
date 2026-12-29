// SPDX-License-Identifier: GPL-2.0-or-later
// ufc4mons: the in-game menu's texts in the launcher's languages (Russian stays beside the English
// text at its use, as bbport has it). A text missing here shows in English.
#pragma once

#include <array>
#include <string_view>
#include <unordered_map>

namespace BbMenuText {

// Portuguese (Brazil), Spanish, French, Italian, German.
using Row = std::array<const char*, 5>;

inline const std::unordered_map<std::string_view, Row>& Table() {
    static const std::unordered_map<std::string_view, Row> table = {
        {"Language", {"Idioma", "Idioma", "Langue", "Lingua", "Sprache"}},
        {"Automatic", {"Automático", "Automático", "Automatique", "Automatico", "Automatisch"}},
        {"Graphics", {"Gráficos", "Gráficos", "Graphismes", "Grafica", "Grafik"}},
        {"MSAA 4x (the game's own)", {"MSAA 4x (o do jogo)", "MSAA 4x (el del juego)", "MSAA 4x (celui du jeu)", "MSAA 4x (quello del gioco)", "MSAA 4x (wie im Spiel)"}},
        {"Off", {"Desligado", "Desactivado", "Désactivé", "Disattivato", "Aus"}},
        {"Anti-aliasing", {"Suavização de bordas", "Suavizado de bordes", "Anticrénelage", "Anti-aliasing", "Kantenglättung"}},
        {"Restart the game to apply.", {"Reinicie o jogo para aplicar.", "Reinicia el juego para aplicar.", "Redémarrez le jeu pour appliquer.", "Riavvia il gioco per applicare.", "Zum Anwenden das Spiel neu starten."}},
        {"MSAA 4x is the sharpest and the heaviest. SMAA and FXAA draw the scene once per pixel and smooth the finished picture; switching between them applies at once.",
         {"MSAA 4x é o mais nítido e o mais pesado. SMAA e FXAA desenham a cena uma vez por pixel e suavizam a imagem pronta; trocar entre eles vale na hora.",
          "MSAA 4x es el más nítido y el más pesado. SMAA y FXAA dibujan la escena una vez por píxel y suavizan la imagen final; cambiar entre ellos se aplica al instante.",
          "Le MSAA 4x est le plus net et le plus lourd. SMAA et FXAA dessinent la scène une fois par pixel et lissent l'image finale ; passer de l'un à l'autre est immédiat.",
          "MSAA 4x è il più nitido e il più pesante. SMAA e FXAA disegnano la scena una volta per pixel e ammorbidiscono l'immagine finale; il passaggio tra i due è immediato.",
          "MSAA 4x ist am schärfsten und am aufwendigsten. SMAA und FXAA zeichnen die Szene einmal pro Pixel und glätten das fertige Bild; der Wechsel zwischen beiden wirkt sofort."}},
        {"Anisotropic 16x", {"Filtro anisotrópico 16x", "Filtro anisotrópico 16x", "Filtrage anisotrope 16x", "Filtro anisotropico 16x", "Anisotrope Filterung 16x"}},
        {"Off: the game's own filtering, more FPS. On: slanted surfaces such as the canvas look sharper, about 3-4% fewer FPS. Applies at once.",
         {"Desligado: filtro do próprio jogo, mais FPS. Ligado: superfícies inclinadas, como a lona, ficam mais nítidas, com 3 a 4% menos FPS. Vale na hora.",
          "Desactivado: filtrado del juego, más FPS. Activado: las superficies inclinadas, como la lona, se ven más nítidas, con un 3-4 % menos de FPS. Se aplica al instante.",
          "Désactivé : filtrage du jeu, plus de FPS. Activé : les surfaces inclinées comme le tapis sont plus nettes, environ 3 à 4 % de FPS en moins. Effet immédiat.",
          "Disattivato: filtro del gioco, più FPS. Attivato: le superfici inclinate, come il tappeto, sono più nitide, circa 3-4% di FPS in meno. Effetto immediato.",
          "Aus: Filterung des Spiels, mehr FPS. An: schräge Flächen wie die Matte wirken schärfer, etwa 3-4 % weniger FPS. Wirkt sofort."}},
        {"Controllers", {"Controles", "Mandos", "Manettes", "Controller", "Controller"}},
        {"Player", {"Jogador", "Jugador", "Joueur", "Giocatore", "Spieler"}},
        {"(first / last used)", {"(primeiro / último usado)", "(primero / último usado)", "(première / dernière utilisée)", "(primo / ultimo usato)", "(erster / zuletzt benutzter)"}},
        {"(none)", {"(nenhum)", "(ninguno)", "(aucune)", "(nessuno)", "(keiner)"}},
        {"Player 2 joins while their controller is connected", {"O jogador 2 entra enquanto o controle dele estiver conectado", "El jugador 2 entra mientras su mando esté conectado", "Le joueur 2 participe tant que sa manette est connectée", "Il giocatore 2 partecipa finché il suo controller è collegato", "Spieler 2 ist dabei, solange sein Controller verbunden ist"}},
        {"Trophies and Career", {"Conquistas e Carreira", "Trofeos y Carrera", "Trophées et Carrière", "Trofei e Carriera", "Trophäen und Karriere"}},
        {"Local trophies: %u of 28", {"Conquistas locais: %u de 28", "Trofeos locales: %u de 28", "Trophées locaux : %u sur 28", "Trofei locali: %u di 28", "Lokale Trophäen: %u von 28"}},
        {"Unlocked: ", {"Desbloqueadas: ", "Desbloqueados: ", "Débloqués : ", "Sbloccati: ", "Freigeschaltet: "}},
        {"Career cheats are in the launcher (Trophies/Cheats tab).", {"Os cheats da Carreira ficam no launcher (aba Troféus/Cheats).", "Los trucos de Carrera están en el launcher (pestaña Trofeos/Trucos).", "Les astuces de la Carrière sont dans le launcher (onglet Trophées/Astuces).", "I trucchi della Carriera sono nel launcher (scheda Trofei/Trucchi).", "Die Karriere-Cheats sind im Launcher (Tab Trophäen/Cheats)."}},
        {"Trophy #%d unlocked", {"Conquista #%d desbloqueada", "Trofeo n.º %d desbloqueado", "Trophée n° %d débloqué", "Trofeo n. %d sbloccato", "Trophäe Nr. %d freigeschaltet"}},
        {"Other", {"Outros", "Otros", "Autres", "Altro", "Sonstiges"}},
        {"FPS counter in corner", {"Contador de FPS no canto", "Contador de FPS en la esquina", "Compteur de FPS dans le coin", "Contatore FPS nell'angolo", "FPS-Anzeige in der Ecke"}},
        {"Rescan controllers", {"Procurar controles de novo", "Buscar mandos de nuevo", "Rechercher les manettes", "Cerca di nuovo i controller", "Controller neu suchen"}},
        {"For a controller connected after the game started and not seen by it.", {"Para um controle ligado depois de o jogo abrir e que ele não reconheceu.", "Para un mando conectado después de iniciar el juego y que este no detectó.", "Pour une manette branchée après le lancement du jeu et non détectée.", "Per un controller collegato dopo l'avvio del gioco e non rilevato.", "Für einen Controller, der nach dem Spielstart verbunden und nicht erkannt wurde."}},
        {"Close", {"Fechar", "Cerrar", "Fermer", "Chiudi", "Schließen"}},
        {"Press again to quit", {"Aperte de novo para sair", "Pulsa otra vez para salir", "Appuyez encore pour quitter", "Premi di nuovo per uscire", "Zum Beenden erneut drücken"}},
        {"Quit game", {"Sair do jogo", "Salir del juego", "Quitter le jeu", "Esci dal gioco", "Spiel beenden"}},
        {"Settings are saved automatically", {"As opções são salvas sozinhas", "Las opciones se guardan solas", "Les réglages sont enregistrés automatiquement", "Le opzioni si salvano da sole", "Einstellungen werden automatisch gespeichert"}},
        {"Changes apply after restarting the game", {"As mudanças valem depois de reiniciar o jogo", "Los cambios se aplican al reiniciar el juego", "Les changements s'appliquent après redémarrage du jeu", "Le modifiche si applicano al riavvio del gioco", "Änderungen gelten nach einem Neustart des Spiels"}},
        {"Apply and restart game", {"Aplicar e reiniciar o jogo", "Aplicar y reiniciar el juego", "Appliquer et redémarrer le jeu", "Applica e riavvia il gioco", "Anwenden und Spiel neu starten"}},
        {"Keyboard: type, Backspace = delete, Enter = OK, Esc = cancel", {"Teclado: digite, Backspace = apagar, Enter = OK, Esc = cancelar", "Teclado: escribe, Retroceso = borrar, Intro = aceptar, Esc = cancelar", "Clavier : saisissez, Retour arrière = effacer, Entrée = OK, Échap = annuler", "Tastiera: scrivi, Backspace = cancella, Invio = OK, Esc = annulla", "Tastatur: tippen, Rücktaste = löschen, Enter = OK, Esc = abbrechen"}},
    };
    return table;
}

} // namespace BbMenuText
