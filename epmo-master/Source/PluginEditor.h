#pragma once
#include "PluginProcessor.h"
#include "MetalLookAndFeel.h"
class EPMOMasterEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit EPMOMasterEditor(EPMOMasterProcessor&);
    ~EPMOMasterEditor() override { setLookAndFeel(nullptr); }
    MetalLookAndFeel metalLaf;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint(); }
    EPMOMasterProcessor& proc;
    struct Control{
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<juce::ToggleButton> toggle;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> cAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bAtt;
    };
    std::vector<std::unique_ptr<Control>> controls;
    struct Section{juce::String name;int index;};
    std::vector<Section> sections;
    std::vector<std::unique_ptr<juce::Label>> headers;
    juce::Viewport viewport; juce::Component content;
    juce::TextButton analyzeBtn{"ANALIZAR"},resetBtn{"RESET MEDIDORES"};
    juce::Image logo;
    juce::Label status;
    void addKnob(const juce::String&,const juce::String&);
    void addCombo(const juce::String&,const juce::String&);
    void addToggle(const juce::String&,const juce::String&);
    void addSection(const juce::String&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EPMOMasterEditor)
};
