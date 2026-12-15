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
        return "Hold: clic para congelar la nota y la desviacion"; }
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
    void applyPreset(int idx);
    void syncModeButtons();
    void setParam(const char* id,float v);
    EPMOTuneProcessor& proc;
    MetalLookAndFeel lnf;
    juce::Image logo, brushed;
    MeterComponent meter;
    KeyboardComponent keyboard;
    bool advancedOpen=false;

    using SliderAtt=juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt=juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt=juce::AudioProcessorValueTreeState::ButtonAttachment;
    struct Knob{juce::Slider s;juce::Label name,value;std::unique_ptr<SliderAtt> att;};
    struct Combo{juce::ComboBox c;juce::Label name;std::unique_ptr<ComboAtt> att;};
    struct Btn{juce::TextButton b;std::unique_ptr<ButtonAtt> att;};

    Knob tracking,formant,transpose,detune,mix,retune,flex,vibrato,humanize;
    Knob amount,throat,harmInterval,harmMix,dblAmount,empaste;
    Combo inputType,key,scale,preset;
    Btn harmony,bypass,latch,doubler;
    juce::TextButton learnBtn{"Learn"},autoKeyBtn{"Auto Key"},advancedBtn{"Advanced  ^"};
    juce::TextButton autoModeBtn{"Auto Mode"},graphModeBtn{"Graph Mode"};
    juce::TextButton modernBtn{"Modern"},classicBtn{"Classic"};
    juce::TextButton removeBtn{"Remove"};
    juce::TextButton prevPresetBtn{"<"},nextPresetBtn{">"};
    juce::TextButton abBtnA{"A"},abBtnB{"B"};
    juce::ValueTree abStateA,abStateB;
    std::array<int,12> abNotesA{},abNotesB{};
    bool abIsB=false,abHasB=false;
    juce::Label scaleInfo;
    juce::TooltipWindow tooltipWindow{this,1500};
    juce::ComboBox latencyMode; std::unique_ptr<ComboAtt> latencyAtt;
    juce::Label latencyLabel,graphLabel,presetName,displayName;
    std::vector<juce::Component*> advancedComps;

    void setupKnob(Knob&,const char* id,const char* label);
    void setupCombo(Combo&,const char* id,const char* label);
    void setupBtn(Btn&,const char* id,const char* label);
    void placeKnob(Knob&,float cx,float cy,float d,float scale);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EPMOTuneEditor)
};
