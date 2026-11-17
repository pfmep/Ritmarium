#pragma once

// Ritmarijum: generator ritma vezan uz poziciju transporta (u četvrtinkama, PPQ).
// Bez JUCE-a i bez alokacija u process(), pa je siguran za audio thread.

#include "core/Rhythm.h"

#include <array>
#include <cstdint>
#include <vector>

namespace rit {

enum Role : int {
    Dum = 0,   // osnova: naglasak
    Tak,       // osnova: dob
    Slap,      // osnova: ukras
    Ghost,     // tihi ukrasi na praznim koracima osnove
    Temelj,    // poliritam: rijetki duboki udarci
    Kontra,    // poliritam: protunaglasci
    Tekstura,  // poliritam: gust, tih sloj
    NumRoles
};

inline bool isPolyRole(int r) { return r >= Temelj; }

struct LayerSettings {
    bool enabled = true;      // odmah (mute)
    int hits = 0;             // kvantizirano na granicu ciklusa
    int steps = 0;            // samo poliritmički slojevi; osnova koristi cyclePulses
    int rotation = 0;         // kvantizirano
    int note = 36;            // odmah
    int velocity = 100;       // odmah
    float probability = 1.f;  // odmah, 0..1
};

struct Settings {
    int cyclePulses = 7;          // duljina ciklusa u pulsevima (npr. 7 za 7/8)
    double pulseQuarters = 0.5;   // trajanje pulsa u četvrtinkama (0.5 = osminka)
    bool dumAksak = true;         // Dum na počecima aksak grupa umjesto Euklida
    int aksakVariant = 0;         // redoslijed grupa (0 = 2+2+3, 1 = 2+3+2, ...)
    std::uint32_t seed = 1;       // sjeme za vjerojatnosti
    std::array<LayerSettings, NumRoles> layers{};

    double cycleQuarters() const { return cyclePulses * pulseQuarters; }

    // Jesu li jednaki svi parametri koji mijenjaju raspored udaraca?
    bool sameStructure(const Settings& o) const;
};

Settings defaultSettings();

// Rasporedi udaraca za sve uloge. Dum > Tak > Slap: na istom koraku svira samo jedan.
// Ghost zauzima korake osnove na kojima nema ni Dum, ni Tak, ni Slap.
std::array<Pattern, NumRoles> buildPatterns(const Settings& s);

// Deterministički "slučajni" broj u [0, 1) za dani udarac.
double chance(std::uint32_t seed, std::int64_t cycle, int role, int step);

struct NoteEvent {
    double ppq;  // apsolutna pozicija u četvrtinkama
    int note;
    int velocity;
    int role;
};

class Sequencer {
public:
    // Parametri koji se primjenjuju odmah (mute, nota, velocity, vjerojatnost)
    // mijenjaju se odmah; strukturni se primjenjuju na sljedećoj granici ciklusa.
    void setSettings(const Settings& s);

    // Ponovno poravnanje: ciklus 0 počinje na `anchorPpq`.
    // Čekajuća strukturna promjena primjenjuje se odmah.
    void reset(double anchorPpq = 0.0);

    // Dodaje u `out` sve udarce s pozicijom u [ppqStart, ppqEnd).
    void process(double ppqStart, double ppqEnd, std::vector<NoteEvent>& out);

    const Settings& activeSettings() const { return active_; }

    // Najkraći korak bilo kojeg uključenog sloja, u četvrtinkama.
    double shortestStepQuarters() const;

private:
    void applyPending();
    void emitCycle(std::int64_t cycleIndex, double cycleStart, double from, double to,
                   std::vector<NoteEvent>& out) const;

    Settings active_{};
    Settings pending_{};
    std::array<Pattern, NumRoles> patterns_{};
    bool hasActive_ = false;
    bool hasPending_ = false;
    double anchor_ = 0.0;
    std::int64_t cycleOffset_ = 0;
    std::int64_t lastCycle_ = 0;
    bool hasLastCycle_ = false;
};

} // namespace rit
