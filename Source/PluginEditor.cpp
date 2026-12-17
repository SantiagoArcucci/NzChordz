#include "PluginEditor.h"

namespace
{
    constexpr int baseWidth = 760;
    constexpr int baseHeight = 470;
    constexpr int headerHeight = 56;
    constexpr int footerHeight = 28;

    const char* inversionNames[] = { "Root", "Inv 1", "Inv 2", "Inv 3", "Inv 4" };

    void grabEditorFocus (juce::Component& from)
    {
        if (auto* editor = from.findParentComponentOfClass<NzChordzEditor>())
            editor->grabKeyboardFocus();
    }
}

// ============================== PadComponent ==============================

PadComponent::PadComponent (NzChordzProcessor& p, int padIndex, juce::String key)
    : processor (p), index (padIndex), keyLabel (std::move (key))
{
    for (int r = 0; r < 12; ++r)
        rootBox.addItem (nz::rootName (r), r + 1);

    for (const auto& q : nz::allQualities())
        qualityBox.addItem (q.label, (int) q.quality + 1);

    for (int o = nz::minOctave; o <= nz::maxOctave; ++o)
        octaveBox.addItem ("Oct " + juce::String (o), o + 1);

    rootBox.setTooltip ("Root");
    qualityBox.setTooltip ("Chord type");
    inversionBox.setTooltip ("Inversion: which chord note is in the bass");
    octaveBox.setTooltip ("Octave of the root (C3 = middle C in Studio Pro)");

    for (auto* box : { &rootBox, &qualityBox, &inversionBox, &octaveBox })
    {
        // The menus must not take the keyboard away from the pads.
        box->setWantsKeyboardFocus (false);
        box->onChange = [this] { chordEdited(); };
        addAndMakeVisible (*box);
    }

    refreshFromProcessor();
}

void PadComponent::fillInversions (int numNotes, int selected)
{
    inversionBox.clear (juce::dontSendNotification);
    for (int i = 0; i < numNotes && i < (int) std::size (inversionNames); ++i)
        inversionBox.addItem (inversionNames[i], i + 1);
    inversionBox.setSelectedId (juce::jlimit (0, numNotes - 1, selected) + 1, juce::dontSendNotification);
}

void PadComponent::refreshFromProcessor()
{
    const auto c = processor.getChord (index);
    rootBox.setSelectedId (c.root + 1, juce::dontSendNotification);
    qualityBox.setSelectedId ((int) c.quality + 1, juce::dontSendNotification);
    octaveBox.setSelectedId (c.octave + 1, juce::dontSendNotification);
    fillInversions (c.numNotes(), c.inversion);
    repaint();
}

void PadComponent::chordEdited()
{
    nz::Chord c;
    c.root = rootBox.getSelectedId() - 1;
    c.quality = (nz::Quality) (qualityBox.getSelectedId() - 1);
    c.octave = octaveBox.getSelectedId() - 1;
    c.inversion = juce::jlimit (0, c.numNotes() - 1, inversionBox.getSelectedId() - 1);

    // A triad has fewer inversions than a ninth chord.
    if (inversionBox.getNumItems() != c.numNotes())
        fillInversions (c.numNotes(), c.inversion);

    processor.setChord (index, c);
    repaint();
    grabEditorFocus (*this);
}

void PadComponent::setLit (bool shouldBeLit)
{
    if (lit != shouldBeLit)
    {
        lit = shouldBeLit;
        repaint (hitArea());
    }
}

juce::Rectangle<int> PadComponent::hitArea() const
{
    const int menus = juce::roundToInt (getHeight() * 0.36f);
    return getLocalBounds().withTrimmedBottom (menus).reduced (2);
}

void PadComponent::paint (juce::Graphics& g)
{
    auto& lf = getLookAndFeel();
    const auto area = hitArea().toFloat();
    const auto chord = processor.getChord (index);

    const auto base = lf.findColour (juce::TextButton::buttonColourId);
    const auto on = lf.findColour (juce::Slider::thumbColourId);
    const auto text = lf.findColour (juce::TextButton::textColourOffId);

    g.setColour (lit ? on : base);
    g.fillRoundedRectangle (area, 6.0f);
    g.setColour (lf.findColour (juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle (area, 6.0f, 1.0f);

    const float h = area.getHeight();
    auto inner = area.reduced (10.0f, 8.0f);

    // Pad number and key, top corners.
    g.setColour (text.withAlpha (0.7f));
    g.setFont (juce::FontOptions (h * 0.11f));
    g.drawText (juce::String (index + 1), inner.removeFromTop (h * 0.13f), juce::Justification::topLeft);
    g.drawText (keyLabel.toUpperCase(), area.reduced (10.0f, 8.0f).removeFromTop (h * 0.13f), juce::Justification::topRight);

    // Chord name, big.
    g.setColour (text);
    g.setFont (juce::FontOptions (h * 0.24f, juce::Font::bold));
    g.drawFittedText (chord.name(), inner.removeFromTop (h * 0.42f).toNearestInt(), juce::Justification::centred, 1, 0.6f);

    // The actual notes it sends.
    juce::StringArray noteNames;
    for (int n : chord.midiNotes())
        noteNames.add (nz::midiNoteName (n));

    g.setColour (text.withAlpha (0.7f));
    g.setFont (juce::FontOptions (h * 0.1f));
    g.drawFittedText (noteNames.joinIntoString (" "), inner.toNearestInt(), juce::Justification::centred, 2, 0.7f);
}

void PadComponent::resized()
{
    auto menus = getLocalBounds().removeFromBottom (juce::roundToInt (getHeight() * 0.36f)).reduced (2, 4);
    const int rowH = menus.getHeight() / 2;

    auto row1 = menus.removeFromTop (rowH).reduced (0, 2);
    rootBox.setBounds (row1.removeFromLeft (juce::roundToInt (row1.getWidth() * 0.45f)));
    row1.removeFromLeft (4);
    qualityBox.setBounds (row1);

    auto row2 = menus.reduced (0, 2);
    inversionBox.setBounds (row2.removeFromLeft (juce::roundToInt (row2.getWidth() * 0.5f)));
    row2.removeFromLeft (4);
    octaveBox.setBounds (row2);
}

void PadComponent::mouseDown (const juce::MouseEvent& e)
{
    grabEditorFocus (*this);
    if (hitArea().contains (e.getPosition()))
        processor.setPadHeld (index, NzChordzProcessor::mouse, true);
}

void PadComponent::mouseUp (const juce::MouseEvent&)
{
    processor.setPadHeld (index, NzChordzProcessor::mouse, false);
}

// ============================== NzChordzEditor ==============================

int NzChordzEditor::padForKey (juce::juce_wchar character)
{
    const auto lower = juce::CharacterFunctions::toLowerCase (character);
    for (int i = 0; padKeys[i] != 0; ++i)
        if ((juce::juce_wchar) padKeys[i] == lower)
            return i;
    return -1;
}

NzChordzEditor::NzChordzEditor (NzChordzProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    titleLabel.setText ("NzChordz", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    addAndMakeVisible (titleLabel);

    presetLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (presetLabel);

    saveButton.onClick = [this] { savePreset(); };
    loadButton.onClick = [this] { loadPreset(); };
    saveButton.setTooltip ("Save the 8 chords as a preset file");
    loadButton.setTooltip ("Load a preset file");

    velocityLabel.setText ("Velocity", juce::dontSendNotification);
    velocityLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (velocityLabel);

    velocitySlider.setSliderStyle (juce::Slider::LinearHorizontal);
    velocitySlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 44, 22);
    velocitySlider.setTooltip ("Velocity for clicks and the computer keyboard. MIDI notes keep their own velocity.");
    velocityAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.getParameters(), "velocity", velocitySlider);

    for (auto* c : std::initializer_list<juce::Component*> { &saveButton, &loadButton, &velocitySlider })
    {
        c->setWantsKeyboardFocus (false);
        addAndMakeVisible (*c);
    }

    helpLabel.setText ("Play: click a pad, keys Q W E R / A S D F (click the window first), or MIDI notes C1 to G1.",
                       juce::dontSendNotification);
    helpLabel.setJustificationType (juce::Justification::centred);
    helpLabel.setColour (juce::Label::textColourId, getLookAndFeel().findColour (juce::Label::textColourId).withAlpha (0.6f));
    addAndMakeVisible (helpLabel);

    for (int i = 0; i < NzChordzProcessor::numPads; ++i)
        addAndMakeVisible (pads.add (new PadComponent (processor, i, juce::String::charToString ((juce::juce_wchar) padKeys[i]))));

    setWantsKeyboardFocus (true);

    setResizable (true, true);
    setResizeLimits (baseWidth * 3 / 4, baseHeight * 3 / 4, baseWidth * 2, baseHeight * 2);
    getConstrainer()->setFixedAspectRatio ((double) baseWidth / baseHeight);

    const int w = processor.editorWidth.load(), h = processor.editorHeight.load();
    setSize (w > 0 ? w : baseWidth, h > 0 ? h : baseHeight);

    updatePresetLabel();
    lastChordsVersion = processor.getChordsVersion();
    startTimerHz (30);
}

NzChordzEditor::~NzChordzEditor()
{
    stopTimer();
    processor.releaseAllHeld (NzChordzProcessor::keyboard);
    processor.releaseAllHeld (NzChordzProcessor::mouse);
}

void NzChordzEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void NzChordzEditor::resized()
{
    processor.editorWidth.store (getWidth());
    processor.editorHeight.store (getHeight());

    const float scale = (float) getWidth() / baseWidth;
    auto area = getLocalBounds().reduced (juce::roundToInt (10 * scale));

    auto header = area.removeFromTop (juce::roundToInt (headerHeight * scale)).reduced (0, juce::roundToInt (10 * scale));
    titleLabel.setFont (juce::FontOptions (24.0f * scale, juce::Font::bold));
    titleLabel.setBounds (header.removeFromLeft (juce::roundToInt (130 * scale)));
    saveButton.setBounds (header.removeFromLeft (juce::roundToInt (70 * scale)));
    header.removeFromLeft (juce::roundToInt (6 * scale));
    loadButton.setBounds (header.removeFromLeft (juce::roundToInt (70 * scale)));
    header.removeFromLeft (juce::roundToInt (10 * scale));
    velocitySlider.setBounds (header.removeFromRight (juce::roundToInt (190 * scale)));
    velocityLabel.setBounds (header.removeFromRight (juce::roundToInt (70 * scale)));
    presetLabel.setBounds (header);

    helpLabel.setBounds (area.removeFromBottom (juce::roundToInt (footerHeight * scale)));

    constexpr int cols = 4, rows = 2;
    const int cellW = area.getWidth() / cols, cellH = area.getHeight() / rows;
    for (int i = 0; i < pads.size(); ++i)
        pads[i]->setBounds (area.getX() + (i % cols) * cellW, area.getY() + (i / cols) * cellH, cellW, cellH);
}

void NzChordzEditor::visibilityChanged()
{
    if (isShowing())
        grabKeyboardFocus();
}

void NzChordzEditor::mouseDown (const juce::MouseEvent&)
{
    grabKeyboardFocus();
}

bool NzChordzEditor::keyPressed (const juce::KeyPress& key)
{
    // Leave shortcuts with Cmd, Ctrl or Option to the host.
    if (key.getModifiers().isCommandDown() || key.getModifiers().isCtrlDown() || key.getModifiers().isAltDown())
        return false;

    const int pad = padForKey (key.getTextCharacter());
    if (pad < 0)
        return false; // space, arrows and the rest go on to Studio Pro

    if (! keyHeld[(size_t) pad]) // ignore key repeat
    {
        keyHeld[(size_t) pad] = true;
        processor.setPadHeld (pad, NzChordzProcessor::keyboard, true);
    }
    return true;
}

bool NzChordzEditor::keyStateChanged (bool)
{
    updateKeyboardHolds();
    return false;
}

void NzChordzEditor::updateKeyboardHolds()
{
    for (int i = 0; i < NzChordzProcessor::numPads; ++i)
    {
        if (! keyHeld[(size_t) i])
            continue;

        const auto lower = (int) padKeys[i];
        const auto upper = (int) juce::CharacterFunctions::toUpperCase ((juce::juce_wchar) padKeys[i]);
        if (! juce::KeyPress::isKeyCurrentlyDown (lower) && ! juce::KeyPress::isKeyCurrentlyDown (upper))
        {
            keyHeld[(size_t) i] = false;
            processor.setPadHeld (i, NzChordzProcessor::keyboard, false);
        }
    }
}

void NzChordzEditor::focusLost (FocusChangeType)
{
    // If the window loses focus while a key is down, its key-up never arrives.
    keyHeld = {};
    processor.releaseAllHeld (NzChordzProcessor::keyboard);
}

void NzChordzEditor::timerCallback()
{
    updateKeyboardHolds(); // fallback in case a key-up was swallowed by the host

    for (int i = 0; i < pads.size(); ++i)
        pads[i]->setLit (processor.isPadSounding (i));

    const int version = processor.getChordsVersion();
    if (version != lastChordsVersion)
    {
        lastChordsVersion = version;
        for (auto* pad : pads)
            pad->refreshFromProcessor();
        updatePresetLabel();
    }
}

void NzChordzEditor::updatePresetLabel()
{
    const auto name = processor.getPresetName();
    presetLabel.setText (name.isEmpty() ? "No preset" : "Preset: " + name, juce::dontSendNotification);
}

void NzChordzEditor::savePreset()
{
    auto folder = NzChordzProcessor::defaultPresetFolder();
    folder.createDirectory();

    const auto name = processor.getPresetName();
    chooser = std::make_unique<juce::FileChooser> ("Save chord preset",
                                                   folder.getChildFile ((name.isEmpty() ? "My chords" : name) + NzChordzProcessor::presetExtension),
                                                   juce::String ("*") + NzChordzProcessor::presetExtension);

    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
                          {
                              auto file = fc.getResult();
                              if (file == juce::File())
                                  return;

                              file = file.withFileExtension (NzChordzProcessor::presetExtension);
                              if (! processor.savePresetFile (file))
                                  juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "NzChordz",
                                                                          "Couldn't save the preset to\n" + file.getFullPathName());
                              grabKeyboardFocus();
                          });
}

void NzChordzEditor::loadPreset()
{
    auto folder = NzChordzProcessor::defaultPresetFolder();
    folder.createDirectory();

    chooser = std::make_unique<juce::FileChooser> ("Load chord preset", folder,
                                                   juce::String ("*") + NzChordzProcessor::presetExtension);

    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto file = fc.getResult();
                              if (file == juce::File())
                                  return;

                              if (! processor.loadPresetFile (file))
                                  juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "NzChordz",
                                                                          "That file isn't an NzChordz preset:\n" + file.getFullPathName());
                              grabKeyboardFocus();
                          });
}
