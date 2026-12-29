#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <atomic>
#include <cstdint>

namespace detector
{

enum class ScaleType : int
{
    Major = 0,
    Minor = 1,
    HarmonicMinor = 2,
    MelodicMinor = 3,
    Dorian = 4,
    Phrygian = 5,
    Lydian = 6,
    Mixolydian = 7,
    Locrian = 8,
    PentatonicMajor = 9,
    PentatonicMinor = 10,
    Blues = 11,
    MajorBlues = 12,
    // Arabic Maqams
    Hijaz = 13,
    Bayati = 14,
    Rast = 15,
    Nahawand = 16,
    Kurd = 17,
    Saba = 18,
    Sikah = 19,
    Ajam = 20,
    // Indian Hindustani Thaats (Ragas)
    Bilawal = 21,
    Yaman = 22,
    Khamaj = 23,
    Bhairav = 24,
    Bhairavi = 25,
    Kafi = 26,
    Asavari = 27,
    Todi = 28,
    Marwa = 29,
    Poorvi = 30
};

enum class ChordQuality : int
{
    Major     = 0,
    Minor     = 1,
    Maj7      = 2,
    Min7      = 3,
    Dom7      = 4,
    Sus4      = 5,
    Sus2      = 6,
    Dim       = 7,
    Maj9      = 8,
    Min9      = 9,
    Add9      = 10,
    SevenSus4 = 11,
    Aug        = 12,
    Min7b5     = 13,
    Sixth      = 14,
    MinorSixth = 15,
    Eleventh   = 16,
    MinorEleventh = 17,
    Thirteenth = 18,
    Maj13      = 19,
    Dom7Sharp9 = 20,
    Dom7Flat9  = 21
};

inline juce::String chordQualitySuffix(int q)
{
    switch (static_cast<ChordQuality>(q))
    {
        case ChordQuality::Major:         return "";
        case ChordQuality::Minor:         return "m";
        case ChordQuality::Maj7:          return "maj7";
        case ChordQuality::Min7:          return "m7";
        case ChordQuality::Dom7:          return "7";
        case ChordQuality::Sus4:          return "sus4";
        case ChordQuality::Sus2:          return "sus2";
        case ChordQuality::Dim:           return "dim";
        case ChordQuality::Maj9:          return "maj9";
        case ChordQuality::Min9:          return "m9";
        case ChordQuality::Add9:          return "add9";
        case ChordQuality::SevenSus4:     return "7sus4";
        case ChordQuality::Aug:           return "aug";
        case ChordQuality::Min7b5:        return "m7b5";
        case ChordQuality::Sixth:         return "6";
        case ChordQuality::MinorSixth:    return "m6";
        case ChordQuality::Eleventh:      return "11";
        case ChordQuality::MinorEleventh: return "m11";
        case ChordQuality::Thirteenth:    return "13";
        case ChordQuality::Maj13:         return "maj13";
        case ChordQuality::Dom7Sharp9:    return "7#9";
        case ChordQuality::Dom7Flat9:     return "7b9";
        default:                          return "";
    }
}

inline int getChordIntervals(int q, std::array<int, 5>& outIntervals) noexcept
{
    switch (static_cast<ChordQuality>(q))
    {
        case ChordQuality::Major:         outIntervals = { 0, 4, 7, 0, 0 }; return 3;
        case ChordQuality::Minor:         outIntervals = { 0, 3, 7, 0, 0 }; return 3;
        case ChordQuality::Maj7:          outIntervals = { 0, 4, 7, 11, 0 }; return 4;
        case ChordQuality::Min7:          outIntervals = { 0, 3, 7, 10, 0 }; return 4;
        case ChordQuality::Dom7:          outIntervals = { 0, 4, 7, 10, 0 }; return 4;
        case ChordQuality::Sus4:          outIntervals = { 0, 5, 7, 0, 0 }; return 3;
        case ChordQuality::Sus2:          outIntervals = { 0, 2, 7, 0, 0 }; return 3;
        case ChordQuality::Dim:           outIntervals = { 0, 3, 6, 0, 0 }; return 3;
        case ChordQuality::Maj9:          outIntervals = { 0, 4, 7, 11, 2 }; return 5;
        case ChordQuality::Min9:          outIntervals = { 0, 3, 7, 10, 2 }; return 5;
        case ChordQuality::Add9:          outIntervals = { 0, 4, 7, 2, 0 }; return 4;
        case ChordQuality::SevenSus4:     outIntervals = { 0, 5, 7, 10, 0 }; return 4;
        case ChordQuality::Aug:           outIntervals = { 0, 4, 8, 0, 0 }; return 3;
        case ChordQuality::Min7b5:        outIntervals = { 0, 3, 6, 10, 0 }; return 4;
        case ChordQuality::Sixth:         outIntervals = { 0, 4, 7, 9, 0 }; return 4;
        case ChordQuality::MinorSixth:    outIntervals = { 0, 3, 7, 9, 0 }; return 4;
        case ChordQuality::Eleventh:      outIntervals = { 0, 4, 7, 10, 5 }; return 5;
        case ChordQuality::MinorEleventh: outIntervals = { 0, 3, 7, 10, 5 }; return 5;
        case ChordQuality::Thirteenth:    outIntervals = { 0, 4, 10, 2, 9 }; return 5;
        case ChordQuality::Maj13:         outIntervals = { 0, 4, 11, 2, 9 }; return 5;
        case ChordQuality::Dom7Sharp9:    outIntervals = { 0, 4, 7, 10, 3 }; return 5;
        case ChordQuality::Dom7Flat9:     outIntervals = { 0, 4, 7, 10, 1 }; return 5;
        default:                          outIntervals = { 0, 4, 7, 0, 0 }; return 3;
    }
}

inline juce::String formatChordName(int rootNote, int quality, int bassNote, const juce::StringArray& noteNames)
{
    if (rootNote < 0 || rootNote >= 12)
        return {};
    juce::String s = noteNames[rootNote] + chordQualitySuffix(quality);
    if (bassNote >= 0 && bassNote < 12 && bassNote != rootNote)
        s += "/" + noteNames[bassNote];
    return s;
}

inline juce::String toRomanNumeral(int chordRoot, int chordQuality, int scaleRoot)
{
    if (chordRoot < 0 || chordRoot >= 12 || scaleRoot < 0 || scaleRoot >= 12)
        return {};

    static constexpr const char* kUpper[12] = {
        "I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII"
    };
    static constexpr const char* kLower[12] = {
        "i", "bii", "ii", "biii", "iii", "iv", "#iv", "v", "bvi", "vi", "bvii", "vii"
    };

    const int deg = (chordRoot - scaleRoot + 12) % 12;
    const auto q = static_cast<ChordQuality>(chordQuality);
    const bool isMinorFamily = (q == ChordQuality::Minor || q == ChordQuality::Min7
                                || q == ChordQuality::Min9 || q == ChordQuality::MinorSixth
                                || q == ChordQuality::MinorEleventh || q == ChordQuality::Dim
                                || q == ChordQuality::Min7b5);

    juce::String rn = isMinorFamily ? kLower[deg] : kUpper[deg];
    if (q == ChordQuality::Dim)
        rn += "o";
    else if (q == ChordQuality::Min7b5)
        rn += "o7";
    else if (q == ChordQuality::Aug)
        rn += "+";
    else if (q == ChordQuality::Maj7 || q == ChordQuality::Maj9 || q == ChordQuality::Maj13)
        rn += "M7";
    else if (q == ChordQuality::Dom7 || q == ChordQuality::SevenSus4
             || q == ChordQuality::Eleventh || q == ChordQuality::Thirteenth
             || q == ChordQuality::Dom7Sharp9 || q == ChordQuality::Dom7Flat9)
        rn += "7";
    return rn;
}

inline juce::String scaleTypeToString(int scaleIdx)
{
    switch (static_cast<ScaleType>(scaleIdx))
    {
        case ScaleType::Major:           return "Major";
        case ScaleType::Minor:           return "Minor";
        case ScaleType::HarmonicMinor:   return "Harmonic Minor";
        case ScaleType::MelodicMinor:    return "Melodic Minor";
        case ScaleType::Dorian:          return "Dorian";
        case ScaleType::Phrygian:        return "Phrygian";
        case ScaleType::Lydian:          return "Lydian";
        case ScaleType::Mixolydian:      return "Mixolydian";
        case ScaleType::Locrian:         return "Locrian";
        case ScaleType::PentatonicMajor: return "Major Pentatonic";
        case ScaleType::PentatonicMinor: return "Minor Pentatonic";
        case ScaleType::Blues:           return "Minor Blues";
        case ScaleType::MajorBlues:      return "Major Blues";
        case ScaleType::Hijaz:           return "Maqam Hijaz";
        case ScaleType::Bayati:          return "Maqam Bayati";
        case ScaleType::Rast:            return "Maqam Rast";
        case ScaleType::Nahawand:        return "Maqam Nahawand";
        case ScaleType::Kurd:            return "Maqam Kurd";
        case ScaleType::Saba:            return "Maqam Saba";
        case ScaleType::Sikah:           return "Maqam Sikah";
        case ScaleType::Ajam:            return "Maqam Ajam";
        case ScaleType::Bilawal:         return "Raga Bilawal";
        case ScaleType::Yaman:           return "Raga Yaman";
        case ScaleType::Khamaj:          return "Raga Khamaj";
        case ScaleType::Bhairav:         return "Raga Bhairav";
        case ScaleType::Bhairavi:        return "Raga Bhairavi";
        case ScaleType::Kafi:            return "Raga Kafi";
        case ScaleType::Asavari:         return "Raga Asavari";
        case ScaleType::Todi:            return "Raga Todi";
        case ScaleType::Marwa:           return "Raga Marwa";
        case ScaleType::Poorvi:          return "Raga Poorvi";
        default:                         return "Major";
    }
}

inline std::pair<int, int> computeParentRootScale(int rootNote, int scaleType) noexcept
{
    if (rootNote < 0 || rootNote >= 12)
        return { -1, 0 };

    switch (static_cast<ScaleType>(scaleType))
    {
        case ScaleType::Major:
        case ScaleType::PentatonicMajor:
        case ScaleType::MajorBlues:
        case ScaleType::Ajam:
        case ScaleType::Bilawal:
            return { rootNote, 0 };

        case ScaleType::Minor:
        case ScaleType::HarmonicMinor:
        case ScaleType::MelodicMinor:
        case ScaleType::PentatonicMinor:
        case ScaleType::Blues:
        case ScaleType::Nahawand:
        case ScaleType::Asavari:
            return { rootNote, 1 };

        case ScaleType::Dorian:
        case ScaleType::Kafi:
            return { (rootNote + 7) % 12, 1 }; // e.g. D Dorian -> A Minor (parent of C Major)

        case ScaleType::Phrygian:
        case ScaleType::Kurd:
        case ScaleType::Bhairavi:
            return { (rootNote + 5) % 12, 1 }; // e.g. E Phrygian -> A Minor

        case ScaleType::Lydian:
        case ScaleType::Yaman:
            return { (rootNote + 7) % 12, 0 }; // e.g. F Lydian -> C Major

        case ScaleType::Mixolydian:
        case ScaleType::Khamaj:
            return { (rootNote + 5) % 12, 0 }; // e.g. G Mixolydian -> C Major

        case ScaleType::Locrian:
            return { (rootNote + 10) % 12, 1 }; // e.g. B Locrian -> A Minor

        case ScaleType::Hijaz:
            return { (rootNote + 5) % 12, 1 }; // 5th mode of Harmonic Minor (e.g. G Hijaz -> C Minor)

        case ScaleType::Bayati:
        case ScaleType::Saba:
        case ScaleType::Sikah:
        case ScaleType::Todi:
            return { rootNote, 1 }; // Parallel Minor

        case ScaleType::Rast:
        case ScaleType::Bhairav:
        case ScaleType::Marwa:
        case ScaleType::Poorvi:
            return { rootNote, 0 }; // Parallel Major

        default:
            return { rootNote, 0 };
    }
}

inline std::array<bool, 12> buildScaleNoteMask(int rootNote, int scaleType) noexcept
{
    std::array<bool, 12> mask {};
    if (rootNote < 0 || rootNote >= 12)
        return mask;

    auto setNotes = [&](std::initializer_list<int> intervals)
    {
        for (int iv : intervals)
            mask[static_cast<size_t>((rootNote + iv) % 12)] = true;
    };

    switch (static_cast<ScaleType>(scaleType))
    {
        case ScaleType::Major:           setNotes({ 0, 2, 4, 5, 7, 9, 11 }); break;
        case ScaleType::Minor:           setNotes({ 0, 2, 3, 5, 7, 8, 10 }); break;
        case ScaleType::HarmonicMinor:   setNotes({ 0, 2, 3, 5, 7, 8, 11 }); break;
        case ScaleType::MelodicMinor:    setNotes({ 0, 2, 3, 5, 7, 9, 11 }); break;
        case ScaleType::Dorian:          setNotes({ 0, 2, 3, 5, 7, 9, 10 }); break;
        case ScaleType::Phrygian:        setNotes({ 0, 1, 3, 5, 7, 8, 10 }); break;
        case ScaleType::Lydian:          setNotes({ 0, 2, 4, 6, 7, 9, 11 }); break;
        case ScaleType::Mixolydian:      setNotes({ 0, 2, 4, 5, 7, 9, 10 }); break;
        case ScaleType::Locrian:         setNotes({ 0, 1, 3, 5, 6, 8, 10 }); break;
        case ScaleType::PentatonicMajor: setNotes({ 0, 2, 4, 7, 9 }); break;
        case ScaleType::PentatonicMinor: setNotes({ 0, 3, 5, 7, 10 }); break;
        case ScaleType::Blues:           setNotes({ 0, 3, 5, 6, 7, 10 }); break;
        case ScaleType::MajorBlues:      setNotes({ 0, 2, 3, 4, 7, 9 }); break;
        case ScaleType::Hijaz:           setNotes({ 0, 1, 4, 5, 7, 8, 10 }); break;
        case ScaleType::Bayati:          setNotes({ 0, 1, 2, 3, 5, 7, 8, 10 }); break;
        case ScaleType::Rast:            setNotes({ 0, 2, 3, 4, 5, 7, 9, 10 }); break;
        case ScaleType::Nahawand:        setNotes({ 0, 2, 3, 5, 7, 8, 11 }); break;
        case ScaleType::Kurd:            setNotes({ 0, 1, 3, 5, 7, 8, 10 }); break;
        case ScaleType::Saba:            setNotes({ 0, 1, 2, 3, 4, 7, 8, 10 }); break;
        case ScaleType::Sikah:           setNotes({ 0, 1, 3, 5, 7, 8, 10 }); break;
        case ScaleType::Ajam:            setNotes({ 0, 2, 4, 5, 7, 9, 11 }); break;
        case ScaleType::Bilawal:         setNotes({ 0, 2, 4, 5, 7, 9, 11 }); break;
        case ScaleType::Yaman:           setNotes({ 0, 2, 4, 6, 7, 9, 11 }); break;
        case ScaleType::Khamaj:          setNotes({ 0, 2, 4, 5, 7, 9, 10 }); break;
        case ScaleType::Bhairav:         setNotes({ 0, 1, 4, 5, 7, 8, 11 }); break;
        case ScaleType::Bhairavi:        setNotes({ 0, 1, 3, 5, 7, 8, 10 }); break;
        case ScaleType::Kafi:            setNotes({ 0, 2, 3, 5, 7, 9, 10 }); break;
        case ScaleType::Asavari:         setNotes({ 0, 2, 3, 5, 7, 8, 10 }); break;
        case ScaleType::Todi:            setNotes({ 0, 1, 3, 6, 7, 8, 11 }); break;
        case ScaleType::Marwa:           setNotes({ 0, 1, 4, 6, 7, 9, 11 }); break;
        case ScaleType::Poorvi:          setNotes({ 0, 1, 4, 6, 7, 8, 11 }); break;
        default:                         setNotes({ 0, 2, 4, 5, 7, 9, 11 }); break;
    }

    return mask;
}

struct DiatonicChordInfo
{
    int rootNote { -1 };
    int quality  { 0 };
    int bassNote { -1 };
    juce::String roman;
};

// Build diatonic chords (I..VII) for any of the 31 scales.
// variationMode: 0 = Triad, 1 = 7th, 2 = 9th, 3 = 1st Inv, 4 = 2nd Inv
inline std::vector<DiatonicChordInfo> buildDiatonicScaleChords(int scaleRoot, int scaleType, int variationMode)
{
    std::vector<DiatonicChordInfo> out;
    if (scaleRoot < 0 || scaleRoot >= 12)
        return out;

    const auto mask = buildScaleNoteMask(scaleRoot, scaleType);
    std::vector<int> pcs;
    pcs.reserve(8);
    for (int off = 0; off < 12; ++off)
    {
        const int pc = (scaleRoot + off) % 12;
        if (mask[static_cast<size_t>(pc)])
            pcs.push_back(pc);
    }
    const int n = static_cast<int>(pcs.size());
    if (n < 3)
        return out;

    const int maxChords = std::min(7, n);
    out.reserve(static_cast<size_t>(maxChords));
    for (int i = 0; i < maxChords; ++i)
    {
        const int rPc = pcs[static_cast<size_t>(i)];
        const int tPc = pcs[static_cast<size_t>((i + 2) % n)];
        const int fPc = pcs[static_cast<size_t>((i + 4) % n)];
        const int sPc = pcs[static_cast<size_t>((i + 6) % n)];

        const int iv3 = (tPc - rPc + 12) % 12;
        const int iv5 = (fPc - rPc + 12) % 12;
        const int iv7 = (sPc - rPc + 12) % 12;

        int q = static_cast<int>(ChordQuality::Major);
        if (iv3 == 3 && iv5 == 6)
            q = (variationMode == 1 || variationMode == 2) ? static_cast<int>(ChordQuality::Min7b5)
                                                           : static_cast<int>(ChordQuality::Dim);
        else if (iv3 == 3)
        {
            if (variationMode == 2)      q = static_cast<int>(ChordQuality::Min9);
            else if (variationMode == 1) q = static_cast<int>(ChordQuality::Min7);
            else                         q = static_cast<int>(ChordQuality::Minor);
        }
        else if (iv3 == 4 && iv5 == 8)
            q = static_cast<int>(ChordQuality::Aug);
        else if (iv3 == 4)
        {
            if (variationMode == 2)      q = (iv7 == 10) ? static_cast<int>(ChordQuality::Dom7) : static_cast<int>(ChordQuality::Maj9);
            else if (variationMode == 1) q = (iv7 == 10) ? static_cast<int>(ChordQuality::Dom7) : static_cast<int>(ChordQuality::Maj7);
            else                         q = static_cast<int>(ChordQuality::Major);
        }
        else if (iv3 == 5)
            q = (variationMode == 1) ? static_cast<int>(ChordQuality::SevenSus4) : static_cast<int>(ChordQuality::Sus4);
        else if (iv3 == 2)
            q = static_cast<int>(ChordQuality::Sus2);

        int bass = -1;
        if (variationMode == 3)      bass = tPc; // 1st inversion
        else if (variationMode == 4) bass = fPc; // 2nd inversion

        out.push_back({ rPc, q, bass, toRomanNumeral(rPc, q, scaleRoot) });
    }
    return out;
}

// Compute the exact Relative Major / Minor scale for any of the 31 scales
inline std::pair<int, int> computeRelativeScale(int scaleRoot, int scaleType) noexcept
{
    if (scaleRoot < 0 || scaleRoot >= 12)
        return { -1, 0 };

    if (scaleType == static_cast<int>(ScaleType::PentatonicMajor))
        return { (scaleRoot + 9) % 12, static_cast<int>(ScaleType::PentatonicMinor) };
    if (scaleType == static_cast<int>(ScaleType::PentatonicMinor))
        return { (scaleRoot + 3) % 12, static_cast<int>(ScaleType::PentatonicMajor) };

    const bool isMajorFamily = (scaleType == static_cast<int>(ScaleType::Major)
                             || scaleType == static_cast<int>(ScaleType::Lydian)
                             || scaleType == static_cast<int>(ScaleType::Mixolydian)
                             || scaleType == static_cast<int>(ScaleType::MajorBlues)
                             || scaleType == static_cast<int>(ScaleType::Bilawal)
                             || scaleType == static_cast<int>(ScaleType::Yaman)
                             || scaleType == static_cast<int>(ScaleType::Khamaj)
                             || scaleType == static_cast<int>(ScaleType::Ajam));
    if (isMajorFamily)
        return { (scaleRoot + 9) % 12, static_cast<int>(ScaleType::Minor) };

    const bool isMinorFamily = (scaleType == static_cast<int>(ScaleType::Minor)
                             || scaleType == static_cast<int>(ScaleType::HarmonicMinor)
                             || scaleType == static_cast<int>(ScaleType::MelodicMinor)
                             || scaleType == static_cast<int>(ScaleType::Dorian)
                             || scaleType == static_cast<int>(ScaleType::Phrygian)
                             || scaleType == static_cast<int>(ScaleType::Locrian)
                             || scaleType == static_cast<int>(ScaleType::Blues)
                             || scaleType == static_cast<int>(ScaleType::Asavari)
                             || scaleType == static_cast<int>(ScaleType::Kafi)
                             || scaleType == static_cast<int>(ScaleType::Bhairavi)
                             || scaleType == static_cast<int>(ScaleType::Nahawand)
                             || scaleType == static_cast<int>(ScaleType::Kurd));
    if (isMinorFamily)
        return { (scaleRoot + 3) % 12, static_cast<int>(ScaleType::Major) };

    const auto parent = computeParentRootScale(scaleRoot, scaleType);
    if (parent.second == static_cast<int>(ScaleType::Major))
        return { (parent.first + 9) % 12, static_cast<int>(ScaleType::Minor) };
    return { (parent.first + 3) % 12, static_cast<int>(ScaleType::Major) };
}

// Build 7 accurate Relative, Secondary-Dominant & Modal-Interchange Chords for the active key
inline std::vector<DiatonicChordInfo> buildRelativeScaleChords(int scaleRoot, int scaleType, int variationMode)
{
    std::vector<DiatonicChordInfo> out;
    if (scaleRoot < 0 || scaleRoot >= 12)
        return out;

    const auto rel = computeRelativeScale(scaleRoot, scaleType);
    const bool isMajorCtx = (rel.second == static_cast<int>(ScaleType::Minor));

    struct RelSpec { int semi; int qTriad; int q7th; int q9th; const char* roman; };
    static constexpr RelSpec kMajorRel[7] = {
        { 9,  static_cast<int>(ChordQuality::Minor), static_cast<int>(ChordQuality::Min7), static_cast<int>(ChordQuality::Min9), "vi (rel)" },
        { 4,  static_cast<int>(ChordQuality::Major), static_cast<int>(ChordQuality::Dom7), static_cast<int>(ChordQuality::Dom7), "V/vi"     },
        { 10, static_cast<int>(ChordQuality::Major), static_cast<int>(ChordQuality::Maj7), static_cast<int>(ChordQuality::Maj9), "bVII"     },
        { 5,  static_cast<int>(ChordQuality::Minor), static_cast<int>(ChordQuality::Min7), static_cast<int>(ChordQuality::Min9), "iv"       },
        { 8,  static_cast<int>(ChordQuality::Major), static_cast<int>(ChordQuality::Maj7), static_cast<int>(ChordQuality::Maj9), "bVI"      },
        { 3,  static_cast<int>(ChordQuality::Major), static_cast<int>(ChordQuality::Maj7), static_cast<int>(ChordQuality::Maj9), "bIII"     },
        { 2,  static_cast<int>(ChordQuality::Major), static_cast<int>(ChordQuality::Dom7), static_cast<int>(ChordQuality::Dom7), "V/V"      }
    };
    static constexpr RelSpec kMinorRel[7] = {
        { 3,  static_cast<int>(ChordQuality::Major), static_cast<int>(ChordQuality::Maj7),   static_cast<int>(ChordQuality::Maj9),   "III (rel)" },
        { 10, static_cast<int>(ChordQuality::Major), static_cast<int>(ChordQuality::Dom7),   static_cast<int>(ChordQuality::Dom7),   "V/III"     },
        { 5,  static_cast<int>(ChordQuality::Major), static_cast<int>(ChordQuality::Dom7),   static_cast<int>(ChordQuality::Dom7),   "IV (dor)"  },
        { 7,  static_cast<int>(ChordQuality::Major), static_cast<int>(ChordQuality::Dom7),   static_cast<int>(ChordQuality::Dom7),   "V (harm)"  },
        { 2,  static_cast<int>(ChordQuality::Dim),   static_cast<int>(ChordQuality::Min7b5), static_cast<int>(ChordQuality::Min7b5), "ii°"       },
        { 1,  static_cast<int>(ChordQuality::Major), static_cast<int>(ChordQuality::Maj7),   static_cast<int>(ChordQuality::Maj9),   "bII"       },
        { 0,  static_cast<int>(ChordQuality::Major), static_cast<int>(ChordQuality::Maj7),   static_cast<int>(ChordQuality::Maj9),   "I (pic)"   }
    };

    const auto* specs = isMajorCtx ? kMajorRel : kMinorRel;
    out.reserve(7);
    for (int i = 0; i < 7; ++i)
    {
        const int rPc = (scaleRoot + specs[i].semi) % 12;
        int q = specs[i].qTriad;
        if (variationMode == 1)      q = specs[i].q7th;
        else if (variationMode == 2) q = specs[i].q9th;

        int bass = -1;
        if (variationMode == 3 || variationMode == 4)
        {
            std::array<int, 5> iv {};
            const int cnt = getChordIntervals(q, iv);
            if (variationMode == 3 && cnt >= 2) bass = (rPc + iv[1]) % 12;
            if (variationMode == 4 && cnt >= 3) bass = (rPc + iv[2]) % 12;
        }

        out.push_back({ rPc, q, bass, juce::String(specs[i].roman) });
    }
    return out;
}

struct RankedScaleSlot
{
    std::atomic<int> rootNote    { -1 };
    std::atomic<int> scaleType   { 0 };
    std::atomic<int> matchedNotes{ 0 };
    std::atomic<int> totalNotes  { 0 };
};

struct DetectedChordSlot
{
    std::atomic<int> rootNote { -1 };
    std::atomic<int> quality  { 0 };
    std::atomic<int> bassNote { -1 };
};

struct CapturedMidiNote
{
    int midiNote { 60 };
    int velocity { 100 };
    double startSec { 0.0 };
    double endSec { 0.25 };
};

struct DetectorTelemetry
{
    static constexpr int kNumSpectrumBands = 24;
    static constexpr int kMaxRankedScales  = 4;
    static constexpr int kMaxChordSlots    = 32;

    std::atomic<float> inputRmsDbL       { -60.0f };
    std::atomic<float> inputRmsDbR       { -60.0f };
    std::atomic<float> inputPeakDb       { -60.0f };
    std::atomic<float> inputPeakHoldDb   { -60.0f };
    std::atomic<bool>  isStereo          { true };
    std::atomic<bool>  isAudioActive     { false };

    std::atomic<int>      detectedSingleMidiNote  { -1 };
    std::atomic<float>    detectedSingleNoteCents { 0.0f };
    std::atomic<float>    detectedSingleNoteConf  { 0.0f };

    std::atomic<int>      detectedRootNote    { -1 };
    std::atomic<int>      detectedScaleType   { 0 };
    std::atomic<int>      parentRootNote      { -1 };
    std::atomic<int>      parentScaleType     { 0 };
    std::atomic<float>    confidencePercent   { 0.0f };
    std::atomic<float>    tonalityScore       { 0.0f };
    std::atomic<float>    tuningOffsetCents   { 0.0f };
    std::atomic<bool>     isLowTonalContent   { false };
    std::atomic<bool>     isAnalyzing         { false };
    std::atomic<bool>     isManualCapturing   { false };
    std::atomic<float>    manualProgress      { 0.0f };
    std::atomic<uint16_t> scaleNoteMask       { 0 };
    std::atomic<uint32_t> resultGeneration    { 0 };
    std::atomic<uint32_t> chordGeneration     { 0 };
    std::atomic<int>      chordCount          { 0 };

    std::array<RankedScaleSlot, kMaxRankedScales> topScales {};
    std::array<DetectedChordSlot, kMaxChordSlots> chordHistory {};

    std::array<std::atomic<float>, kNumSpectrumBands> spectrumBands {};
    std::array<std::atomic<float>, 12> chromaEnergy {};

    DetectorTelemetry()
    {
        for (auto& b : spectrumBands) b.store(0.0f, std::memory_order_relaxed);
        for (auto& c : chromaEnergy)  c.store(0.0f, std::memory_order_relaxed);
    }
};

} // namespace detector
