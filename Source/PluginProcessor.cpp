#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    const juce::Identifier stateId ("NZCHORDZ");
    const juce::Identifier chordsId ("CHORDS");
    const juce::Identifier padId ("PAD");
    const juce::Identifier indexId ("index");
    const juce::Identifier rootId ("root");
    const juce::Identifier qualityId ("quality");
    const juce::Identifier inversionId ("inversion");
    const juce::Identifier octaveId ("octave");
    const juce::Identifier presetNameId ("presetName");
    const juce::Identifier formatId ("format");
    const juce::Identifier editorWidthId ("editorWidth");
    const juce::Identifier editorHeightId ("editorHeight");
    constexpr int formatVersion = 1;
}

NzChordzProcessor::NzChordzProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMS", createLayout())
{
    velocityParam = parameters.getRawParameterValue ("velocity");

    for (int i = 0; i < numPads; ++i)
        chords[(size_t) i].store (pack (defaultChord (i)));
}

juce::AudioProcessorValueTreeState::ParameterLayout NzChordzProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    // Velocity for pads played from the mouse or the computer keyboard.
    // Pads played from MIDI keep the velocity of the incoming note.
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "velocity", 1 }, "Velocity", 1, 127, 100));
    return layout;
}

nz::Chord NzChordzProcessor::defaultChord (int pad)
{
    using Q = nz::Quality;
    // Diatonic sevenths in C, a starting point that sounds good right away.
    static const nz::Chord defaults[numPads] = {
        { 0,  Q::Major7,  0, 3 },  // Cmaj7
        { 2,  Q::Minor7,  0, 3 },  // Dm7
        { 4,  Q::Minor7,  0, 3 },  // Em7
        { 5,  Q::Major7,  0, 3 },  // Fmaj7
        { 7,  Q::Seven,   0, 3 },  // G7
        { 9,  Q::Minor7,  0, 2 },  // Am7
        { 11, Q::HalfDim7,0, 2 },  // Bm7b5
        { 7,  Q::Nine,    0, 2 },  // G9
    };
    return defaults[juce::jlimit (0, numPads - 1, pad)];
}

// ---- packing ----

uint32_t NzChordzProcessor::pack (const nz::Chord& c)
{
    return (uint32_t) (juce::jlimit (0, 11, c.root))
         | ((uint32_t) c.quality << 4)
         | ((uint32_t) juce::jlimit (0, 7, c.inversion) << 10)
         | ((uint32_t) juce::jlimit (nz::minOctave, nz::maxOctave, c.octave) << 13);
}

nz::Chord NzChordzProcessor::unpack (uint32_t p)
{
    nz::Chord c;
    c.root = (int) (p & 0xF);
    c.quality = (nz::Quality) juce::jlimit (0, nz::numQualities - 1, (int) ((p >> 4) & 0x3F));
    c.inversion = (int) ((p >> 10) & 0x7);
    c.octave = (int) ((p >> 13) & 0x7);
    return c;
}

nz::Chord NzChordzProcessor::getChord (int pad) const
{
    return unpack (chords[(size_t) juce::jlimit (0, numPads - 1, pad)].load());
}

void NzChordzProcessor::setChord (int pad, const nz::Chord& chord)
{
    if (juce::isPositiveAndBelow (pad, numPads))
        chords[(size_t) pad].store (pack (chord));
}

// ---- playing from the UI ----

void NzChordzProcessor::setPadHeld (int pad, HoldSource source, bool held)
{
    if (! juce::isPositiveAndBelow (pad, numPads))
        return;

    if (held)
    {
        if (uiHeld[(size_t) pad].fetch_or ((uint8_t) source) == 0)
            ++uiPresses[(size_t) pad];
    }
    else
        uiHeld[(size_t) pad].fetch_and ((uint8_t) ~source);
}

void NzChordzProcessor::releaseAllHeld (HoldSource source)
{
    for (int i = 0; i < numPads; ++i)
        setPadHeld (i, source, false);
}

// ---- audio ----

void NzChordzProcessor::prepareToPlay (double, int) {}

void NzChordzProcessor::releaseResources()
{
    // The host won't call processBlock again until it's prepared, so there's
    // no MIDI buffer to send note-offs into. Forget what was playing; the host
    // silences its instruments when it stops processing.
    midiHeld = {};
    playing = {};
    waitForUiRelease = {};
    padNoteCount = {};
    noteRefCount = {};
    for (auto& s : padSounding)
        s.store (false);
}

bool NzChordzProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void NzChordzProcessor::startPad (int pad, int velocity, int sampleOffset, juce::MidiBuffer& out)
{
    const auto notes = getChord (pad).midiNotes();
    auto& stored = padNotes[(size_t) pad];
    int count = 0;

    for (int note : notes)
    {
        if (count >= (int) stored.size())
            break;

        stored[(size_t) count++] = note;
        if (noteRefCount[(size_t) note]++ == 0)
            out.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) juce::jlimit (1, 127, velocity)), sampleOffset);
    }

    padNoteCount[(size_t) pad] = count;
    playing[(size_t) pad] = true;
    padSounding[(size_t) pad].store (true);
}

void NzChordzProcessor::stopPad (int pad, int sampleOffset, juce::MidiBuffer& out)
{
    const auto& stored = padNotes[(size_t) pad];

    for (int i = 0; i < padNoteCount[(size_t) pad]; ++i)
    {
        const int note = stored[(size_t) i];
        if (noteRefCount[(size_t) note] > 0 && --noteRefCount[(size_t) note] == 0)
            out.addEvent (juce::MidiMessage::noteOff (1, note), sampleOffset);
    }

    padNoteCount[(size_t) pad] = 0;
    playing[(size_t) pad] = false;
    padSounding[(size_t) pad].store (false);
}

void NzChordzProcessor::stopAllPads (int sampleOffset, juce::MidiBuffer& out)
{
    for (int i = 0; i < numPads; ++i)
    {
        if (playing[(size_t) i])
            stopPad (i, sampleOffset, out);
        if (uiHeld[(size_t) i].load() != 0)
        {
            waitForUiRelease[(size_t) i] = true;
            pressesAtSilence[(size_t) i] = uiPresses[(size_t) i].load();
        }
    }
}

bool NzChordzProcessor::isUiHolding (int pad)
{
    const bool down = uiHeld[(size_t) pad].load() != 0;

    // After All Notes Off, a held pad waits until it's released or pressed again.
    if (waitForUiRelease[(size_t) pad]
        && (! down || uiPresses[(size_t) pad].load() != pressesAtSilence[(size_t) pad]))
        waitForUiRelease[(size_t) pad] = false;

    return down && ! waitForUiRelease[(size_t) pad];
}

void NzChordzProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear(); // no audio: the sound comes from the instrument we drive

    juce::MidiBuffer out;
    const int uiVelocity = (int) std::lround (velocityParam->load());

    // Pad notes from MIDI (C1-G1) are turned into chords. Everything else
    // passes through, so a keyboard can still play the instrument directly.
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int pad = msg.isNoteOnOrOff() ? msg.getNoteNumber() - firstPadNote : -1;

        if (juce::isPositiveAndBelow (pad, numPads))
        {
            const bool uiDown = isUiHolding (pad);
            const bool wasHeld = midiHeld[(size_t) pad] || uiDown;
            midiHeld[(size_t) pad] = msg.isNoteOn();
            const bool isHeld = midiHeld[(size_t) pad] || uiDown;

            if (msg.isNoteOn() && playing[(size_t) pad])
            {
                // A new hit on a pad that's already sounding retriggers it.
                stopPad (pad, meta.samplePosition, out);
                startPad (pad, msg.getVelocity(), meta.samplePosition, out);
            }
            else if (isHeld && ! wasHeld)
                startPad (pad, msg.getVelocity(), meta.samplePosition, out);
            else if (! isHeld && playing[(size_t) pad])
                stopPad (pad, meta.samplePosition, out);
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            midiHeld = {};
            stopAllPads (meta.samplePosition, out);
            out.addEvent (msg, meta.samplePosition);
        }
        else
        {
            out.addEvent (msg, meta.samplePosition);
        }
    }

    // Pads held from the UI (mouse or computer keyboard) start and stop at the
    // start of the block: the UI can't be more precise than that anyway.
    for (int i = 0; i < numPads; ++i)
    {
        const bool held = midiHeld[(size_t) i] || isUiHolding (i);

        if (held && ! playing[(size_t) i])
            startPad (i, uiVelocity, 0, out);
        else if (! held && playing[(size_t) i])
            stopPad (i, 0, out);
    }

    midi.swapWith (out);
}

// ---- state ----

juce::ValueTree NzChordzProcessor::chordsToTree() const
{
    juce::ValueTree tree (chordsId);
    for (int i = 0; i < numPads; ++i)
    {
        const auto c = getChord (i);
        juce::ValueTree pad (padId);
        pad.setProperty (indexId, i, nullptr);
        pad.setProperty (rootId, c.root, nullptr);
        pad.setProperty (qualityId, juce::String (nz::infoFor (c.quality).id), nullptr);
        pad.setProperty (inversionId, c.inversion, nullptr);
        pad.setProperty (octaveId, c.octave, nullptr);
        tree.appendChild (pad, nullptr);
    }
    return tree;
}

bool NzChordzProcessor::chordsFromTree (const juce::ValueTree& tree)
{
    if (! tree.hasType (chordsId))
        return false;

    for (const auto& pad : tree)
    {
        if (! pad.hasType (padId))
            continue;

        const int index = pad.getProperty (indexId, -1);
        if (! juce::isPositiveAndBelow (index, numPads))
            continue;

        nz::Chord c = defaultChord (index);
        c.root = juce::jlimit (0, 11, (int) pad.getProperty (rootId, c.root));
        nz::qualityFromId (pad.getProperty (qualityId).toString().toStdString(), c.quality);
        c.octave = juce::jlimit (nz::minOctave, nz::maxOctave, (int) pad.getProperty (octaveId, c.octave));
        c.inversion = juce::jlimit (0, c.numNotes() - 1, (int) pad.getProperty (inversionId, 0));
        setChord (index, c);
    }

    ++chordsVersion;
    return true;
}

juce::String NzChordzProcessor::getPresetName() const
{
    const juce::ScopedLock sl (presetNameLock);
    return presetName;
}

juce::File NzChordzProcessor::defaultPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NzChordz Presets");
}

bool NzChordzProcessor::savePresetFile (const juce::File& file)
{
    juce::ValueTree preset (stateId);
    preset.setProperty (formatId, formatVersion, nullptr);
    preset.appendChild (chordsToTree(), nullptr);

    auto xml = preset.createXml();
    if (xml == nullptr || ! file.getParentDirectory().createDirectory() || ! xml->writeTo (file))
        return false;

    {
        const juce::ScopedLock sl (presetNameLock);
        presetName = file.getFileNameWithoutExtension();
    }
    ++chordsVersion;
    return true;
}

bool NzChordzProcessor::loadPresetFile (const juce::File& file)
{
    auto xml = juce::parseXML (file);
    if (xml == nullptr)
        return false;

    const auto preset = juce::ValueTree::fromXml (*xml);
    if (! preset.hasType (stateId) || ! chordsFromTree (preset.getChildWithName (chordsId)))
        return false;

    {
        const juce::ScopedLock sl (presetNameLock);
        presetName = file.getFileNameWithoutExtension();
    }
    ++chordsVersion;
    return true;
}

void NzChordzProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree state (stateId);
    state.setProperty (formatId, formatVersion, nullptr);
    state.setProperty (presetNameId, getPresetName(), nullptr);
    if (editorWidth.load() > 0)
    {
        state.setProperty (editorWidthId, editorWidth.load(), nullptr);
        state.setProperty (editorHeightId, editorHeight.load(), nullptr);
    }
    state.appendChild (parameters.copyState(), nullptr);
    state.appendChild (chordsToTree(), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void NzChordzProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr)
        return;

    const auto state = juce::ValueTree::fromXml (*xml);
    if (! state.hasType (stateId))
        return;

    const auto params = state.getChildWithName (parameters.state.getType());
    if (params.isValid())
        parameters.replaceState (params);

    {
        const juce::ScopedLock sl (presetNameLock);
        presetName = state.getProperty (presetNameId).toString();
    }

    editorWidth.store (state.getProperty (editorWidthId, 0));
    editorHeight.store (state.getProperty (editorHeightId, 0));

    chordsFromTree (state.getChildWithName (chordsId));
}

juce::AudioProcessorEditor* NzChordzProcessor::createEditor()
{
    return new NzChordzEditor (*this);
}

// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NzChordzProcessor();
}
