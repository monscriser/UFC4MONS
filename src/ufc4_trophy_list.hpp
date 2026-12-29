// SPDX-License-Identifier: GPL-2.0-or-later
// UFC 4's 28 trophies, for the launcher's list and the notification in the game. The names and texts
// are our own translation of the public list: the game's file has them encrypted. The pictures are
// read from the player's own copy (sce_sys/trophy/trophy00.trp, not encrypted), never shipped.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace ufc4 {

struct TrophyInfo {
    char grade;          // P, G, S, B
    const char* name[3]; // Portuguese, English, Spanish
    const char* desc[3];
};

// clang-format off
inline constexpr TrophyInfo kTrophies[] = {
    {'P', {"O Colecionador", "The Collector", "El coleccionista"}, {"Conquiste todos os outros troféus.", "Earn every other trophy.", "Consigue todos los demás trofeos."}},
    {'B', {"Jogado aos Lobos", "Thrown to the Wolves", "Arrojado a los lobos"}, {"Faça sua estreia amadora na abertura do jogo.", "Make your amateur debut in the opening.", "Debuta como amateur en la apertura del juego."}},
    {'S', {"Oferta Arriscada", "Risky Offer", "Oferta arriesgada"}, {"Aceite uma luta amadora contra um wrestler de nível alto.", "Take an amateur fight against a high-level wrestler.", "Acepta una pelea amateur contra un luchador de alto nivel."}},
    {'S', {"O Profissional", "The Pro", "El profesional"}, {"Termine o treinamento e assine o primeiro contrato da Carreira.", "Finish training and sign your first Career contract.", "Termina el entrenamiento y firma tu primer contrato de Carrera."}},
    {'S', {"Ao Vivo e Sem Freio", "Unleashed on Cam", "Desatado ante la cámara"}, {"Nocauteie o parceiro num treino transmitido na Carreira.", "Knock out your partner in a streamed Career session.", "Noquea a tu compañero en una sesión transmitida de Carrera."}},
    {'S', {"Funcionário do Mês", "Employee of the Month", "Empleado del mes"}, {"Cumpra um bônus opcional de contrato na Carreira.", "Complete an optional contract bonus in Career.", "Cumple un bono opcional de contrato en Carrera."}},
    {'S', {"Sem Dor, Sem Ganho", "No Pain No Gain", "Sin dolor no hay gloria"}, {"Sofra uma lesão grave e vença a luta na Carreira.", "Suffer a major injury and still win in Career.", "Sufre una lesión grave y gana la pelea en Carrera."}},
    {'S', {"Estou de Volta!", "I'm Back!", "¡He vuelto!"}, {"Recupere um ponto de atributo perdido com Pontos de Evolução.", "Win back a lost attribute point with Evolution Points.", "Recupera un punto de atributo perdido con puntos de evolución."}},
    {'S', {"Entre os Melhores", "Rubbing Shoulders with the Best", "Codo a codo con los mejores"}, {"Convide um lutador do top 5 e aprenda um golpe novo na Carreira.", "Invite a top 5 fighter and learn a new move in Career.", "Invita a un peleador del top 5 y aprende un golpe nuevo."}},
    {'S', {"Fiz a Lição de Casa", "Did My Homework", "Hice los deberes"}, {"Libere todos os planos de luta de um adversário na Carreira.", "Unlock every gameplan for a fighter in Career.", "Desbloquea todos los planes de pelea de un rival en Carrera."}},
    {'S', {"Além do Esperado", "Overachiever", "Más de lo esperado"}, {"Complete todos os desafios opcionais de um sparring na Carreira.", "Complete all optional challenges of a Career sparring session.", "Completa todos los desafíos opcionales de un sparring."}},
    {'G', {"Invicto", "Undefeated", "Invicto"}, {"Defenda o cinturão 12 vezes seguidas na Carreira.", "Defend the belt 12 times in a row in Career.", "Defiende el cinturón 12 veces seguidas en Carrera."}},
    {'S', {"O Especialista", "The Specialist", "El especialista"}, {"Libere 5 habilidades da mesma categoria com Pontos de Evolução.", "Unlock 5 perks of one category with Evolution Points.", "Desbloquea 5 ventajas de una categoría con puntos de evolución."}},
    {'B', {"O Aprendiz", "The Apprentice", "El aprendiz"}, {"Melhore um golpe numa luta ou num treino da Carreira.", "Upgrade a move in a Career fight or training.", "Mejora un golpe en una pelea o entrenamiento de Carrera."}},
    {'S', {"O Mestre", "The Master", "El maestro"}, {"Leve um golpe ao prestígio derrubando rivais com um golpe 5 estrelas.", "Prestige a move by dropping opponents with a 5-star move.", "Lleva un golpe al prestigio derribando rivales con uno de 5 estrellas."}},
    {'G', {"A Lenda", "The Legend", "La leyenda"}, {"Torne-se o maior de todos os tempos na Carreira.", "Become the GOAT in Career.", "Conviértete en el mejor de todos los tiempos en Carrera."}},
    {'B', {"Quebra-Cara", "Facebreaker", "Rompecaras"}, {"Vença uma luta por ground and pound.", "Finish a fight by ground and pound.", "Termina una pelea con golpes en el suelo."}},
    {'B', {"Hora de Dormir", "Sleepy Time", "Hora de dormir"}, {"Vença uma luta por estrangulamento.", "Finish a fight by choke.", "Termina una pelea por estrangulamiento."}},
    {'B', {"Dobre-se à Minha Vontade", "Bend to my Will", "Dóblate a mi voluntad"}, {"Vença uma luta por chave de articulação.", "Finish a fight by joint submission.", "Termina una pelea por llave articular."}},
    {'B', {"Fique no Chão!", "Stay Down!", "¡Quédate abajo!"}, {"Acerte 5 quedas numa mesma luta.", "Land 5 takedowns in one fight.", "Logra 5 derribos en una pelea."}},
    {'B', {"Alto Impacto", "High Impact", "Alto impacto"}, {"Nocauteie o adversário a partir do clinch.", "Knock out your opponent from the clinch.", "Noquea a tu rival desde el clinch."}},
    {'S', {"Este Sou Eu", "This is Me", "Este soy yo"}, {"Edite todas as categorias do seu Cartão de Jogador.", "Edit every category of your Player Card.", "Edita todas las categorías de tu tarjeta de jugador."}},
    {'G', {"Use com Orgulho", "Wear'em with Pride", "Llévalos con orgullo"}, {"Equipe 5 condecorações no Cartão de Jogador.", "Equip 5 accolades on your Player Card.", "Equipa 5 reconocimientos en tu tarjeta de jugador."}},
    {'S', {"Mostre a Bandeira", "Show the Flag", "Muestra la bandera"}, {"Equipe um fundo lendário no Cartão de Jogador.", "Equip a Legendary background on your Player Card.", "Equipa un fondo legendario en tu tarjeta de jugador."}},
    {'B', {"Palavras de Sabedoria", "Words of Wisdom", "Palabras sabias"}, {"Adicione uma frase ao seu Cartão de Jogador.", "Add flair text to your Player Card.", "Añade una frase a tu tarjeta de jugador."}},
    {'S', {"De Volta ao Fliperama", "Back to the Arcades", "De vuelta a los arcades"}, {"Jogue uma partida do Modo Nocaute.", "Play a KO Mode match.", "Juega una pelea del modo KO."}},
    {'G', {"Incontestável", "Undisputed", "Indiscutible"}, {"Online: seja campeão e defenda o título uma vez.", "Online: become champion and defend the title once.", "En línea: sé campeón y defiende el título una vez."}},
    {'G', {"Só Pode Haver Um", "There Can Be Only One", "Solo puede quedar uno"}, {"Online: alcance a vitória máxima nas Batalhas Relâmpago.", "Online: reach the Ultimate Victory in Blitz Battles.", "En línea: logra la victoria definitiva en Batallas Relámpago."}},
};
// clang-format on
inline constexpr int kTrophyCount = static_cast<int>(sizeof(kTrophies) / sizeof(kTrophies[0]));
static_assert(kTrophyCount == 28);

/// The PNG of a trophy from the game's trophy file; empty if it cannot be read.
inline std::vector<uint8_t> ReadTrophyIcon(const std::string& trp_path, int id) {
    std::ifstream f(trp_path, std::ios::binary);
    uint8_t head[96], entry[64];
    const auto be = [](const uint8_t* p, int n) {
        uint64_t v = 0;
        for (int i = 0; i < n; ++i) v = v << 8 | p[i];
        return v;
    };
    if (!f.read(reinterpret_cast<char*>(head), sizeof head) || be(head, 4) != 0xDCA24D00) return {};
    char want[16];
    std::snprintf(want, sizeof want, "TROP%03d.PNG", id);
    const uint64_t count = be(head + 16, 4);
    for (uint64_t i = 0; i < count && i < 256; ++i) {
        if (!f.read(reinterpret_cast<char*>(entry), sizeof entry)) return {};
        if (std::strncmp(reinterpret_cast<char*>(entry), want, 32) != 0) continue;
        const uint64_t offset = be(entry + 32, 8), size = be(entry + 40, 8);
        if (size == 0 || size > (4u << 20)) return {};
        std::vector<uint8_t> png(size);
        f.seekg(static_cast<std::streamoff>(offset));
        if (!f.read(reinterpret_cast<char*>(png.data()), static_cast<std::streamsize>(size))) return {};
        return png;
    }
    return {};
}

} // namespace ufc4
