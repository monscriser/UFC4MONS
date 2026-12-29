// SPDX-License-Identifier: GPL-2.0-or-later
// ufc4mons: the overlay's texts (text dialog, trophy toast) in the launcher's languages (Russian stays beside the English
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
        {"Trophy #%d unlocked", {"Conquista #%d desbloqueada", "Trofeo n.º %d desbloqueado", "Trophée n° %d débloqué", "Trofeo n. %d sbloccato", "Trophäe Nr. %d freigeschaltet"}},
        {"Keyboard: type, Backspace = delete, Enter = OK, Esc = cancel", {"Teclado: digite, Backspace = apagar, Enter = OK, Esc = cancelar", "Teclado: escribe, Retroceso = borrar, Intro = aceptar, Esc = cancelar", "Clavier : saisissez, Retour arrière = effacer, Entrée = OK, Échap = annuler", "Tastiera: scrivi, Backspace = cancella, Invio = OK, Esc = annulla", "Tastatur: tippen, Rücktaste = löschen, Enter = OK, Esc = abbrechen"}},
    };
    return table;
}

} // namespace BbMenuText
