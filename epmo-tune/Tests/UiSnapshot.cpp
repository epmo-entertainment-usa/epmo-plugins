#define JUCE_MODAL_LOOPS_PERMITTED 1
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <iostream>
// Capturas reales de la interfaz compilada en cada estado (verificación de
// solapes pedida por Jorge): principal, menor, Advanced abierto, Graph.
static void pump() {
    // Bombear hasta estabilizar: attachments, aplicación diferida de
    // preset/género/empaste (AsyncUpdater) y timers de la franja.
    juce::MessageManager::getInstance()->runDispatchLoopUntil(250);
    juce::MessageManager::getInstance()->runDispatchLoopUntil(250);
}
static void savePng(juce::Component& c, const juce::String& path) {
    pump();
    // Repintado recursivo: sin peer (headless) algunos hijos pintan
    // desde caché si solo se repinta el padre.
    std::function<void(juce::Component&)> repaintAll =
        [&](juce::Component& root) {
            root.repaint();
            for (auto* child : root.getChildren()) repaintAll(*child);
        };
    repaintAll(c);
    pump();
    // Forzar notificación de sliders: invalida pintura/etiqueta de
    // perillas cuyo valor cambió por aplicación diferida.
    {
        std::function<void(juce::Component&)> poke =
            [&](juce::Component& root) {
                for (auto* child : root.getChildren()) {
                    if (auto* sl = dynamic_cast<juce::Slider*>(child))
                        sl->setValue(sl->getValue(),
                                     juce::sendNotificationSync);
                    poke(*child);
                }
            };
        poke(c);
    }
    repaintAll(c);
    pump();
    // Sin peer, la imagen cacheada de cada hijo no se invalida con
    // repaint: quitarla para que la captura pinte el estado actual.
    {
        std::function<void(juce::Component&)> uncache =
            [&](juce::Component& root) {
                root.setCachedComponentImage(nullptr);
                for (auto* child : root.getChildren()) uncache(*child);
            };
        uncache(c);
    }
    auto img = c.createComponentSnapshot(c.getLocalBounds(), true, 1.0f);
    juce::File f(path);
    f.deleteFile();
    juce::FileOutputStream out(f);
    juce::PNGImageFormat png;
    png.writeImageToStream(img, out);
    std::cout << path << " " << img.getWidth() << "x" << img.getHeight() << "\n";
}
static juce::TextButton* findButton(juce::Component& root, const juce::String& text) {
    for (auto* child : root.getChildren()) {
        if (auto* b = dynamic_cast<juce::TextButton*>(child))
            if (b->getButtonText().startsWith(text)) return b;
        if (auto* found = findButton(*child, text)) return found;
    }
    return nullptr;
}
static void setP(EPMOTuneProcessor& proc, const char* id, float v) {
    if (auto* p = proc.apvts.getParameter(id))
        p->setValueNotifyingHost(p->convertTo0to1(v));
    else
        std::cout << "SIN PARAMETRO " << id << "\n";
}
static float getP(EPMOTuneProcessor& proc, const char* id) {
    return proc.apvts.getRawParameterValue(id)->load();
}
// Etiquetas visibles que empiezan por un prefijo (cuaderno/tu forma/
// lectura de instrumento): verificar etiqueta = parámetro en el log.
static void printLabels(juce::Component& root, const juce::String& prefix) {
    for (auto* child : root.getChildren()) {
        if (auto* l = dynamic_cast<juce::Label*>(child))
            if (l->isVisible() && l->getText().startsWith(prefix))
                std::cout << "ETIQUETA " << l->getText() << "\n";
        printLabels(*child, prefix);
    }
}
static void feedTone(EPMOTuneProcessor& proc, double freq, int blocks,
                     double amp = 0.45) {
    double phase = 0;
    for (int b = 0; b < blocks; ++b) {
        juce::AudioBuffer<float> buf(2, 512);
        for (int i = 0; i < 512; ++i) {
            phase += 2 * M_PI * freq / 48000;
            float v = (float)(amp * std::sin(phase)
                              + 0.4 * amp * std::sin(2 * phase)
                              + 0.2 * amp * std::sin(3 * phase));
            buf.setSample(0, i, v); buf.setSample(1, i, v);
        }
        juce::MidiBuffer midi; proc.processBlock(buf, midi);
    }
}
int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI init;
    juce::String dir = argc > 1 ? argv[1] : ".";
    EPMOTuneProcessor proc;
    proc.setPlayConfigDetails(2, 2, 48000, 512);
    proc.prepareToPlay(48000, 512);
    setP(proc, "key", 9); setP(proc, "scale", 1); // A Mayor
    std::unique_ptr<juce::AudioProcessorEditor> ed(proc.createEditor());
    ed->setSize(1024, 640);
    // Alimenta algo de voz para que el medidor/teclado muestren nota
    {
        double phase = 0;
        for (int b = 0; b < 60; ++b) {
            juce::AudioBuffer<float> buf(2, 512);
            for (int i = 0; i < 512; ++i) {
                phase += 2 * M_PI * 227.0 / 48000;
                float v = (float)(0.5 * std::sin(phase) + 0.25 * std::sin(2 * phase));
                buf.setSample(0, i, v); buf.setSample(1, i, v);
            }
            juce::MidiBuffer midi; proc.processBlock(buf, midi);
        }
    }
    savePng(*ed, dir + "/ui-1-principal-A-mayor.png");
    setP(proc, "scale", 2); // A Menor: el teclado debe cambiar al instante
    savePng(*ed, dir + "/ui-2-A-menor.png");
    setP(proc, "scale", 1);
    if (auto* adv = findButton(*ed, "Advanced")) adv->triggerClick();
    savePng(*ed, dir + "/ui-3-advanced-abierto.png");
    savePng(*ed, dir + "/ui-16-motor-ia.png"); // Detector IA + Perfil genero
    if (auto* adv = findButton(*ed, "Advanced")) adv->triggerClick();
    setP(proc, "mode", 1); // Graph
    savePng(*ed, dir + "/ui-4-graph.png");
    setP(proc, "mode", 0);
    if (auto* adv = findButton(*ed, "Advanced")) adv->triggerClick();
    setP(proc, "mode", 1);
    savePng(*ed, dir + "/ui-5-advanced-graph.png");
    // === Auditoría visual completa (Jorge, 14 dic noche) ===
    if (auto* adv = findButton(*ed, "Advanced")) adv->triggerClick();
    setP(proc, "mode", 0); setP(proc, "scale", 1); setP(proc, "key", 0);
    setP(proc, "character", 0);
    savePng(*ed, dir + "/ui-6-modern.png");
    setP(proc, "character", 1); // Classic: Flex/Humanize/Vibrato atenuados
    savePng(*ed, dir + "/ui-7-classic.png");
    setP(proc, "character", 0);
    setP(proc, "preset", 2); // preset por parámetro (Reguetón Efecto)
    pump();                  // la aplicación diferida debe llegar sola
    std::cout << "preset=2 -> retuneSpeed=" << getP(proc, "retuneSpeed")
              << " flexTune=" << getP(proc, "flexTune")
              << " humanize=" << getP(proc, "humanize")
              << " empaste=" << getP(proc, "empaste")
              << " character=" << getP(proc, "character") << "\n";
    setP(proc, "retuneSpeed", 3); setP(proc, "flexTune", 0);
    setP(proc, "humanize", 0); setP(proc, "empaste", 40);
    if (auto* b = findButton(*ed, "Classic")) b->triggerClick();
    savePng(*ed, dir + "/ui-8-preset.png");
    setP(proc, "character", 0); setP(proc, "preset", 0);
    // === Coros / armonías / empaste avanzado (14 dic noche) ===
    if (auto* adv = findButton(*ed, "Advanced")) adv->triggerClick();
    setP(proc, "choirMode", 3); setP(proc, "harmonyOn", 1);
    setP(proc, "harmonyVoicing", 5);
    if (auto* b = findButton(*ed, "Coros")) b->triggerClick();
    savePng(*ed, dir + "/ui-14-coros.png");
    setP(proc, "empastePreset", 2); setP(proc, "doublerOn", 1);
    setP(proc, "supportMode", 2);
    if (auto* b = findButton(*ed, "Empaste")) b->triggerClick();
    savePng(*ed, dir + "/ui-15-empaste-apoyo.png");
    if (auto* b = findButton(*ed, "General")) b->triggerClick();
    if (auto* adv = findButton(*ed, "Advanced")) adv->triggerClick();
    ed->setSize(1280, 800); // ventana expandida
    savePng(*ed, dir + "/ui-9-expandida.png");
    ed->setSize(832, 520); // tamaño mínimo
    savePng(*ed, dir + "/ui-10-minima.png");
    ed->setSize(1024, 640);
    // === Franja de funciones: divulgacion progresiva (15 dic) ===
    // Al abrir, sencillo: vista inicial simple, sin Advanced ni franja.
    ed->setSize(1024, 640);
    savePng(*ed, dir + "/ui-17-inicial-simple.png");
    if (auto* adv = findButton(*ed, "Advanced")) adv->triggerClick();
    savePng(*ed, dir + "/ui-18-advanced-sin-franja.png");
    if (auto* f = findButton(*ed, "Funciones")) f->triggerClick();
    // Guardián ajustable: valores visibles en la franja (80/20)
    setP(proc, "silenceGuard", 80); setP(proc, "breathGuard", 20);
    savePng(*ed, dir + "/ui-19-franja-visible.png");
    std::cout << "PARAMS retuneSpeed=" << getP(proc, "retuneSpeed")
              << " flexTune=" << getP(proc, "flexTune")
              << " humanize=" << getP(proc, "humanize")
              << " empaste=" << getP(proc, "empaste")
              << " silenceGuard=" << getP(proc, "silenceGuard")
              << " breathGuard=" << getP(proc, "breathGuard") << "\n";
    printLabels(*ed, "Cuaderno:");
    printLabels(*ed, "Tu forma:");
    // Valores de sliders visibles (perillas) para verificar que el
    // attachment sigue al parámetro tras aplicar preset por parámetro.
    {
        std::function<void(juce::Component&)> dumpSliders =
            [&](juce::Component& root) {
                for (auto* child : root.getChildren()) {
                    if (auto* sl = dynamic_cast<juce::Slider*>(child))
                        if (sl->isVisible())
                            std::cout << "SLIDER " << sl->getValue() << "\n";
                    dumpSliders(*child);
                }
            };
        dumpSliders(*ed);
    }
    // Controles funcionales verificados: ejecución cambia el parámetro
    for (auto name : {juce::String("Instrumento"),
                      juce::String::fromUTF8("Oído"), juce::String("Voz")}) {
        auto* b = findButton(*ed, name);
        std::cout << "boton " << name << " encontrado=" << (b != nullptr)
                  << " visible=" << (b && b->isVisible()) << "\n";
        if (b) b->triggerClick();
        pump();
        std::cout << "executionMode tras " << name << " = "
                  << proc.apvts.getRawParameterValue("executionMode")->load()
                  << "\n";
    }
    if (auto* b = findButton(*ed, "Ver / ajustar")) b->triggerClick();
    savePng(*ed, dir + "/ui-20-cuaderno-detalle.png");
    printLabels(*ed, "Detalle:");
    setP(proc, "silenceGuard", 50); setP(proc, "breathGuard", 70);
    if (auto* b = findButton(*ed, "Ocultar")) b->triggerClick();
    if (auto* f = findButton(*ed, "Funciones")) f->triggerClick();
    savePng(*ed, dir + "/ui-21-franja-escondida.png");
    if (auto* adv = findButton(*ed, "Advanced")) adv->triggerClick();
    savePng(*ed, dir + "/ui-22-inicial-simple-otra-vez.png");
    // === Afinador de instrumentos en Funciones/Instrumento ===
    if (auto* adv = findButton(*ed, "Advanced")) adv->triggerClick();
    if (auto* f = findButton(*ed, "Funciones")) f->triggerClick();
    if (auto* b = findButton(*ed, "Instrumento")) b->triggerClick();
    setP(proc, "instrumentProfile", 0); // Guitarra
    feedTone(proc, 80.9, 120);          // 6ª cuerda E2 baja ~-32 cents
    savePng(*ed, dir + "/ui-23-instrumento-guitarra.png");
    printLabels(*ed, "Guitarra");
    setP(proc, "instrumentProfile", 3); // Tres cubano
    feedTone(proc, 392.0, 120);         // Orden 3 aguda G4 afinada
    savePng(*ed, dir + "/ui-24-instrumento-tres.png");
    printLabels(*ed, "Tres cubano");
    if (auto* b = findButton(*ed, "Voz")) b->triggerClick();
    // === Preset/género/empaste por parámetro (automatización) ===
    setP(proc, "preset", 4); pump();    // Pop Transparente
    std::cout << "AUTO preset=4 retuneSpeed=" << getP(proc, "retuneSpeed")
              << " (esperado 18) empasteDiffusion="
              << getP(proc, "empasteDiffusion") << " (esperado 45)\n";
    setP(proc, "genreProfile", 9); pump(); // Reguetón
    std::cout << "AUTO genreProfile=9 retuneSpeed="
              << getP(proc, "retuneSpeed") << " (esperado 10) flexTune="
              << getP(proc, "flexTune") << " (esperado 10)\n";
    setP(proc, "empastePreset", 3); pump(); // Trap
    std::cout << "AUTO empastePreset=3 empaste=" << getP(proc, "empaste")
              << " (esperado 55) empasteDiffusion="
              << getP(proc, "empasteDiffusion") << " (esperado 65)\n";
    setP(proc, "preset", 0); setP(proc, "genreProfile", 0);
    setP(proc, "empastePreset", 0); pump();
    if (auto* f = findButton(*ed, "Funciones")) f->triggerClick();
    if (auto* adv = findButton(*ed, "Advanced")) adv->triggerClick();
    // Menús Key/Scale/Input abiertos (popup sobre el editor)
    auto findCombo = [&](const juce::String& text) -> juce::ComboBox* {
        std::function<juce::ComboBox*(juce::Component&)> rec =
            [&](juce::Component& root) -> juce::ComboBox* {
            for (auto* child : root.getChildren()) {
                if (auto* c = dynamic_cast<juce::ComboBox*>(child))
                    if (c->getText() == text) return c;
                if (auto* f = rec(*child)) return f;
            }
            return nullptr;
        };
        return rec(*ed);
    };
    struct MenuCase { const char* text; const char* file; };
    // Sin pantalla (headless) el popup segfaulta: se salta y se dice.
    if (juce::Desktop::getInstance().getDisplays().displays.isEmpty()) {
        std::cout << "MENUS ui-11..13 omitidos: sin pantalla (headless)\n";
        return 0;
    }
    for (auto mc : {MenuCase{"C", "/ui-11-menu-key.png"},
                    MenuCase{"Major", "/ui-12-menu-scale.png"},
                    MenuCase{"Alto / Tenor", "/ui-13-menu-input.png"}}) {
        if (auto* combo = findCombo(mc.text)) {
            combo->showPopup();
            pump();
            savePng(*ed, dir + mc.file);
            juce::PopupMenu::dismissAllActiveMenus();
            pump();
        } else {
            std::cout << "SIN COMBO " << mc.text << "\n";
        }
    }
    return 0;
}
