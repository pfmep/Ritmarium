#pragma once

// Ritmarijum: osnovni ritmički algoritmi (Euklid, rotacija, aksak grupiranje).
// Čisti C++17, bez JUCE-a i bez alokacija, pa je siguran za audio thread.

#include <array>

namespace rit {

constexpr int kMaxSteps = 64;

// Ritmički uzorak: `steps` koraka, svaki je udarac ili pauza.
struct Pattern {
    int steps = 0;
    std::array<bool, kMaxSteps> hit{};

    int count() const;
};

// Niz grupa pulseva, npr. 2+2+3.
struct Groups {
    int count = 0;
    std::array<int, kMaxSteps> size{};
};

Pattern emptyPattern(int steps);

// Rotacija udesno: udarac s koraka i prelazi na korak i + r.
Pattern rotate(const Pattern& p, int r);

// Euklidski raspored: `hits` udaraca što ravnomjernije u `steps` koraka.
// Npr. euclid(3, 8) = x..x..x.
Pattern euclid(int hits, int steps, int rotation = 0);

// Razmaci između uzastopnih udaraca, počevši od prvog udarca.
Groups groupsOf(const Pattern& p);

// Aksak: `steps` pulseva podijeljenih u `groups` grupa.
// Varijanta 0 je kanonski oblik (kratke grupe prve, npr. 2+2+3),
// a svaka sljedeća varijanta rotira redoslijed grupa (2+3+2, 3+2+2, ...).
Groups aksakGroups(int groups, int steps, int variant);

// Uzorak s udarcem na početku svake grupe.
Pattern patternFromGroups(const Groups& g, int steps);

} // namespace rit
