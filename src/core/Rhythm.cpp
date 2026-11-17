#include "core/Rhythm.h"

#include <algorithm>

namespace rit {

namespace {
int clampi(int v, int lo, int hi) { return std::max(lo, std::min(hi, v)); }
int wrap(int v, int n) { const int m = v % n; return m < 0 ? m + n : m; }
} // namespace

int Pattern::count() const
{
    int c = 0;
    for (int i = 0; i < steps; ++i)
        c += hit[static_cast<size_t>(i)] ? 1 : 0;
    return c;
}

Pattern emptyPattern(int steps)
{
    Pattern p;
    p.steps = clampi(steps, 0, kMaxSteps);
    return p;
}

Pattern rotate(const Pattern& p, int r)
{
    Pattern out = emptyPattern(p.steps);
    if (p.steps == 0)
        return out;
    for (int i = 0; i < p.steps; ++i)
        out.hit[static_cast<size_t>(wrap(i + r, p.steps))] = p.hit[static_cast<size_t>(i)];
    return out;
}

Pattern euclid(int hits, int steps, int rotation)
{
    steps = clampi(steps, 1, kMaxSteps);
    hits = clampi(hits, 0, steps);
    Pattern p = emptyPattern(steps);
    // Bresenhamova formulacija; rotacijski ekvivalentna Bjorklundovom algoritmu.
    for (int i = 0; i < steps; ++i)
        p.hit[static_cast<size_t>(i)] = (i * hits) % steps < hits;
    return rotate(p, rotation);
}

Groups groupsOf(const Pattern& p)
{
    Groups g;
    std::array<int, kMaxSteps> pos{};
    int n = 0;
    for (int i = 0; i < p.steps; ++i)
        if (p.hit[static_cast<size_t>(i)])
            pos[static_cast<size_t>(n++)] = i;

    for (int k = 0; k < n; ++k) {
        const int cur = pos[static_cast<size_t>(k)];
        const int next = (k + 1 < n) ? pos[static_cast<size_t>(k + 1)] : pos[0] + p.steps;
        g.size[static_cast<size_t>(k)] = next - cur;
    }
    g.count = n;
    return g;
}

Groups aksakGroups(int groups, int steps, int variant)
{
    steps = clampi(steps, 1, kMaxSteps);
    groups = clampi(groups, 0, steps);
    if (groups == 0)
        return {};

    Groups g = groupsOf(euclid(groups, steps));
    std::sort(g.size.begin(), g.size.begin() + g.count);

    const int shift = wrap(variant, g.count);
    std::rotate(g.size.begin(), g.size.begin() + shift, g.size.begin() + g.count);
    return g;
}

Pattern patternFromGroups(const Groups& g, int steps)
{
    Pattern p = emptyPattern(steps);
    int pos = 0;
    for (int k = 0; k < g.count && pos < p.steps; ++k) {
        p.hit[static_cast<size_t>(pos)] = true;
        pos += g.size[static_cast<size_t>(k)];
    }
    return p;
}

} // namespace rit
