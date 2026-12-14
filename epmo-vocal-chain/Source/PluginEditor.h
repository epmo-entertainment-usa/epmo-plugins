#pragma once
#include "PluginProcessor.h"
#include "MetalLookAndFeel.h"

class EPMOVocalChainEditor : public juce::AudioProcessorEditor,
                             public juce::DragAndDropContainer,
                             private juce::Timer {
public:
    explicit EPMOVocalChainEditor(EPMOVocalChainProcessor&);
    ~EPMOVocalChainEditor() override { setLookAndFeel(nullptr); }
    MetalLookAndFeel metalLaf;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint(); }
    juce::TextButton captureBtn{"CAPTURE"}, previewBtn{"PREVIEW"},
                     exportBtn{"EXPORT WAV"}, dragBtn{"DRAG TO DAW"};
    juce::TextButton stutterCaptureBtn{"STUTTER CAPTURE"}, stutterPreviewBtn{"STUTTER PREVIEW"},
                     stutterDragBtn{"STUTTER DRAG"};
    juce::Image logo;
    bool showStutterWave=false;
    juce::Label riserStatus;
    std::unique_ptr<juce::FileChooser> chooser;
    EPMOVocalChainProcessor& proc;
    struct Control {
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<juce::ToggleButton> toggle;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> cAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bAtt;
    };
    std::vector<std::unique_ptr<Control>> controls;
    juce::Viewport viewport;
    juce::Component content;
    void addKnob(const juce::String& id,const juce::String& name);
    void addCombo(const juce::String& id,const juce::String& name);
    void addToggle(const juce::String& id,const juce::String& name);
    void addSection(const juce::String& name);
    struct Section{juce::String name;int index;};
    std::vector<Section> sections;
    std::vector<std::unique_ptr<juce::Label>> headers;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EPMOVocalChainEditor)
};
