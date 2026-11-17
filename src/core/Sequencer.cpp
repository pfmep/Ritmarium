#include "core/Sequencer.h"

#include <algorithm>
#include <cmath>

namespace rit {

namespace {

constexpr double kEps = 1e-9;

int clampi(int v, int lo, int hi) { return std::max(lo, std::min(hi, v)); }

std::uint64_t mix(std::uint64_t x)
{
    // splitmix64
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

Pattern removeWhere(Pattern p, const Pattern& mask)
{
    for (int i = 0; i < p.steps && i < mask.steps; ++i)
        if (mask.hit[static_cast<size_t>(i)])
            p.hit[static_cast<size_t>(i)] = false;
    return p;
}

} // namespace

bool Settings::sameStructure(const Settings& o) const
{
    if (cyclePulses != o.cyclePulses || pulseQuarters != o.pulseQuarters
        || dumAksak != o.dumAksak || aksakVariant != o.aksakVariant || seed != o.seed)
        return false;
    for (size_t r = 0; r < layers.size(); ++r) {
        const auto& a = layers[r];
        const auto& b = o.layers[r];
        if (a.hits != b.hits || a.steps != b.steps || a.rotation != b.rotation)
            return false;
    }
    return true;
}

Settings defaultSettings()
{
    Settings s;
    s.cyclePulses = 7;
    s.pulseQuarters = 0.5;
    s.dumAksak = true;
    s.aksakVariant = 0;
    s.seed = 1;

    auto set = [&](Role r, bool on, int hits, int steps, int rot, int note, int vel, float prob) {
        auto& l = s.layers[static_cast<size_t>(r)];
        l.enabled = on;
        l.hits = hits;
        l.steps = steps;
        l.rotation = rot;
        l.note = note;
        l.velocity = vel;
        l.probability = prob;
    };

    //   uloga     on     hits steps rot note vel  prob
    set(Dum,      true,  3,   0,    0,  36,  110, 1.0f);   // 7/8 kao 2+2+3
    set(Tak,      true,  3,   0,    1,  38,  90,  1.0f);
    set(Slap,     false, 2,   0,    3,  40,  80,  1.0f);
    set(Ghost,    true,  0,   0,    0,  42,  35,  0.35f);
    set(Temelj,   false, 3,   3,    0,  44,  100, 1.0f);
    set(Kontra,   false, 3,   5,    0,  46,  85,  1.0f);
    set(Tekstura, false, 11,  11,   0,  48,  40,  0.7f);
    return s;
}

std::array<Pattern, NumRoles> buildPatterns(const Settings& s)
{
    std::array<Pattern, NumRoles> p{};
    const int n = clampi(s.cyclePulses, 1, kMaxSteps);
    const auto& L = s.layers;

    const auto& dum = L[Dum];
    p[Dum] = s.dumAksak
        ? rotate(patternFromGroups(aksakGroups(dum.hits, n, s.aksakVariant), n), dum.rotation)
        : euclid(dum.hits, n, dum.rotation);

    p[Tak] = removeWhere(euclid(L[Tak].hits, n, L[Tak].rotation), p[Dum]);
    p[Slap] = removeWhere(removeWhere(euclid(L[Slap].hits, n, L[Slap].rotation), p[Dum]), p[Tak]);

    p[Ghost] = emptyPattern(n);
    for (int i = 0; i < n; ++i) {
        const auto k = static_cast<size_t>(i);
        p[Ghost].hit[k] = !(p[Dum].hit[k] || p[Tak].hit[k] || p[Slap].hit[k]);
    }

    for (int r = Temelj; r < NumRoles; ++r) {
        const auto& l = L[static_cast<size_t>(r)];
        p[static_cast<size_t>(r)] = euclid(l.hits, clampi(l.steps, 1, kMaxSteps), l.rotation);
    }
    return p;
}

double chance(std::uint32_t seed, std::int64_t cycle, int role, int step)
{
    std::uint64_t h = mix(seed);
    h = mix(h ^ static_cast<std::uint64_t>(cycle));
    h = mix(h ^ ((static_cast<std::uint64_t>(role) << 32) | static_cast<std::uint32_t>(step)));
    return static_cast<double>(h >> 11) * (1.0 / 9007199254740992.0); // / 2^53
}

void Sequencer::setSettings(const Settings& s)
{
    if (!hasActive_) {
        active_ = s;
        patterns_ = buildPatterns(active_);
        hasActive_ = true;
        hasPending_ = false;
        return;
    }

    for (size_t r = 0; r < active_.layers.size(); ++r) {
        auto& a = active_.layers[r];
        const auto& b = s.layers[r];
        a.enabled = b.enabled;
        a.note = b.note;
        a.velocity = b.velocity;
        a.probability = b.probability;
    }

    if (active_.sameStructure(s)) {
        hasPending_ = false;
    } else {
        pending_ = s;
        hasPending_ = true;
    }
}

void Sequencer::applyPending()
{
    if (!hasPending_)
        return;
    active_ = pending_;
    patterns_ = buildPatterns(active_);
    hasPending_ = false;
}

void Sequencer::reset(double anchorPpq)
{
    applyPending();
    anchor_ = anchorPpq;
    cycleOffset_ = 0;
    hasLastCycle_ = false;
}

double Sequencer::shortestStepQuarters() const
{
    int maxSteps = 1;
    for (int r = 0; r < NumRoles; ++r)
        if (active_.layers[static_cast<size_t>(r)].enabled)
            maxSteps = std::max(maxSteps, patterns_[static_cast<size_t>(r)].steps);
    return active_.cycleQuarters() / maxSteps;
}

void Sequencer::process(double ppqStart, double ppqEnd, std::vector<NoteEvent>& out)
{
    if (!hasActive_ || !(ppqEnd > ppqStart))
        return;

    double from = ppqStart;
    for (int guard = 0; guard < 100000 && from < ppqEnd; ++guard) {
        const double len = active_.cycleQuarters();
        if (!(len > 0.0))
            return;

        const auto c = static_cast<std::int64_t>(std::floor((from - anchor_) / len + kEps));
        const double cycleStart = anchor_ + static_cast<double>(c) * len;

        // Strukturne promjene primjenjuju se tek kad počne novi ciklus,
        // bez obzira na to završava li prethodni blok točno na granici.
        if (hasPending_ && (!hasLastCycle_ || c != lastCycle_)) {
            if (hasLastCycle_) {
                cycleOffset_ += c;
                anchor_ = cycleStart;
            }
            applyPending();
            hasLastCycle_ = false;
            continue; // ponovno izračunaj ciklus s novim postavkama
        }

        const double cycleEnd = cycleStart + len;
        const double to = std::min(ppqEnd, cycleEnd);

        emitCycle(cycleOffset_ + c, cycleStart, from, to, out);
        lastCycle_ = c;
        hasLastCycle_ = true;

        if (to >= ppqEnd)
            break;
        from = cycleEnd;
    }
}

void Sequencer::emitCycle(std::int64_t cycleIndex, double cycleStart, double from, double to,
                          std::vector<NoteEvent>& out) const
{
    const double len = active_.cycleQuarters();

    for (int r = 0; r < NumRoles; ++r) {
        const auto& layer = active_.layers[static_cast<size_t>(r)];
        const auto& pat = patterns_[static_cast<size_t>(r)];
        if (!layer.enabled || pat.steps <= 0)
            continue;

        const double stepLen = len / pat.steps;
        const int j0 = std::max(0, static_cast<int>(std::ceil((from - cycleStart) / stepLen - kEps)));
        const int j1 = std::min(pat.steps, static_cast<int>(std::ceil((to - cycleStart) / stepLen - kEps)));

        for (int j = j0; j < j1; ++j) {
            if (!pat.hit[static_cast<size_t>(j)])
                continue;
            if (chance(active_.seed, cycleIndex, r, j) >= layer.probability)
                continue;
            out.push_back({ cycleStart + j * stepLen, layer.note, layer.velocity, r });
        }
    }
}

} // namespace rit
