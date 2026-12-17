#pragma once

#include <array>
#include <string>
#include <vector>

// A chord as the user describes it: root, quality, inversion and octave.
// Plain C++ with no JUCE, so the music theory can be tested on its own.
namespace nz
{

enum class Quality
{
    Major, Minor, Dim, Aug, Sus2, Sus4,
    Six, Minor6, Seven, Major7, Minor7, HalfDim7, Dim7, MinorMajor7,
    Add9, MinorAdd9, Nine, Major9, Minor9
};

constexpr int numQualities = 19;

struct QualityInfo
{
    Quality quality;
    const char* id;        // stable name used in saved state and presets
    const char* suffix;    // what follows the root in the chord name: "m7", "maj9"...
    const char* label;     // what the menu shows
    std::vector<int> intervals; // semitones above the root, lowest first
};

const std::array<QualityInfo, numQualities>& allQualities();
const QualityInfo& infoFor (Quality q);
bool qualityFromId (const std::string& id, Quality& out);

// Note names as they read on a lead sheet: sharps for C# and F#, flats for the rest.
const char* rootName (int root);

constexpr int minOctave = 0;
constexpr int maxOctave = 6;

struct Chord
{
    int root = 0;                     // 0 = C ... 11 = B
    Quality quality = Quality::Major;
    int inversion = 0;                // 0 = root position, 1 = first inversion...
    int octave = 3;                   // octave of the root before inverting, Studio Pro naming (C3 = MIDI 60)

    int numNotes() const;             // also the number of possible inversions
    std::vector<int> midiNotes() const; // sorted low to high, clamped to 0..127
    std::string name() const;         // "Fmaj7", "Gm7", "C/E"

    bool operator== (const Chord&) const = default;
};

// Studio Pro names MIDI 60 as C3.
int midiNoteFor (int root, int octave);
std::string midiNoteName (int midiNote);

} // namespace nz
