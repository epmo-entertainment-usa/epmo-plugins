#pragma once
#include "PluginProcessor.h"

// Interfaz EPMO TUNE PRO: réplica fiel de la imagen oficial aprobada por
// Jorge (14 dic 2026): panel gris cepillado oscuro, ojo + preset arriba,
// barra superior completa, medidor circular central, perillas metálicas
// grandes en espejo, pestaña Advanced y teclado inferior C2-C6.
class MetalLookAndFeel : public juce::LookAndFeel_V4 {
public:
    MetalLookAndFeel();
    void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&,juce::Button&,const juce::Colour&,bool,bool) override;
    void drawButtonText(juce::Graphics&,juce::TextButton&,bool,bool) override;
    void drawComboBox(juce::Graphics&,int,int,bool,int,int,int,int,juce::ComboBox&) override;
    void drawLabel(juce::Graphics&,juce::Label&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override {
        return juce::Font(juce::FontOptions(15.0f, juce::Font::bold)); }
};

class MeterComponent : public juce::Component, public juce::TooltipClient,
                       private juce::Timer {
public:
    explicit MeterComponent(EPMOTuneProcessor& p):proc(p){startTimerHz(30);}
    juce::String getTooltip() override {
        return juce::String::fromUTF8("Hold: clic para congelar la nota y la desviación"); }
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
private:
    void timerCallback() override { repaint(); }
    EPMOTuneProcessor& proc;
    bool hold=false; int holdMidi=-1; float holdDev=0, holdHz=0;
};

class KeyboardComponent : public juce::Component, public juce::TooltipClient {
public:
    explicit KeyboardComponent(EPMOTuneProcessor& p):proc(p){}
    juce::String getTooltip() override {
        return "Teclado C2-C6: clic aplica Bypass/Remove a esa nota en todas las octavas"; }
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void refresh(){repaint();}
private:
    EPMOTuneProcessor& proc;
    int midiAt(juce::Point<float>) const;
    int momentaryPc=-1, momentaryPrev=0;
};

class EPMOTuneEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit EPMOTuneEditor(EPMOTuneProcessor&);
    ~EPMOTuneEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void syncModeButtons();
    void setParam(const char* id,float v);
    EPMOTuneProcessor& proc;
    MetalLookAndFeel lnf;
    juce::Image logo, brushed;
    MeterComponent meter;
    KeyboardComponent keyboard;
    bool advancedOpen=false;
    // Franja de funciones: divulgacion progresiva (orden de Jorge
    // 15 dic 2026): oculta por defecto, lo basico es lo mejor; sale
    // solo al interactuar (boton Funciones dentro de Advanced).
    bool stripOpen=false, notebookDetail=false;
    juce::TextButton stripToggleBtn{"Funciones +"};
    juce::TextButton execVozBtn{"Voz"},execInstBtn{"Instrumento"},
                     execOidoBtn{juce::String::fromUTF8("Oído")};
    juce::TextButton* execBtns[3]={&execVozBtn,&execInstBtn,&execOidoBtn};
    juce::TextButton stripForgetBtn{"Olvidar"};
    juce::TextButton notebookBtn{"Ver / ajustar"};
    juce::Label stripExecLabel,stripGuardLabel,stripConfLabel,
                stripMemLabel,notebookLabel,notebookDetailLabel,stripFormLabel;
    // Guardián ajustable en la franja (silencio/respiración reales)
    juce::Label guardSilenceLabel,guardBreathLabel,
                guardSilenceValue,guardBreathValue;
    juce::Slider guardSilenceSlider,guardBreathSlider;
    // Afinador de instrumentos dentro de Funciones (selector + lectura)
    juce::Label instrumentLabel,instrumentReading;
    juce::ComboBox instrumentCombo;
    juce::int64 lastInstrumentMs=0;
    std::vector<juce::Component*> stripComps;
    void refreshStripVisibility();
    void syncStrip();
    void updateInstrumentReading();

    using SliderAtt=juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt=juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt=juce::AudioProcessorValueTreeState::ButtonAttachment;
    struct Knob{juce::Slider s;juce::Label name,value;std::unique_ptr<SliderAtt> att;};
    struct Combo{juce::ComboBox c;juce::Label name;std::unique_ptr<ComboAtt> att;};
    struct Btn{juce::TextButton b;std::unique_ptr<ButtonAtt> att;};

    Knob tracking,formant,transpose,detune,mix,retune,flex,vibrato,humanize;
    Knob amount,throat,harmInterval,harmMix,dblAmount,empaste;
    // Empaste avanzado / coros / armonías / apoyos (14 dic noche)
    Knob empDiffusion,empWidth,empTail;
    Knob choirMix,choirDetune,choirDelay,choirWidth,choirFormant,choirTune;
    Knob harmNaturalize,supportDelay,supportDetune,supportPan;
    Knob tuneMacro,naturalEmotion,naturalSlide;
    bool applyingMacro=false;
    Combo inputType,key,scale,preset;
    Combo empPreset,choirMode,harmonyVoicing,supportMode,detectorMode,genreProfile;
    Btn harmony,bypass,latch,doubler;
    juce::TextButton learnBtn{"Learn"},autoKeyBtn{"Auto Key"},advancedBtn{"Advanced  ^"};
    juce::TextButton autoModeBtn{"Auto Mode"},graphModeBtn{"Graph Mode"};
    juce::TextButton modernBtn{"Modern"},classicBtn{"Classic"};
    juce::TextButton removeBtn{"Remove"};
    juce::TextButton prevPresetBtn{"<"},nextPresetBtn{">"};
    juce::TextButton abBtnA{"A"},abBtnB{"B"};
    juce::TextButton forgetBtn{"Olvidar perfil"};
    juce::ValueTree abStateA,abStateB;
    std::array<int,12> abNotesA{},abNotesB{};
    bool abIsB=false,abHasB=false;
    juce::Label scaleInfo;
    juce::TooltipWindow tooltipWindow{this,1500};
    juce::ComboBox latencyMode; std::unique_ptr<ComboAtt> latencyAtt;
    std::unique_ptr<SliderAtt> guardSilenceAtt,guardBreathAtt;
    std::unique_ptr<ComboAtt> instrumentAtt;
    juce::Label latencyLabel,graphLabel,presetName,displayName;
    juce::TextButton advPageGeneral{"General"},advPageCoros{"Coros"},
                     advPageEmpaste{"Empaste"};
    juce::TextButton* advPageBtns[3]={&advPageGeneral,&advPageCoros,
                                      &advPageEmpaste};
    int advancedPage=0;
    juce::Label choirInfo,empInfo;
    std::vector<juce::Component*> advancedComps;
    std::vector<juce::Component*> pageComps[3];
    void refreshAdvancedVisibility();
    // Preset/género/empaste aplican en el procesador (también por
    // automatización/estado/A/B); el editor solo refleja.

    // Registro perilla->parámetro para sincronizar en el timer: tras
    // aplicar preset/género/empaste por automatización/estado/A/B la
    // perilla y su etiqueta deben reflejar el parámetro real.
    std::vector<std::pair<Knob*,const char*>> knobRegistry;
    void syncKnobsFromParams();
    void setupKnob(Knob&,const char* id,const char* label);
    void setupCombo(Combo&,const char* id,const char* label);
    void setupBtn(Btn&,const char* id,const char* label);
    void placeKnob(Knob&,float cx,float cy,float d,float scale);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EPMOTuneEditor)
};
