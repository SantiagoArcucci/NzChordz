#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

#include "Chord.h"

// NzChordz makes no sound: it turns pad hits into chords and sends them out
// as MIDI. In Studio Pro it sits on its own instrument track, and the track
// of the synth you want to play takes NzChordz as its MIDI input.
class NzChordzProcessor : public juce::AudioProcessor
{
public:
    static constexpr int numPads = 8;
    static constexpr int firstPadNote = 36; // C1 in Studio Pro: pads 1-8 are C1 to G1

    // Who is holding a pad down from the UI side. The audio thread ORs these
    // with incoming MIDI, so a pad only stops when every source lets go.
    enum HoldSource : uint8_t { mouse = 1, keyboard = 2 };

    NzChordzProcessor();
    ~NzChordzProcessor() override = default;

    // ---- chords (any thread) ----
    nz::Chord getChord (int pad) const;
    void setChord (int pad, const nz::Chord& chord);

    // ---- playing from the UI (message thread) ----
    void setPadHeld (int pad, HoldSource source, bool held);
    void releaseAllHeld (HoldSource source);
    bool isPadSounding (int pad) const { return padSounding[(size_t) pad].load(); }

    // ---- presets ----
    juce::ValueTree chordsToTree() const;
    bool chordsFromTree (const juce::ValueTree& tree);
    bool savePresetFile (const juce::File& file);
    bool loadPresetFile (const juce::File& file);
    juce::String getPresetName() const;
    static juce::File defaultPresetFolder();
    static constexpr const char* presetExtension = ".nzchordz";

    // Goes up whenever the chords change from outside the editor
    // (preset loaded, session restored), so the editor knows to refresh.
    int getChordsVersion() const { return chordsVersion.load(); }

    juce::AudioProcessorValueTreeState& getParameters() { return parameters; }

    // ---- juce::AudioProcessor ----
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Window size chosen by the user, saved with the session.
    std::atomic<int> editorWidth { 0 }, editorHeight { 0 };

    static nz::Chord defaultChord (int pad);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // A chord packed into one integer, so the audio thread can read it without a lock.
    static uint32_t pack (const nz::Chord& c);
    static nz::Chord unpack (uint32_t packed);

    void startPad (int pad, int velocity, int sampleOffset, juce::MidiBuffer& out);
    void stopPad (int pad, int sampleOffset, juce::MidiBuffer& out);
    void stopAllPads (int sampleOffset, juce::MidiBuffer& out);

    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float>* velocityParam = nullptr;

    std::array<std::atomic<uint32_t>, numPads> chords {};
    std::array<std::atomic<uint8_t>, numPads> uiHeld {};
    // Counts presses from the UI, so the audio thread can tell a new press
    // from a pad that was held all along, even if the release and re-press
    // both happened between two audio blocks.
    std::array<std::atomic<uint32_t>, numPads> uiPresses {};
    std::array<std::atomic<bool>, numPads> padSounding {};
    std::atomic<int> chordsVersion { 0 };

    juce::String presetName;
    mutable juce::CriticalSection presetNameLock;

    // ---- audio thread only ----
    std::array<bool, numPads> midiHeld {};
    std::array<bool, numPads> playing {};
    // After All Notes Off, a pad still held from the UI stays silent until
    // it's released, instead of starting again right away.
    std::array<bool, numPads> waitForUiRelease {};
    std::array<uint32_t, numPads> pressesAtSilence {};
    bool isUiHolding (int pad); // UI holds the pad, and it isn't waiting for a release
    // The notes each pad actually started, so it stops exactly those even if
    // its chord was edited while it was held.
    std::array<std::array<int, 8>, numPads> padNotes {};
    std::array<int, numPads> padNoteCount {};
    // Two pads can share a note (C in C and Am). Each note is only sent once
    // and stops when the last pad using it lets go.
    std::array<int, 128> noteRefCount {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NzChordzProcessor)
};
