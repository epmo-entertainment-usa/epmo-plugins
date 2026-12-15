#define JUCE_MODAL_LOOPS_PERMITTED 1
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <iostream>
// Capturas reales de la interfaz compilada en cada estado (verificación de
// solapes pedida por Jorge): principal, menor, Advanced abierto, Graph.
static void pump() {
    juce::MessageManager::getInstance()->runDispatchLoopUntil(120);
}
static void savePng(juce::Component& c, const juce::String& path) {
    pump();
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
    setP(proc, "preset", 2); // preset cargado (Regueton Efecto, Classic)
    setP(proc, "retune", 3); setP(proc, "flex", 0);
    setP(proc, "humanize", 0); setP(proc, "empaste", 40);
    if (auto* b = findButton(*ed, "Classic")) b->triggerClick();
    savePng(*ed, dir + "/ui-8-preset.png");
    setP(proc, "character", 0); setP(proc, "preset", 0);
    ed->setSize(1280, 800); // ventana expandida
    savePng(*ed, dir + "/ui-9-expandida.png");
    ed->setSize(832, 520); // tamaño mínimo
    savePng(*ed, dir + "/ui-10-minima.png");
    ed->setSize(1024, 640);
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
