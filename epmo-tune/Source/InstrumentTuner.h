#pragma once
// ============================================================================
// EPMO TUNE PRO — Afinación de instrumentos de cuerda dentro del mismo
// motor IA (14 dic 2026, orden de Jorge).
//
// Idea: el documento de instrumentos se inserta MANUALMENTE en el modelo
// (perfiles de guitarra, bajo, arpa y demás cuerdas con nota objetivo y
// Hz). Al tocar una cuerda, el módulo detecta la nota y la cuerda más
// cercana, dice los cents de desviación y guía la tensión RELATIVA segura
// (subir/bajar y giro orientativo en pasos pequeños; nunca una tensión
// absoluta en newtons, que depende de calibre, tiro y estado del
// instrumento y podría romper una cuerda si se sigue a ciegas).
//
// Transferencia vocal <-> cuerdas: el mismo modelo IA vocal adoptado
// (AiPitchModel.h, sin tocar sus pesos) actúa como supervisor de octava
// cuando la nota cae en su rango, y la precisión fina de cents la da un
// detector NSDF (McLeod) con plantilla armónica: lo aprendido en cuerdas
// (nota exacta, armónicos, tensión, oído) refuerza la afinación vocal y
// viceversa, sin degradar el modelo vocal.
// Sin JUCE: comprobable offline.
// ============================================================================
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "TuneEngine.h"   // trae clampd + AiPitch.h (modelo IA adoptado)

namespace epmo2 {
namespace instrumentos {

inline double midiToHz(double midi, double refA = 440.0) {
    return refA * std::pow(2.0, (midi - 69.0) / 12.0);
}
inline double hzToMidi(double hz, double refA = 440.0) {
    return 69.0 + 12.0 * std::log2(std::max(hz, 1e-9) / refA);
}
inline std::string noteName(int midi) {
    static const char* names[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    int pc = ((midi % 12) + 12) % 12;
    return std::string(names[pc]) + std::to_string(midi / 12 - 1);
}

struct StringTarget {
    std::string label;   // "6ª cuerda", "Orden 3 · grave", "Cuerda 23"
    int midi = 69;       // nota objetivo
    int course = 0;      // orden/par (0 = cuerda simple)
    double offsetCents = 0; // compensación dulce EPMO editable (0 = temperamento igual)
};

struct InstrumentProfile {
    std::string name;
    std::vector<StringTarget> strings;
    std::string note;    // aviso de uso/seguridad del perfil
    double calibrationCents = 0; // corrección medida del detector en esta familia
    double minHz() const {
        double m = 1e9; for (auto& s : strings) m = std::min(m, midiToHz(s.midi));
        return m * 0.84; // margen para cuerda floja al montar
    }
    double maxHz() const {
        double m = 0; for (auto& s : strings) m = std::max(m, midiToHz(s.midi));
        return m * 1.19;
    }
};

inline InstrumentProfile makeProfile(const std::string& name,
                                     std::vector<StringTarget> strings,
                                     const std::string& note = "") {
    InstrumentProfile p; p.name = name; p.strings = std::move(strings); p.note = note;
    return p;
}

// Arpa de pedales: 47 cuerdas, afinación abierta en Do bemol mayor
// (pedales arriba), de Dob1 a Solb7, siete cuerdas por octava.
inline InstrumentProfile harpPedal() {
    static const char* letters[7] = {"C","D","E","F","G","A","B"};
    static const int naturalPc[7] = {0,2,4,5,7,9,11};
    InstrumentProfile p; p.name = "Arpa de pedales";
    p.note = "Pedales arriba (Do bemol mayor). Afinar desde el Do central hacia fuera; movimientos de llave muy pequeños.";
    int idx = 0;
    for (int oct = 1; oct <= 7 && idx < 47; ++oct)
        for (int l = 0; l < 7 && idx < 47; ++l, ++idx) {
            int midi = (oct + 1) * 12 + naturalPc[l] - 1; // bemol
            p.strings.push_back({"Cuerda " + std::to_string(idx + 1) + " · " +
                                 letters[l] + "b" + std::to_string(oct), midi, 0});
        }
    return p;
}
// Arpa de palancas en Mi bemol mayor (34 cuerdas desde Mib2), palancas abajo.
inline InstrumentProfile harpLever() {
    static const char* letters[7] = {"E","F","G","A","B","C","D"};
    static const int midiPc[7] = {3,5,7,8,10,0,2}; // Eb F G Ab Bb C D
    InstrumentProfile p; p.name = "Arpa de palancas";
    p.note = "Palancas abajo, abierta en Mi bemol mayor. La palanca sube medio tono: afinar siempre abierta.";
    int midi = 39; // Eb2
    for (int i = 0; i < 34; ++i) {
        int l = i % 7;
        if (i > 0) { int step = (midiPc[l] - midiPc[(i - 1) % 7] + 12) % 12; midi += step == 0 ? 12 : step; }
        p.strings.push_back({"Cuerda " + std::to_string(i + 1) + " · " +
                             letters[l] + std::to_string(midi / 12 - 1), midi, 0});
    }
    return p;
}

// Documento de instrumentos insertado manualmente en el modelo.
inline std::vector<InstrumentProfile> instrumentProfiles() {
    std::vector<InstrumentProfile> v;
    v.push_back(makeProfile("Guitarra", {
        {"6ª cuerda",40,0},{"5ª cuerda",45,0},{"4ª cuerda",50,0},
        {"3ª cuerda",55,0},{"2ª cuerda",59,0},{"1ª cuerda",64,0}},
        "Afinar subiendo desde abajo: si te pasas, afloja por debajo y vuelve a subir."));
    v.push_back(makeProfile("Bajo eléctrico", {
        {"4ª cuerda",28,0},{"3ª cuerda",33,0},{"2ª cuerda",38,0},{"1ª cuerda",43,0}},
        "Fundamental muy grave: tocar al aire y dejar sonar; la ventana de análisis es larga a propósito."));
    v.push_back(makeProfile("Bajo de 5 cuerdas", {
        {"5ª cuerda",23,0},{"4ª cuerda",28,0},{"3ª cuerda",33,0},
        {"2ª cuerda",38,0},{"1ª cuerda",43,0}},
        "La 5ª (Si0) exige cuerda y tiro adecuados: nunca forzar tensión para llegar."));
    v.push_back(harpPedal());
    v.push_back(harpLever());
    v.push_back(makeProfile("Tres cubano", {
        {"Orden 3 · aguda",67,3},{"Orden 3 · grave",55,3},
        {"Orden 2 · unísono A",60,2},{"Orden 2 · unísono B",60,2},
        {"Orden 1 · aguda",64,1},{"Orden 1 · grave",52,1}},
        "Afinación en Do (Sol-Do-Mi), orden 1 tradicional en octavas; variante moderna en unísono Mi4/Mi4."));
    v.push_back(makeProfile("Cuatro puertorriqueño", {
        {"Orden 5 · octava",59,5},{"Orden 5 · grave",47,5},
        {"Orden 4 · octava",64,4},{"Orden 4 · grave",52,4},
        {"Orden 3 · unísono A",57,3},{"Orden 3 · unísono B",57,3},
        {"Orden 2 · unísono A",62,2},{"Orden 2 · unísono B",62,2},
        {"Orden 1 · unísono A",67,1},{"Orden 1 · unísono B",67,1}},
        "Cinco órdenes en cuartas Si-Mi-La-Re-Sol; Si y Mi en octavas, el resto en unísono."));
    v.push_back(makeProfile("Ukelele", {
        {"4ª cuerda",67,0},{"3ª cuerda",60,0},{"2ª cuerda",64,0},{"1ª cuerda",69,0}},
        "Afinación reentrante Sol-Do-Mi-La: la 4ª suena más aguda que la 3ª."));
    v.push_back(makeProfile("Violín", {
        {"Cuerda Sol",55,0},{"Cuerda Re",62,0},{"Cuerda La",69,0},{"Cuerda Mi",76,0}},
        "Clavijas de fricción: movimientos mínimos y presión hacia dentro; microafinadores para el ajuste fino."));
    v.push_back(makeProfile("Viola", {
        {"Cuerda Do",48,0},{"Cuerda Sol",55,0},{"Cuerda Re",62,0},{"Cuerda La",69,0}},
        "Clavijas de fricción: movimientos mínimos; microafinadores para el ajuste fino."));
    v.push_back(makeProfile("Violonchelo", {
        {"Cuerda Do",36,0},{"Cuerda Sol",43,0},{"Cuerda Re",50,0},{"Cuerda La",57,0}},
        "Clavijas de fricción: movimientos mínimos; microafinadores para el ajuste fino."));
    v.push_back(makeProfile("Contrabajo", {
        {"Cuerda Mi",28,0},{"Cuerda La",33,0},{"Cuerda Re",38,0},{"Cuerda Sol",43,0}},
        "Notas sonantes Mi-La-Re-Sol; ventana larga por la fundamental grave."));
    v.push_back(makeProfile("Mandolina", {
        {"Orden Sol · A",55,4},{"Orden Sol · B",55,4},
        {"Orden Re · A",62,3},{"Orden Re · B",62,3},
        {"Orden La · A",69,2},{"Orden La · B",69,2},
        {"Orden Mi · A",76,1},{"Orden Mi · B",76,1}},
        "Cuatro órdenes en unísono: afinar cada cuerda por separado, tapando su pareja."));
    v.push_back(makeProfile("Banjo", {
        {"5ª cuerda",67,0},{"4ª cuerda",50,0},{"3ª cuerda",55,0},
        {"2ª cuerda",59,0},{"1ª cuerda",62,0}},
        "Afinación abierta en Sol; la 5ª es corta y reentrante."));
    // ---- Instrumentos que suelen aparecer tocando en YouTube ----
    // Identificados por conocimiento público de tutoriales/interpretación
    // (guitarra, piano, ukelele, violín, bajo, kalimba y familia latina);
    // entrenamiento con tonos sintéticos propios, nunca audio con copyright.
    v.push_back(makeProfile("Guitarra de 7 cuerdas", {
        {"7ª cuerda",35,0},{"6ª cuerda",40,0},{"5ª cuerda",45,0},
        {"4ª cuerda",50,0},{"3ª cuerda",55,0},{"2ª cuerda",59,0},{"1ª cuerda",64,0}},
        "Séptima en Si1 estándar; variante choro en Do2 con transposición -1 en esa cuerda."));
    v.push_back(makeProfile("Guitarra de 12 cuerdas", {
        {"Orden 6 · octava",52,6},{"Orden 6 · principal",40,6},
        {"Orden 5 · octava",57,5},{"Orden 5 · principal",45,5},
        {"Orden 4 · octava",62,4},{"Orden 4 · principal",50,4},
        {"Orden 3 · octava",67,3},{"Orden 3 · principal",55,3},
        {"Orden 2 · unísono A",59,2},{"Orden 2 · unísono B",59,2},
        {"Orden 1 · unísono A",64,1},{"Orden 1 · unísono B",64,1}},
        "Órdenes graves en octava, agudos en unísono: afinar cada cuerda tapando su pareja."));
    v.push_back(makeProfile("Bajo de 6 cuerdas", {
        {"6ª cuerda",23,0},{"5ª cuerda",28,0},{"4ª cuerda",33,0},
        {"3ª cuerda",38,0},{"2ª cuerda",43,0},{"1ª cuerda",48,0}},
        "Si0 a Do3 en cuartas; ventana larga y toque suave para no falsear el ataque."));
    v.push_back(makeProfile("Ukelele barítono", {
        {"4ª cuerda",50,0},{"3ª cuerda",55,0},{"2ª cuerda",59,0},{"1ª cuerda",64,0}},
        "Re-Sol-Si-Mi, como las cuatro cuerdas agudas de la guitarra."));
    v.push_back(makeProfile("Guitalele", {
        {"6ª cuerda",45,0},{"5ª cuerda",50,0},{"4ª cuerda",55,0},
        {"3ª cuerda",60,0},{"2ª cuerda",64,0},{"1ª cuerda",69,0}},
        "La-Re-Sol-Do-Mi-La: formas de guitarra una cuarta más agudas."));
    v.push_back(makeProfile("Requinto romántico", {
        {"6ª cuerda",45,0},{"5ª cuerda",50,0},{"4ª cuerda",55,0},
        {"3ª cuerda",60,0},{"2ª cuerda",64,0},{"1ª cuerda",69,0}},
        "Una cuarta justa sobre la guitarra, como cejilla en el traste 5."));
    v.push_back(makeProfile("Vihuela mexicana", {
        {"5ª cuerda",57,0},{"4ª cuerda",62,0},{"3ª cuerda",67,0},
        {"2ª cuerda",59,0},{"1ª cuerda",64,0}},
        "La-Re-Sol-Si-Mi reentrante: la 3ª (Sol4) es la más aguda."));
    v.push_back(makeProfile("Guitarrón mexicano", {
        {"6ª cuerda",33,0},{"5ª cuerda",38,0},{"4ª cuerda",43,0},
        {"3ª cuerda",48,0},{"2ª cuerda",52,0},{"1ª cuerda",45,0}},
        "La1-Re2-Sol2-Do3-Mi3-La2 reentrante; se jala por octavas en mariachi."));
    v.push_back(makeProfile("Charango", {
        {"Orden 5 · A",67,5},{"Orden 5 · B",67,5},
        {"Orden 4 · A",72,4},{"Orden 4 · B",72,4},
        {"Orden 3 · aguda",76,3},{"Orden 3 · grave",64,3},
        {"Orden 2 · A",69,2},{"Orden 2 · B",69,2},
        {"Orden 1 · A",76,1},{"Orden 1 · B",76,1}},
        "Sol-Do-Mi-La-Mi; solo el orden central va en octava (Mi4/Mi5)."));
    v.push_back(makeProfile("Cuatro venezolano", {
        {"4ª cuerda",57,0},{"3ª cuerda",62,0},{"2ª cuerda",66,0},{"1ª cuerda",59,0}},
        "La-Re-Fa#-Si reentrante: la 1ª (Si3) suena más grave que la 2ª."));
    v.push_back(makeProfile("Cavaquinho", {
        {"4ª cuerda",62,0},{"3ª cuerda",67,0},{"2ª cuerda",71,0},{"1ª cuerda",74,0}},
        "Re-Sol-Si-Re, la afinación de samba y choro."));
    {   // Kalimba 17 láminas en Do mayor, orden físico izquierda->derecha.
        InstrumentProfile p; p.name = "Kalimba de 17 láminas";
        p.note = "Do mayor C4-E6; lámina central más grave. Subir: golpear la punta hacia el puente (acortar); bajar: golpear detrás (alargar). Toques ligeros, reescuchar.";
        const int midis[17] = {86,83,79,76,72,69,65,62,60,64,67,71,74,77,81,84,88};
        for (int i = 0; i < 17; ++i)
            p.strings.push_back({"Lámina " + std::to_string(i + 1) + " · " + noteName(midis[i]), midis[i], 0});
        v.push_back(p);
    }
    {   // Piano: referencia cromática de 88 teclas. No es invitación a
        // afinarlo en casa: ~230 cuerdas y tensión enorme; técnico.
        InstrumentProfile p; p.name = "Piano (referencia)";
        p.calibrationCents = -8.0; // inarmonicidad sesga el NSDF agudo (medido)
        p.note = "Referencia cromática La0-Do8 para comprobar notas y oído. Afinar un piano exige técnico, llave y formación: no hacerlo en casa.";
        for (int m = 21; m <= 108; ++m)
            p.strings.push_back({"Tecla " + noteName(m), m, 0});
        v.push_back(p);
    }
    {   // Cromático general: flauta, saxo, trompeta, sintetizador, voz.
        InstrumentProfile p; p.name = "Cromático general";
        p.note = "Cualquier instrumento que sostenga un tono: viento, sintetizador o voz. Seleccionar la nota objetivo.";
        for (int m = 36; m <= 96; ++m)
            p.strings.push_back({"Nota " + noteName(m), m, 0});
        v.push_back(p);
    }
    return v;
}

// Reglas de decisión aprendidas de tutoriales públicos de afinación por
// instrumento (español, inglés y portugués; conocimiento convertido en
// reglas propias, sin descargar audio con copyright).
inline std::vector<std::string> tuningTutorialRules() {
    return {
        "Una cuerda cada vez, al aire, fuerza normal: el ataque fuerte nace agudo y engaña.",
        "Afinar siempre subiendo: si te pasas, baja por debajo y vuelve a subir; dura más.",
        "Primero el nombre de nota correcto, después los cents; ojo con la octava de más.",
        "Seguir la cuerda hasta su clavija antes de girar: girar la vecina rompe cuerdas.",
        "Segunda vuelta completa: al tensar unas, el mástil mueve las demás.",
        "Cuerdas nuevas: estirar suave y reafinar varias veces los primeros días.",
        "Guitarra de oído: traste 5 a la siguiente, excepto Sol->Si en traste 4; armónicos 5/7 y batidos a cero.",
        "Violín/viola/chelo: primero el La de referencia, luego quintas; microafinadores para el fino, clavija empujando hacia dentro.",
        "Bajo grave: micrófono cerca, toque suave y esperar a que el ataque se asiente antes de leer.",
        "Ukelele/charango/cuatro reentrantes: la cuerda de arriba no es la más grave; fiarse del nombre, no de la posición.",
        "Órdenes dobles: tapar la pareja y afinar cada cuerda por separado.",
        "Kalimba: toque ligero mueve unos 5 cents; acortar sube, alargar baja; desde el centro hacia fuera.",
        "Piano: comprobar con referencia sí, afinarlo en casa no; técnico especializado.",
        "Misma referencia para todo el grupo (440 o la del piano/ensamble) antes de empezar.",
        "Comprobación final con acorde o quintas: si el acorde suena áspero con cuerdas en verde, revisar octavación/ajuste del instrumento."
    };
}

// ---- Viento y sinfónicos (conocimiento público de tutoriales, foros y
// manuales en varios idiomas; perfiles en nota REAL/sonante, etiqueta
// con la nota ESCRITA según transposición) ----
inline InstrumentProfile chromaticProfile(const std::string& name, int loMidi, int hiMidi,
                                          int writtenOffset, const std::string& note) {
    InstrumentProfile p; p.name = name; p.note = note;
    for (int m = loMidi; m <= hiMidi; ++m) {
        std::string label = "Real " + noteName(m);
        if (writtenOffset != 0) label += " · escrita " + noteName(m + writtenOffset);
        p.strings.push_back({label, m, 0});
    }
    return p;
}
inline std::vector<InstrumentProfile> windSymphonicProfiles() {
    std::vector<InstrumentProfile> v;
    v.push_back(chromaticProfile("Flauta travesera", 60, 96, 0,
        "En Do. Cabeza fuera baja, dentro sube; registro agudo tiende agudo, piano tiende grave: corregir con aire/embocadura."));
    v.push_back(chromaticProfile("Flautín (piccolo)", 72, 108, -12,
        "Suena una octava sobre lo escrito. Muy sensible: toques mínimos de cabeza."));
    v.push_back(chromaticProfile("Oboe", 58, 93, 0,
        "En Do y referencia orquestal del La (440/442/443 según orquesta). Manda la caña: raspado, remojo y encaje; calentar antes de dar el La."));
    v.push_back(chromaticProfile("Corno inglés", 52, 84, 7,
        "En Fa: suena una quinta justa bajo lo escrito. Caña y tudel como el oboe."));
    v.push_back(chromaticProfile("Clarinete en Sib", 50, 89, 2,
        "Suena una segunda mayor bajo lo escrito. Barrilete fuera baja; registro grave y garganta tienden a desviarse: oír por registros."));
    v.push_back(chromaticProfile("Clarinete bajo", 34, 70, 14,
        "Suena una novena mayor bajo lo escrito. Ventana larga en graves."));
    v.push_back(chromaticProfile("Fagot", 34, 76, 0,
        "En Do. Tudel más largo baja; la caña manda como en el oboe."));
    v.push_back(chromaticProfile("Saxofón soprano", 56, 88, 2,
        "En Sib. Boquilla fuera baja, dentro sube; no morder: la embocadura falsea cents."));
    v.push_back(chromaticProfile("Saxofón alto", 49, 81, 9,
        "En Mib: suena una sexta mayor bajo lo escrito. Para afinar con la banda, Fa# escrito = La real."));
    v.push_back(chromaticProfile("Saxofón tenor", 44, 76, 14,
        "En Sib: suena una novena mayor bajo lo escrito."));
    v.push_back(chromaticProfile("Saxofón barítono", 37, 69, 21,
        "En Mib: suena octava y sexta mayor bajo lo escrito."));
    v.push_back(chromaticProfile("Trompeta en Sib", 54, 86, 2,
        "Bomba general fuera baja. Calentar el metal antes de juzgar; válvulas 1-3 tienden agudas: usar bomba de tercera."));
    v.push_back(chromaticProfile("Trompa en Fa", 41, 77, 7,
        "Suena una quinta justa bajo lo escrito. Mano en la campana baja y oscurece: posición constante al afinar."));
    v.push_back(chromaticProfile("Trombón", 40, 77, 0,
        "En Do. Vara fuera baja; posiciones son referencias, el oído manda en cada nota."));
    v.push_back(chromaticProfile("Bombardino", 46, 77, 0,
        "En Do en clave de fa. Bomba general fuera baja; registro medio-agudo tiende agudo."));
    v.push_back(chromaticProfile("Tuba", 22, 58, 0,
        "En Do (hay en Sib/Mib/Fa: verificar el instrumento). Fundamental gravísima: ventana larga, toque asentado."));
    v.push_back(chromaticProfile("Timbales", 38, 57, 0,
        "Afinación por pedal con medidor de referencia; comprobar en la nota real del pasaje y reajustar con la temperatura de la sala."));
    v.push_back(chromaticProfile("Marimba", 36, 96, 0,
        "Láminas de afinación fija de fábrica: referencia de conjunto, no se afina en casa."));
    v.push_back(chromaticProfile("Vibráfono", 53, 89, 0,
        "Láminas fijas; motor apagado para leer la nota sin vibrato."));
    v.push_back(chromaticProfile("Glockenspiel", 72, 108, -24,
        "Suena dos octavas sobre lo escrito; láminas fijas, referencia aguda."));
    v.push_back(chromaticProfile("Celesta", 60, 108, -12,
        "Suena una octava sobre lo escrito; si hay celesta o piano, la orquesta toma el La de ahí."));
    return v;
}

// ---- Solfeo, temperamentos y práctica orquestal ----
// Desviación de la entonación justa frente al temperamento igual, por
// intervalo desde la fundamental del acorde (cents que debe moverse la
// nota para batido cero). Práctica orquestal/coral real: el afinador
// marca temperado; el oído del conjunto busca justo en acordes.
inline double justIntonationOffsetCents(int semitonesFromRoot) {
    switch (((semitonesFromRoot % 12) + 12) % 12) {
        case 0: return 0.0;      // unísono/octava
        case 3: return 15.6;     // tercera menor justa 6/5: más aguda
        case 4: return -13.7;    // tercera mayor justa 5/4: más grave
        case 5: return -2.0;     // cuarta justa 4/3
        case 7: return 2.0;      // quinta justa 3/2
        case 8: return 13.7;     // sexta menor justa 8/5
        case 9: return -15.6;    // sexta mayor justa 5/3
        case 10: return -31.2;   // séptima armónica 7/4 (contexto de dominante)
        default: return 0.0;     // segundas/tritono/séptima mayor: manda contexto
    }
}
// Temperatura y viento: f crece con sqrt(T absoluta); ~+3 cents/°C a 20 °C.
inline double temperatureCents(double deltaCelsius, double baseCelsius = 20.0) {
    double t0 = baseCelsius + 273.15;
    return 1200.0 * std::log2(std::sqrt((t0 + deltaCelsius) / t0));
}
// Solfeo móvil (Do móvil): grado -> nombre y cents temperados desde Do.
inline std::vector<std::pair<std::string, int>> solfegeDegrees() {
    return {{"Do",0},{"Re",200},{"Mi",400},{"Fa",500},
            {"Sol",700},{"La",900},{"Si",1100},{"Do'",1200}};
}
inline std::vector<std::string> orchestralTuningRules() {
    return {
        "El oboe da el La a señal del concertino; primero vientos, después cuerdas por quintas puras desde su La.",
        "Si hay piano, órgano o celesta, el La sale de ahí: es el que no puede adaptarse.",
        "Referencia según orquesta: 440 en muchas americanas, 442-443 en europeas; fijarla antes de juzgar ninguna nota.",
        "Calentar el viento antes de afinar: cada grado de más sube unos 3 cents; reajustar tras el descanso.",
        "Transpositores: pensar en nota real para el conjunto y escrita para el atril (Sib +2, Mib +9, Fa +7 semitonos escritos).",
        "En acorde, entonación justa: tercera mayor -14 cents, menor +16, quinta +2 frente al temperado; el afinador es punto de partida, no veredicto.",
        "Solfeo y oído interno: cantar el grado antes de tocarlo; la nota se coloca desde dentro, no persiguiendo la aguja.",
        "Unísonos de sección: tolerancia fina, batidos a cero; escuchar al principal de sección, no solo al afinador.",
        "Dinámica mueve la altura: flauta tiende grave en piano y aguda en forte; oboe al revés en diminuendo. Afinar en dinámica de concierto.",
        "Cuerdas sin trastes colocan cada nota: dedo un pelo grave/agudo según función en el acorde, no siempre temperado."
    };
}

struct TunerResult {
    bool valid = false;
    double hz = 0, midi = -1, confidence = 0;
    int stringIndex = -1;          // cuerda más cercana en el perfil
    double cents = 0;              // desviación frente a esa cuerda (+ aguda)
    double targetHz = 0;
    bool ambiguous = false;        // otra cuerda casi igual de cercana
    bool aiAgrees = false;         // el modelo IA vocal confirma la octava
    double aiMidi = -1, aiConfidence = 0;
    // Guía de tensión relativa segura
    double tensionChangePct = 0;   // % orientativo para llegar a la nota
    std::string guidance;          // instrucción en español
};

// Guía segura: dirección + pasos pequeños. La tensión relativa sale de
// f ∝ sqrt(T): T_objetivo/T_actual = (f_objetivo/f_actual)^2.
inline void fillGuidance(TunerResult& r) {
    double ratio = r.targetHz / std::max(r.hz, 1e-9);
    r.tensionChangePct = (ratio * ratio - 1.0) * 100.0;
    double a = std::abs(r.cents);
    if (a <= 3)       r.guidance = "Afinada. No tocar.";
    else if (a <= 5)  r.guidance = r.cents < 0 ? "Casi: tensar un pelo (microajuste)."
                                               : "Casi: aflojar un pelo y volver subiendo.";
    else if (a <= 15) r.guidance = r.cents < 0 ? "Tensar muy poco: 1/32 a 1/16 de vuelta, tocar y reescuchar."
                                               : "Aflojar 1/16 de vuelta y volver subiendo hasta la nota.";
    else if (a <= 40) r.guidance = r.cents < 0 ? "Tensar en pasos de 1/16 de vuelta, reescuchando entre paso y paso."
                                               : "Aflojar 1/8 de vuelta y subir despacio hasta la nota.";
    else if (a <= 100) r.guidance = r.cents < 0 ? "Está baja: tensar en pasos de 1/8 de vuelta, nunca de una vez."
                                                : "Está alta: aflojar por debajo de la nota y volver subiendo.";
    else r.guidance = "Lejos de la cuerda objetivo: verificar que es la cuerda correcta y acercarse en pasos pequeños; nunca forzar tensión.";
    if (r.ambiguous) r.guidance += " Ojo: otra cuerda está casi igual de cerca; confirma cuál tocaste.";
}

// Detector NSDF (McLeod Pitch Method) con plantilla armónica y
// supervisor IA vocal. x: ventana mono; n debería cubrir >= 3 periodos
// de la nota más grave del perfil (el streaming lo garantiza).
inline TunerResult analyzeString(const float* x, int n, double sr,
                                 const InstrumentProfile& profile,
                                 double refA = 440.0, int selectedString = -1) {
    TunerResult r;
    if (n < 512 || sr <= 0) return r;
    double rms = 0; for (int i = 0; i < n; ++i) rms += (double)x[i] * x[i];
    rms = std::sqrt(rms / n);
    if (rms < 1e-5) return r; // silencio exacto: sin nota, sin inventar

    double fMin = profile.minHz(), fMax = std::min(profile.maxHz(), sr * 0.45);
    int lagMin = std::max(2, (int)std::floor(sr / fMax));
    int lagMax = std::min(n / 2, (int)std::ceil(sr / fMin));
    if (lagMax <= lagMin + 2) return r;

    // Autocorrelación por FFT propia (rápida incluso en el arpa, cuyo
    // rango de lags es enorme) + normalización NSDF por energía.
    int fftN = 1; while (fftN < 2 * n) fftN <<= 1;
    std::vector<double> re((size_t)fftN, 0.0), im((size_t)fftN, 0.0);
    double mean = 0; for (int i = 0; i < n; ++i) mean += x[i]; mean /= n;
    for (int i = 0; i < n; ++i) re[(size_t)i] = x[i] - mean;
    auto fft = [&](bool inverse) {
        for (int i = 1, j = 0; i < fftN; ++i) {
            int bit = fftN >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) { std::swap(re[(size_t)i], re[(size_t)j]); std::swap(im[(size_t)i], im[(size_t)j]); }
        }
        for (int len = 2; len <= fftN; len <<= 1) {
            double ang = (inverse ? 2 : -2) * M_PI / len;
            double wr0 = std::cos(ang), wi0 = std::sin(ang);
            for (int i = 0; i < fftN; i += len) {
                double wr = 1, wi = 0;
                for (int k = 0; k < len / 2; ++k) {
                    int a = i + k, b = i + k + len / 2;
                    double tr = re[(size_t)b] * wr - im[(size_t)b] * wi;
                    double ti = re[(size_t)b] * wi + im[(size_t)b] * wr;
                    re[(size_t)b] = re[(size_t)a] - tr; im[(size_t)b] = im[(size_t)a] - ti;
                    re[(size_t)a] += tr; im[(size_t)a] += ti;
                    double nwr = wr * wr0 - wi * wi0; wi = wr * wi0 + wi * wr0; wr = nwr;
                }
            }
        }
        if (inverse) for (int i = 0; i < fftN; ++i) { re[(size_t)i] /= fftN; im[(size_t)i] /= fftN; }
    };
    fft(false);
    for (int i = 0; i < fftN; ++i) {
        re[(size_t)i] = re[(size_t)i] * re[(size_t)i] + im[(size_t)i] * im[(size_t)i];
        im[(size_t)i] = 0;
    }
    fft(true); // re[lag] = autocorrelación
    std::vector<double> energyPrefix((size_t)n + 1, 0.0);
    for (int i = 0; i < n; ++i)
        energyPrefix[(size_t)i + 1] = energyPrefix[(size_t)i] + (x[i] - mean) * (x[i] - mean);
    std::vector<double> nsdf((size_t)lagMax + 2, 0.0);
    for (int lag = lagMin; lag <= lagMax; ++lag) {
        double e1 = energyPrefix[(size_t)(n - lag)];
        double e2 = energyPrefix[(size_t)n] - energyPrefix[(size_t)lag];
        nsdf[(size_t)lag] = (e1 + e2) > 0 ? 2.0 * re[(size_t)lag] / (e1 + e2) : 0.0;
    }
    // Picos locales; se elige el primero que alcance el 90 % del máximo
    // (regla MPM: evita saltar a la octava grave sin motivo).
    double best = -1; int bestLag = -1;
    for (int lag = lagMin + 1; lag < lagMax; ++lag)
        if (nsdf[(size_t)lag] > nsdf[(size_t)lag - 1] && nsdf[(size_t)lag] >= nsdf[(size_t)lag + 1]
            && nsdf[(size_t)lag] > best) { best = nsdf[(size_t)lag]; bestLag = lag; }
    if (bestLag < 0 || best < 0.55) return r;
    int chosen = bestLag;
    for (int lag = lagMin + 1; lag < lagMax; ++lag)
        if (nsdf[(size_t)lag] > nsdf[(size_t)lag - 1] && nsdf[(size_t)lag] >= nsdf[(size_t)lag + 1]
            && nsdf[(size_t)lag] >= 0.90 * best) { chosen = lag; break; }

    // Plantilla armónica (transferencia cuerdas<->voz): si el candidato
    // es la octava aguda de una fundamental débil, el lag doble también
    // correlaciona alto; se prefiere la fundamental si su pico es
    // comparable y el perfil tiene cuerda cerca de esa octava grave.
    auto nearString = [&](double midi) {
        double d = 1e9;
        for (auto& s : profile.strings) d = std::min(d, std::abs(midi - s.midi));
        return d;
    };
    double midiChosen = hzToMidi(sr / chosen, refA);
    if (chosen * 2 <= lagMax && nsdf[(size_t)chosen * 2] >= 0.92 * nsdf[(size_t)chosen]
        && nearString(midiChosen - 12) < nearString(midiChosen) - 0.5)
        chosen *= 2;

    // Interpolación parabólica del pico: precisión fina de cents.
    double y0 = nsdf[(size_t)chosen - 1], y1 = nsdf[(size_t)chosen], y2 = nsdf[(size_t)chosen + 1];
    double denom = (y0 - 2 * y1 + y2);
    double shift = denom != 0 ? 0.5 * (y0 - y2) / denom : 0.0;
    shift = clampd(shift, -1.0, 1.0);
    r.hz = sr / (chosen + shift);
    r.midi = hzToMidi(r.hz, refA) + profile.calibrationCents / 100.0;
    r.hz = midiToHz(r.midi, refA);
    r.confidence = clampd(y1, 0.0, 1.0);
    r.valid = true;

    // Supervisor IA vocal (mismo modelo adoptado, pesos intactos):
    // diezma el centro de la ventana a 1024 muestras a sr/2.
    if (r.midi >= 34 && r.midi <= 86 && n >= 2048) {
        std::array<float, 1024> dec{};
        int start = (n - 2048) / 2;
        for (int i = 0; i < 1024; ++i)
            dec[(size_t)i] = 0.5f * (x[start + 2 * i] + x[start + 2 * i + 1]);
        auto ai = epmo2::aiPitchInfer(dec.data(), sr / 2.0); // TuneEngine lo incluye dentro de epmo2
        if (ai.valid && ai.voicing > 0.5) {
            r.aiMidi = ai.midi; r.aiConfidence = ai.confidence;
            r.aiAgrees = std::abs(ai.midi - r.midi) < 1.0;
        }
    }

    // Cuerda más cercana (o la seleccionada por el músico).
    if (selectedString >= 0 && selectedString < (int)profile.strings.size()) {
        r.stringIndex = selectedString;
    } else {
        double d1 = 1e9, d2 = 1e9; int i1 = -1;
        for (int i = 0; i < (int)profile.strings.size(); ++i) {
            double d = std::abs(r.midi - profile.strings[(size_t)i].midi);
            if (d < d1) { d2 = d1; d1 = d; i1 = i; }
            else if (d < d2) d2 = d;
        }
        r.stringIndex = i1;
        r.ambiguous = (d2 - d1) * 100.0 < 15.0;
    }
    int targetMidi = profile.strings[(size_t)r.stringIndex].midi;
    double offset = profile.strings[(size_t)r.stringIndex].offsetCents;
    r.targetHz = midiToHz(targetMidi, refA) * std::pow(2.0, offset / 1200.0);
    r.cents = (r.midi - targetMidi) * 100.0 - offset;
    fillGuidance(r);
    return r;
}

// Streaming: anillo + análisis cada hop de 128 muestras (2,667 ms a
// 48 kHz, misma cadencia de predicción del motor vocal). La ventana se
// adapta a la cuerda más grave: latencia de detección honesta =
// ventana/sr, declarada, no escondida.
class InstrumentTunerStream {
public:
    void prepare(double sampleRate, const InstrumentProfile& profile) {
        sr = sampleRate;
        double need = 3.0 * sr / profile.minHz();
        window = 2048;
        while (window < need && window < 16384) window <<= 1;
        ring.assign((size_t)window, 0.0f);
        pos = 0; filled = 0; hopCounter = 0;
    }
    int windowSamples() const { return window; }
    double detectionLatencyMs() const { return 1000.0 * window / sr; }
    // Devuelve true cuando hay análisis nuevo (cada 128 muestras).
    bool push(const float* x, int n, const InstrumentProfile& profile,
              double refA, int selectedString, TunerResult& out) {
        bool fresh = false;
        for (int i = 0; i < n; ++i) {
            ring[(size_t)pos] = x[i];
            pos = (pos + 1) % window;
            filled = std::min(filled + 1, window);
            if (++hopCounter >= 128 && filled >= window) {
                hopCounter = 0;
                std::vector<float> buf((size_t)window);
                for (int k = 0; k < window; ++k) buf[(size_t)k] = ring[(size_t)((pos + k) % window)];
                out = analyzeString(buf.data(), window, sr, profile, refA, selectedString);
                fresh = true;
            }
        }
        return fresh;
    }
private:
    double sr = 48000; int window = 4096, pos = 0, filled = 0, hopCounter = 0;
    std::vector<float> ring;
};

// ---- Decisiones aprendidas de afinadores conocidos (specs públicas,
// sin copiar código, interfaces ni marcas) convertidas a EPMO ----
// Estroboscópicos de referencia declaran ±0,02–0,1 cents y lectura por
// deriva del patrón; pedales cromáticos ±0,5–1 cent; polifónicos dan
// chequeo rápido de todas las cuerdas (~±1 cent) y luego ajuste fino
// cuerda a cuerda; referencia típica 435–445 Hz (la nuestra 430–450,
// con 432–444 del motor vocal); drop/capo por semitonos; compensaciones
// dulces por instrumento. EPMO lo traduce a decisiones propias medidas:
// no reclamamos la precisión de catálogo ajena, reclamamos la medida.
enum class TunerDisplay { Aguja, EstroboEPMO, Cromatico, PorCuerda, Polifonico };
// Deriva estrobo EPMO: velocidad y dirección proporcionales a cents;
// patrón quieto = afinada. Escala fina ±5 cents, gruesa ±50.
inline double strobeDrift(double cents) { return clampd(cents / 5.0, -1.0, 1.0); }
inline bool inTuneFine(double cents) { return std::abs(cents) <= 3.0; }

// Drop/capo: transponer todo el perfil por semitonos (-6..+7).
inline InstrumentProfile transposeProfile(InstrumentProfile p, int semitones) {
    semitones = (int)clampd(semitones, -6, 7);
    for (auto& s : p.strings) s.midi += semitones;
    if (semitones != 0) p.name += semitones < 0 ? " (drop)" : " (capo)";
    return p;
}
// Compensación dulce EPMO para guitarra (valores propios, editables,
// apagada por defecto en el perfil): suaviza la tercera mayor de la
// cuerda Si y el tirón de dedos en cuerdas graves al pisar.
inline InstrumentProfile guitarSweetEPMO() {
    auto p = instrumentProfiles()[0];
    const double off[6] = {-1.0, -1.0, 0.0, 0.0, -2.0, -1.0}; // 6ª..1ª
    for (int i = 0; i < 6; ++i) p.strings[(size_t)i].offsetCents = off[i];
    p.name = "Guitarra · dulce EPMO";
    return p;
}

// Chequeo polifónico orientativo: rasgueo -> cents aproximados por
// cuerda buscando el pico espectral cerca de cada objetivo (±80 cents).
// Decisión de ingeniero: sirve para ver qué cuerda está fuera; el ajuste
// fino se hace cuerda a cuerda con analyzeString.
struct PolyString { int stringIndex = -1; double cents = 0; bool present = false; };
inline std::vector<PolyString> polyCheck(const float* x, int n, double sr,
                                         const InstrumentProfile& profile,
                                         double refA = 440.0) {
    std::vector<PolyString> out;
    if (n < 2048) return out;
    int fftN = 1; while (fftN < n) fftN <<= 1;
    std::vector<double> re((size_t)fftN, 0.0), im((size_t)fftN, 0.0);
    for (int i = 0; i < n; ++i) {
        double w = 0.5 - 0.5 * std::cos(2 * M_PI * i / (n - 1));
        re[(size_t)i] = x[i] * w;
    }
    for (int i = 1, j = 0; i < fftN; ++i) {
        int bit = fftN >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit;
        if (i < j) { std::swap(re[(size_t)i], re[(size_t)j]); std::swap(im[(size_t)i], im[(size_t)j]); }
    }
    for (int len = 2; len <= fftN; len <<= 1) {
        double ang = -2 * M_PI / len, wr0 = std::cos(ang), wi0 = std::sin(ang);
        for (int i = 0; i < fftN; i += len) {
            double wr = 1, wi = 0;
            for (int k = 0; k < len / 2; ++k) {
                int a = i + k, b = i + k + len / 2;
                double tr = re[(size_t)b] * wr - im[(size_t)b] * wi;
                double ti = re[(size_t)b] * wi + im[(size_t)b] * wr;
                re[(size_t)b] = re[(size_t)a] - tr; im[(size_t)b] = im[(size_t)a] - ti;
                re[(size_t)a] += tr; im[(size_t)a] += ti;
                double nwr = wr * wr0 - wi * wi0; wi = wr * wi0 + wi * wr0; wr = nwr;
            }
        }
    }
    auto mag = [&](int k) {
        k = std::max(0, std::min(fftN / 2 - 1, k));
        return std::sqrt(re[(size_t)k] * re[(size_t)k] + im[(size_t)k] * im[(size_t)k]);
    };
    double globalMax = 0;
    for (int k = 1; k < fftN / 2; ++k) globalMax = std::max(globalMax, mag(k));
    for (int si = 0; si < (int)profile.strings.size(); ++si) {
        PolyString ps; ps.stringIndex = si;
        double f0 = midiToHz(profile.strings[(size_t)si].midi, refA)
                  * std::pow(2.0, profile.strings[(size_t)si].offsetCents / 1200.0);
        int kLo = std::max(1, (int)std::floor(f0 * std::pow(2.0, -80.0 / 1200.0) / sr * fftN));
        int kHi = std::min(fftN / 2 - 2, (int)std::ceil(f0 * std::pow(2.0, 80.0 / 1200.0) / sr * fftN));
        int kBest = -1; double mBest = 0;
        for (int k = kLo; k <= kHi; ++k) if (mag(k) > mBest) { mBest = mag(k); kBest = k; }
        if (kBest > 0 && mBest > 0.04 * globalMax) {
            double y0 = std::log(mag(kBest - 1) + 1e-12), y1 = std::log(mBest + 1e-12),
                   y2 = std::log(mag(kBest + 1) + 1e-12);
            double denom = y0 - 2 * y1 + y2;
            double shift = denom != 0 ? clampd(0.5 * (y0 - y2) / denom, -1.0, 1.0) : 0.0;
            double f = (kBest + shift) * sr / fftN;
            ps.cents = 1200.0 * std::log2(f / f0);
            ps.present = true;
        }
        out.push_back(ps);
    }
    return out;
}

// ---- Modo oído: referencia audible + ejercicios de precisión ----
// Tono de referencia con armónicos suaves y fundidos (sin chasquido).
inline std::vector<float> renderReference(double hz, double sr, double seconds,
                                          double centsOffset = 0.0) {
    double f = hz * std::pow(2.0, centsOffset / 1200.0);
    int n = (int)std::round(sr * seconds);
    std::vector<float> out((size_t)std::max(n, 0), 0.0f);
    int fade = (int)(sr * 0.02);
    for (int i = 0; i < n; ++i) {
        double ph = 2 * M_PI * f * i / sr;
        double v = 0.55 * std::sin(ph) + 0.22 * std::sin(2 * ph) + 0.09 * std::sin(3 * ph);
        double g = 1.0;
        if (i < fade) g = (double)i / fade;
        if (i > n - fade) g = std::min(g, (double)(n - i) / fade);
        out[(size_t)i] = (float)(v * g * 0.7);
    }
    return out;
}

// Entrenador de oído adaptativo: discriminación de cents e intervalos.
// La escalera baja el umbral cuando acierta y lo sube cuando falla.
struct EarExercise {
    int targetMidi = 69;
    double detuneCents = 25;   // el segundo tono va desafinado esto
    bool secondHigher = true;  // respuesta correcta: ¿sube o baja?
};
class EarTrainer {
public:
    double thresholdCents = 40;  // umbral actual de discriminación
    int score = 0, total = 0;
    EarExercise next(uint32_t seed) {
        // LCG determinista: ejercicios reproducibles en pruebas.
        state = state * 1664525u + 1013904223u + seed;
        EarExercise e;
        e.targetMidi = 45 + (int)((state >> 8) % 25);        // A2..A4
        e.secondHigher = ((state >> 16) & 1) != 0;
        e.detuneCents = thresholdCents;
        current = e; return e;
    }
    bool answer(bool saidHigher) {
        bool ok = (saidHigher == current.secondHigher);
        ++total; if (ok) ++score;
        thresholdCents = ok ? std::max(3.0, thresholdCents * 0.8)
                            : std::min(100.0, thresholdCents * 1.4);
        return ok;
    }
private:
    uint32_t state = 22222; EarExercise current;
};

// ---- Corpus afinación/solfeo (14 dic 2026): temperamentos, batidos y
// calibraciones físicas convertidas en decisiones EPMO ----
// Conocimiento público de tutoriales/manuales es/en/pt; sin audio con
// copyright. Ver CORPUS-AFINACION-SOLFEO.md para fuentes por tema.
enum class Temperament { Igual, Justo5, Pitagorico, MesotonicoCuartoComa };
// Desviación en cents frente al temperamento igual, por clase de altura
// desde Do (0..11). Justo5: razones 5-límite; Pitagórico: cadena de
// quintas puras 3/2 (coma pitagórica 23,46 cents en el cierre);
// Mesotónico 1/4 de coma: terceras mayores puras, quintas 696,58 cents.
inline double temperamentOffsetCents(Temperament t, int pitchClassFromC) {
    int pc = ((pitchClassFromC % 12) + 12) % 12;
    static const double justo5[12] = {0, 11.73, 3.91, 15.64, -13.69, -1.96,
                                      -9.78, 1.96, 13.69, -15.64, 17.60, -11.73};
    static const double pitag[12] = {0, 13.69, 3.91, -5.87, 7.82, -1.96,
                                     11.73, 1.96, -7.82, 5.87, -3.91, 9.78};
    static const double meso[12] = {0, -23.95, -6.84, 10.26, -13.69, 3.42,
                                    -20.53, -3.42, -27.37, -10.26, 6.84, -17.11};
    switch (t) {
        case Temperament::Justo5: return justo5[pc];
        case Temperament::Pitagorico: return pitag[pc];
        case Temperament::MesotonicoCuartoComa: return meso[pc];
        default: return 0.0;
    }
}
inline double centsToRatio(double cents) { return std::pow(2.0, cents / 1200.0); }
// Batido entre dos tonos cercanos (Hz): lo que el oído anula al afinar
// unísonos/quintas por armónicos. Cero = batido nulo.
inline double beatRateHz(double hzA, double hzB) { return std::abs(hzA - hzB); }
// Viento: cents que mueve alargar la columna de aire deltaMm (positivo =
// sacar bomba/barrilete/cabeza = baja). f ∝ 1/L.
inline double windLengthCents(double airColumnMm, double deltaMm) {
    if (airColumnMm <= 0) return 0.0;
    return -1200.0 * std::log2((airColumnMm + deltaMm) / airColumnMm);
}
// Cuerda pisada en traste 12 aguda/grave -> dirección de silleta.
// Positivo: alejar silleta de la cejuela (alargar); negativo: acercar.
inline int saddleDirection(double fretted12Cents) {
    if (fretted12Cents > 3.0) return 1;
    if (fretted12Cents < -3.0) return -1;
    return 0;
}
inline std::vector<std::string> corpusTuningRules() {
    return {
        "Verde práctico ±5 cents en cuerda pulsada; perseguir el cero exacto persigue el asentamiento del ataque.",
        "Cejuela que agarra: lubricar ranuras y terminar subiendo; si salta de golpe, no es el afinador, es fricción.",
        "Entonación/quintaje: traste 12 agudo = silleta atrás; grave = silleta adelante; reafinar entre ajustes.",
        "Viento frío suena grave y caliente agudo (~+3 cents/°C): calentar, afinar en dinámica de concierto y reajustar tras descansos.",
        "Viento: ajustes de tubo de 1-2 mm y reescuchar; embocadura que muerde falsea más cents que el tubo.",
        "Solfeo: cantar el grado y el intervalo antes de tocar; oído interno primero, aguja después.",
        "En acorde sin piano manda entonación justa; con piano manda el piano temperado.",
        "Temperamentos históricos solo con contexto: pitagórico para quintas puras, mesotónico para terceras puras, igual para modular libre.",
        "Batidos a cero en unísonos y quintas por armónicos; tercera mayor temperada bate y es normal con piano.",
        "Referencia única del conjunto antes de juzgar: 440/442/443 o la del piano/celesta presente."
    };
}

} // namespace instrumentos
} // namespace epmo2
