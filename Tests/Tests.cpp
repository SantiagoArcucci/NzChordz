// Engine tests for NzChordz, no DAW needed.
//   NzChordzTests                       run the tests
//   NzChordzTests --snapshot ui.png 2   render the editor to a PNG at 2x

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <iostream>

#include "../Source/Chord.h"
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

namespace
{
int failures = 0;
int checks = 0;

#define CHECK(cond) do { ++checks; if (! (cond)) { ++failures; std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; } } while (0)

template <typename T>
void checkEq (const T& actual, const T& expected, const char* what, int line)
{
    ++checks;
    if (! (actual == expected))
    {
        ++failures;
        std::cerr << "FAIL line " << line << "  " << what << "\n";
    }
}
#define CHECK_EQ(a, b) checkEq ((a), (b), #a " == " #b, __LINE__)

using Notes = std::vector<int>;

// ---- music theory ----

void testChords()
{
    using nz::Chord; using Q = nz::Quality;

    // Octave 3 is middle C (MIDI 60) in Studio Pro's naming.
    CHECK_EQ ((Chord { 0, Q::Major, 0, 3 }.midiNotes()), (Notes { 60, 64, 67 }));
    CHECK_EQ ((Chord { 5, Q::Major7, 0, 3 }.midiNotes()), (Notes { 65, 69, 72, 76 }));  // Fmaj7: F A C E
    CHECK_EQ ((Chord { 7, Q::Minor7, 0, 3 }.midiNotes()), (Notes { 67, 70, 74, 77 }));  // Gm7: G Bb D F
    CHECK_EQ ((Chord { 7, Q::Nine, 0, 2 }.midiNotes()), (Notes { 55, 59, 62, 65, 69 })); // G9: G B D F A

    // Inversions move the lowest notes up an octave.
    CHECK_EQ ((Chord { 0, Q::Major, 1, 3 }.midiNotes()), (Notes { 64, 67, 72 }));
    CHECK_EQ ((Chord { 0, Q::Major, 2, 3 }.midiNotes()), (Notes { 67, 72, 76 }));
    CHECK_EQ ((Chord { 5, Q::Major7, 3, 3 }.midiNotes()), (Notes { 76, 77, 81, 84 })); // E F A C
    // With the ninth in the bass, the root goes above it (G9/A: A B D F G).
    CHECK_EQ ((Chord { 7, Q::Nine, 4, 2 }.midiNotes()), (Notes { 69, 71, 74, 77, 79 }));
    CHECK_EQ ((Chord { 7, Q::Nine, 4, 2 }.name()), std::string ("G9/A"));
    CHECK_EQ ((Chord { 0, Q::Add9, 3, 3 }.midiNotes()), (Notes { 74, 76, 79, 84 })); // Cadd9/D

    // The name's bass is always the lowest note sent.
    for (const auto& q : nz::allQualities())
        for (int inv = 0; inv < (int) q.intervals.size(); ++inv)
        {
            const Chord c { 2, q.quality, inv, 3 };
            const auto name = c.name();
            const auto slash = name.find ('/');
            const std::string bass = slash == std::string::npos ? nz::rootName (c.root) : name.substr (slash + 1);
            CHECK_EQ (bass, std::string (nz::rootName (c.midiNotes().front() % 12)));
        }

    // An inversion past the chord's size is clamped to the last one.
    CHECK_EQ ((Chord { 0, Q::Major, 5, 3 }.midiNotes()), (Chord { 0, Q::Major, 2, 3 }.midiNotes()));

    // Names.
    CHECK_EQ ((Chord { 5, Q::Major7, 0, 3 }.name()), std::string ("Fmaj7"));
    CHECK_EQ ((Chord { 7, Q::Minor7, 0, 3 }.name()), std::string ("Gm7"));
    CHECK_EQ ((Chord { 10, Q::Nine, 0, 3 }.name()), std::string ("Bb9"));
    CHECK_EQ ((Chord { 0, Q::Major, 1, 3 }.name()), std::string ("C/E"));
    CHECK_EQ ((Chord { 9, Q::Minor7, 3, 3 }.name()), std::string ("Am7/G"));
    CHECK_EQ ((Chord { 1, Q::MinorMajor7, 0, 3 }.name()), std::string ("C#m(maj7)"));

    // Extreme octaves stay inside MIDI.
    for (const auto& q : nz::allQualities())
        for (int inv = 0; inv < 5; ++inv)
            for (int oct : { nz::minOctave, nz::maxOctave })
                for (int n : Chord { 11, q.quality, inv, oct }.midiNotes())
                    CHECK (n >= 0 && n <= 127);

    // Every quality round-trips through its saved id.
    for (const auto& q : nz::allQualities())
    {
        nz::Quality back = nz::Quality::Major;
        CHECK (nz::qualityFromId (q.id, back));
        CHECK (back == q.quality);
    }

    CHECK_EQ (nz::midiNoteName (60), std::string ("C3"));
    CHECK_EQ (nz::midiNoteName (36), std::string ("C1"));
}

// ---- processor ----

struct Event { bool on; int note; int velocity; int sample; };

std::vector<Event> run (NzChordzProcessor& p, juce::MidiBuffer midi, int numSamples = 512)
{
    juce::AudioBuffer<float> audio (2, numSamples);
    audio.clear();
    p.processBlock (audio, midi);

    std::vector<Event> events;
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        if (msg.isNoteOnOrOff())
            events.push_back ({ msg.isNoteOn(), msg.getNoteNumber(), msg.getVelocity(), m.samplePosition });
    }

    for (int ch = 0; ch < audio.getNumChannels(); ++ch)
        CHECK (audio.getMagnitude (ch, 0, numSamples) <= 0.0f); // never makes sound
    return events;
}

Notes notesOf (const std::vector<Event>& events, bool on)
{
    Notes n;
    for (const auto& e : events)
        if (e.on == on)
            n.push_back (e.note);
    std::sort (n.begin(), n.end());
    return n;
}

juce::MidiBuffer noteOn (int note, int velocity, int sample = 0)
{
    juce::MidiBuffer b;
    b.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) velocity), sample);
    return b;
}

juce::MidiBuffer noteOff (int note, int sample = 0)
{
    juce::MidiBuffer b;
    b.addEvent (juce::MidiMessage::noteOff (1, note), sample);
    return b;
}

void testMidiTrigger()
{
    NzChordzProcessor p;
    p.prepareToPlay (48000.0, 512);
    p.setChord (0, { 5, nz::Quality::Major7, 0, 3 }); // Fmaj7

    // C1 (36) plays pad 1, at the incoming note's position and velocity.
    auto ev = run (p, noteOn (36, 90, 100));
    CHECK_EQ (notesOf (ev, true), (Notes { 65, 69, 72, 76 }));
    CHECK (! ev.empty() && ev[0].velocity == 90 && ev[0].sample == 100);
    CHECK (p.isPadSounding (0));

    // Editing the chord while it's held must still stop the notes that started.
    p.setChord (0, { 0, nz::Quality::Major, 0, 3 });
    ev = run (p, noteOff (36, 10));
    CHECK_EQ (notesOf (ev, false), (Notes { 65, 69, 72, 76 }));
    CHECK (! p.isPadSounding (0));

    // Notes outside C1-G1 pass straight through.
    ev = run (p, noteOn (60, 80));
    CHECK_EQ (notesOf (ev, true), (Notes { 60 }));
    // G#1 (44) is not a pad.
    ev = run (p, noteOn (44, 80));
    CHECK_EQ (notesOf (ev, true), (Notes { 44 }));
}

void testSharedNotes()
{
    NzChordzProcessor p;
    p.prepareToPlay (48000.0, 512);
    p.setChord (0, { 0, nz::Quality::Major, 0, 3 }); // C E G
    p.setChord (1, { 9, nz::Quality::Minor, 0, 2 }); // A C E (57 60 64)

    auto ev = run (p, noteOn (36, 100));
    CHECK_EQ (notesOf (ev, true), (Notes { 60, 64, 67 }));

    // C and E are already sounding: only A starts.
    ev = run (p, noteOn (37, 100));
    CHECK_EQ (notesOf (ev, true), (Notes { 57 }));

    // Releasing C major stops G only; C and E belong to Am too.
    ev = run (p, noteOff (36));
    CHECK_EQ (notesOf (ev, false), (Notes { 67 }));

    ev = run (p, noteOff (37));
    CHECK_EQ (notesOf (ev, false), (Notes { 57, 60, 64 }));
}

void testUiTrigger()
{
    NzChordzProcessor p;
    p.prepareToPlay (48000.0, 512);
    p.setChord (4, { 7, nz::Quality::Minor7, 0, 3 }); // Gm7 on pad 5 (key A)
    p.getParameters().getParameter ("velocity")->setValueNotifyingHost (
        p.getParameters().getParameter ("velocity")->convertTo0to1 (77));

    p.setPadHeld (4, NzChordzProcessor::keyboard, true);
    auto ev = run (p, {});
    CHECK_EQ (notesOf (ev, true), (Notes { 67, 70, 74, 77 }));
    CHECK (! ev.empty() && ev[0].velocity == 77);

    // Still held: nothing new.
    CHECK (run (p, {}).empty());

    // Mouse and keyboard both hold it: it stops only when both let go.
    p.setPadHeld (4, NzChordzProcessor::mouse, true);
    p.setPadHeld (4, NzChordzProcessor::keyboard, false);
    CHECK (run (p, {}).empty());
    p.setPadHeld (4, NzChordzProcessor::mouse, false);
    ev = run (p, {});
    CHECK_EQ (notesOf (ev, false), (Notes { 67, 70, 74, 77 }));

    // All notes off from the host stops everything.
    p.setPadHeld (0, NzChordzProcessor::keyboard, true);
    run (p, {});
    p.releaseAllHeld (NzChordzProcessor::keyboard);
    juce::MidiBuffer allOff;
    allOff.addEvent (juce::MidiMessage::allNotesOff (1), 0);
    ev = run (p, allOff);
    CHECK_EQ (notesOf (ev, false), p.getChord (0).midiNotes());

    // All Notes Off while a key is held: notes stop at the message's
    // position and the pad stays silent until the key is released.
    p.setPadHeld (2, NzChordzProcessor::keyboard, true);
    run (p, {});
    juce::MidiBuffer lateOff;
    lateOff.addEvent (juce::MidiMessage::allNotesOff (1), 300);
    ev = run (p, lateOff);
    CHECK_EQ (notesOf (ev, true), Notes {});
    CHECK_EQ (notesOf (ev, false), p.getChord (2).midiNotes());
    CHECK (! ev.empty() && ev[0].sample == 300);
    CHECK (! p.isPadSounding (2));
    CHECK (run (p, {}).empty());
    p.setPadHeld (2, NzChordzProcessor::keyboard, false);
    CHECK (run (p, {}).empty());
    p.setPadHeld (2, NzChordzProcessor::keyboard, true);
    CHECK_EQ (notesOf (run (p, {}), true), p.getChord (2).midiNotes());
    p.setPadHeld (2, NzChordzProcessor::keyboard, false);
    run (p, {});

    // Release and press again between two blocks after All Notes Off:
    // the new press counts.
    p.setPadHeld (3, NzChordzProcessor::mouse, true);
    run (p, {});
    ev = run (p, allOff);
    CHECK_EQ (notesOf (ev, false), p.getChord (3).midiNotes());
    p.setPadHeld (3, NzChordzProcessor::mouse, false);
    p.setPadHeld (3, NzChordzProcessor::mouse, true);
    CHECK_EQ (notesOf (run (p, {}), true), p.getChord (3).midiNotes());
    p.setPadHeld (3, NzChordzProcessor::mouse, false);
    run (p, {});
}

void testKeyMapping()
{
    CHECK_EQ (NzChordzEditor::padForKey ('q'), 0);
    CHECK_EQ (NzChordzEditor::padForKey ('R'), 3);
    CHECK_EQ (NzChordzEditor::padForKey ('a'), 4);
    CHECK_EQ (NzChordzEditor::padForKey ('f'), 7);
    CHECK_EQ (NzChordzEditor::padForKey ('z'), -1);
    CHECK_EQ (NzChordzEditor::padForKey (' '), -1);
}

void testState()
{
    NzChordzProcessor a;
    a.setChord (2, { 7, nz::Quality::Minor7, 2, 4 });
    a.setChord (7, { 10, nz::Quality::Major9, 4, 1 });

    juce::MemoryBlock state;
    a.getStateInformation (state);

    NzChordzProcessor b;
    const int before = b.getChordsVersion();
    b.setStateInformation (state.getData(), (int) state.getSize());
    for (int i = 0; i < NzChordzProcessor::numPads; ++i)
        CHECK (b.getChord (i) == a.getChord (i));
    CHECK (b.getChordsVersion() != before); // the editor refreshes

    // Garbage doesn't crash or change anything.
    const char junk[] = "not a state";
    b.setStateInformation (junk, (int) sizeof (junk));
    CHECK (b.getChord (7) == a.getChord (7));
}

void testPresets()
{
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("NzChordzTests");
    dir.deleteRecursively();
    const auto file = dir.getChildFile ("Neo soul.nzchordz");

    NzChordzProcessor a;
    a.setChord (0, { 5, nz::Quality::Major7, 1, 3 });
    a.setChord (1, { 7, nz::Quality::Nine, 0, 2 });
    CHECK (a.savePresetFile (file));
    CHECK (file.existsAsFile());
    CHECK_EQ (a.getPresetName(), juce::String ("Neo soul"));

    NzChordzProcessor b;
    CHECK (b.loadPresetFile (file));
    for (int i = 0; i < NzChordzProcessor::numPads; ++i)
        CHECK (b.getChord (i) == a.getChord (i));
    CHECK_EQ (b.getPresetName(), juce::String ("Neo soul"));

    // The preset name is saved with the session.
    juce::MemoryBlock state;
    b.getStateInformation (state);
    NzChordzProcessor c;
    c.setStateInformation (state.getData(), (int) state.getSize());
    CHECK_EQ (c.getPresetName(), juce::String ("Neo soul"));

    // A file that isn't a preset is rejected and changes nothing.
    const auto bad = dir.getChildFile ("bad.nzchordz");
    bad.replaceWithText ("<SOMETHING/>");
    const auto keep = b.getChord (0);
    CHECK (! b.loadPresetFile (bad));
    CHECK (b.getChord (0) == keep);
    CHECK (! b.loadPresetFile (dir.getChildFile ("missing.nzchordz")));

    dir.deleteRecursively();
}

int snapshot (const juce::String& path, float scale)
{
    juce::ScopedJuceInitialiser_GUI gui;
    NzChordzProcessor p;
    p.setChord (5, { 9, nz::Quality::Minor7, 3, 2 });
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
    p.setPadHeld (1, NzChordzProcessor::mouse, true);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> audio (2, 64);
    p.processBlock (audio, midi);
    if (auto* e = dynamic_cast<juce::Timer*> (editor.get()))
        e->timerCallback();

    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, scale);
    juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (path);
    out.deleteFile();
    juce::FileOutputStream stream (out);
    juce::PNGImageFormat png;
    if (! stream.openedOk() || ! png.writeImageToStream (image, stream))
    {
        std::cerr << "Couldn't write " << path << "\n";
        return 1;
    }
    std::cout << "Wrote " << out.getFullPathName() << "\n";
    return 0;
}
} // namespace

int main (int argc, char** argv)
{
    if (argc >= 3 && juce::String (argv[1]) == "--snapshot")
        return snapshot (argv[2], argc >= 4 ? juce::String (argv[3]).getFloatValue() : 1.0f);

    juce::ScopedJuceInitialiser_GUI gui; // the editor's key mapping and FileChooser need it

    testChords();
    testMidiTrigger();
    testSharedNotes();
    testUiTrigger();
    testKeyMapping();
    testState();
    testPresets();

    std::cout << (checks - failures) << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
