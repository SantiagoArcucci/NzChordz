#include "Chord.h"

#include <algorithm>

namespace nz
{

const std::array<QualityInfo, numQualities>& allQualities()
{
    static const std::array<QualityInfo, numQualities> qualities {{
        { Quality::Major,       "maj",     "",        "maj",             { 0, 4, 7 } },
        { Quality::Minor,       "min",     "m",       "m",         { 0, 3, 7 } },
        { Quality::Dim,         "dim",     "dim",     "dim",  { 0, 3, 6 } },
        { Quality::Aug,         "aug",     "aug",     "aug",   { 0, 4, 8 } },
        { Quality::Sus2,        "sus2",    "sus2",    "sus2",              { 0, 2, 7 } },
        { Quality::Sus4,        "sus4",    "sus4",    "sus4",              { 0, 5, 7 } },
        { Quality::Six,         "6",       "6",       "6",                 { 0, 4, 7, 9 } },
        { Quality::Minor6,      "m6",      "m6",      "m6",                { 0, 3, 7, 9 } },
        { Quality::Seven,       "7",       "7",       "7",      { 0, 4, 7, 10 } },
        { Quality::Major7,      "maj7",    "maj7",    "maj7",              { 0, 4, 7, 11 } },
        { Quality::Minor7,      "m7",      "m7",      "m7",                { 0, 3, 7, 10 } },
        { Quality::HalfDim7,    "m7b5",    "m7b5",    "m7b5",   { 0, 3, 6, 10 } },
        { Quality::Dim7,        "dim7",    "dim7",    "dim7",              { 0, 3, 6, 9 } },
        { Quality::MinorMajor7, "mmaj7",   "m(maj7)", "m(maj7)",           { 0, 3, 7, 11 } },
        { Quality::Add9,        "add9",    "add9",    "add9",              { 0, 4, 7, 14 } },
        { Quality::MinorAdd9,   "madd9",   "m(add9)", "m(add9)",           { 0, 3, 7, 14 } },
        { Quality::Nine,        "9",       "9",       "9",      { 0, 4, 7, 10, 14 } },
        { Quality::Major9,      "maj9",    "maj9",    "maj9",              { 0, 4, 7, 11, 14 } },
        { Quality::Minor9,      "m9",      "m9",      "m9",                { 0, 3, 7, 10, 14 } },
    }};
    return qualities;
}

const QualityInfo& infoFor (Quality q)
{
    return allQualities()[(size_t) q];
}

bool qualityFromId (const std::string& id, Quality& out)
{
    for (const auto& info : allQualities())
    {
        if (id == info.id)
        {
            out = info.quality;
            return true;
        }
    }
    return false;
}

const char* rootName (int root)
{
    static const char* names[] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    return names[((root % 12) + 12) % 12];
}

int midiNoteFor (int root, int octave)
{
    return (octave + 2) * 12 + root;
}

std::string midiNoteName (int midiNote)
{
    return std::string (rootName (midiNote % 12)) + std::to_string (midiNote / 12 - 2);
}

int Chord::numNotes() const
{
    return (int) infoFor (quality).intervals.size();
}

std::vector<int> Chord::midiNotes() const
{
    const auto& intervals = infoFor (quality).intervals;
    const int base = midiNoteFor (root, octave);
    const int inv = std::clamp (inversion, 0, numNotes() - 1);

    // An inversion puts another chord note in the bass: C E G -> (1st) E G C
    // -> (2nd) G C E. Every note below the new bass goes up by octaves until
    // it's above it. (With a ninth in the bass, the root has to go up twice.)
    const int bass = intervals[(size_t) inv];
    std::vector<int> notes;
    for (int interval : intervals)
    {
        while (interval < bass)
            interval += 12;
        notes.push_back (base + interval);
    }

    std::sort (notes.begin(), notes.end());

    // Very high or low octaves can push notes outside MIDI: fold them back in
    // by octaves, so the chord keeps its pitch classes.
    for (auto& n : notes)
    {
        while (n > 127) n -= 12;
        while (n < 0)   n += 12;
    }

    std::sort (notes.begin(), notes.end());
    notes.erase (std::unique (notes.begin(), notes.end()), notes.end());
    return notes;
}

std::string Chord::name() const
{
    std::string result = std::string (rootName (root)) + infoFor (quality).suffix;

    const int inv = std::clamp (inversion, 0, numNotes() - 1);
    if (inv > 0)
    {
        // Slash chord: the bass note after inverting.
        const int bass = (root + infoFor (quality).intervals[(size_t) inv]) % 12;
        result += "/";
        result += rootName (bass);
    }
    return result;
}

} // namespace nz
