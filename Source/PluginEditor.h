#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

// One pad: the area you hit, plus the menus that pick its chord.
class PadComponent : public juce::Component
{
public:
    PadComponent (NzChordzProcessor& processor, int padIndex, juce::String keyLabel);

    void refreshFromProcessor();   // after a preset or a session loads
    void setLit (bool lit);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void chordEdited();
    void fillInversions (int numNotes, int selected);
    juce::Rectangle<int> hitArea() const;

    NzChordzProcessor& processor;
    const int index;
    const juce::String keyLabel;
    bool lit = false;

    juce::ComboBox rootBox, qualityBox, inversionBox, octaveBox;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PadComponent)
};

class NzChordzEditor : public juce::AudioProcessorEditor,
                       public juce::Timer
{
public:
    explicit NzChordzEditor (NzChordzProcessor&);
    ~NzChordzEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool isKeyDown) override;
    void focusLost (FocusChangeType) override;
    void mouseDown (const juce::MouseEvent&) override;
    void visibilityChanged() override;

    // Pads 1-4 on the top row of letters, 5-8 on the middle row,
    // laid out like the pads on screen.
    static constexpr const char* padKeys = "qwerasdf";
    static int padForKey (juce::juce_wchar character);

    void timerCallback() override;

private:
    void updateKeyboardHolds();
    void savePreset();
    void loadPreset();
    void updatePresetLabel();

    NzChordzProcessor& processor;

    juce::Label titleLabel, presetLabel, velocityLabel, helpLabel;
    juce::TextButton saveButton { "Save..." }, loadButton { "Load..." };
    juce::Slider velocitySlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> velocityAttachment;

    juce::OwnedArray<PadComponent> pads;
    std::array<bool, NzChordzProcessor::numPads> keyHeld {};
    int lastChordsVersion = -1;

    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NzChordzEditor)
};
