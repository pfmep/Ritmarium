// Testovi ritmičke jezgre. Pokretanje: ctest ili ./core_tests

#include "core/Rhythm.h"
#include "core/Sequencer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace rit;

static int g_failed = 0;
static int g_checks = 0;

#define CHECK(cond)                                                            \
    do {                                                                       \
        ++g_checks;                                                            \
        if (!(cond)) {                                                         \
            ++g_failed;                                                        \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);        \
        }                                                                      \
    } while (0)

static std::string str(const Pattern& p)
{
    std::string s;
    for (int i = 0; i < p.steps; ++i)
        s += p.hit[static_cast<size_t>(i)] ? 'x' : '.';
    return s;
}

static std::string str(const Groups& g)
{
    std::string s;
    for (int k = 0; k < g.count; ++k) {
        if (k) s += '+';
        s += std::to_string(g.size[static_cast<size_t>(k)]);
    }
    return s;
}

static bool near(double a, double b) { return std::fabs(a - b) < 1e-6; }

static void sortEvents(std::vector<NoteEvent>& v)
{
    std::sort(v.begin(), v.end(), [](const NoteEvent& a, const NoteEvent& b) {
        return a.ppq != b.ppq ? a.ppq < b.ppq : a.role < b.role;
    });
}

static Settings onlyRole(Settings s, Role keep)
{
    for (int r = 0; r < NumRoles; ++r)
        s.layers[static_cast<size_t>(r)].enabled = (r == keep);
    return s;
}

static void testEuclid()
{
    CHECK(str(euclid(3, 8)) == "x..x..x.");
    CHECK(str(euclid(0, 5)) == ".....");
    CHECK(str(euclid(5, 5)) == "xxxxx");
    CHECK(euclid(4, 9).count() == 4);
    CHECK(str(euclid(3, 8, 1)) == ".x..x..x");
    CHECK(str(rotate(euclid(3, 8), -1)) == "..x..x.x");
    CHECK(euclid(99, 7).count() == 7); // ograničeno na broj koraka
}

static void testAksak()
{
    CHECK(str(aksakGroups(3, 7, 0)) == "2+2+3");
    CHECK(str(aksakGroups(3, 7, 1)) == "2+3+2");
    CHECK(str(aksakGroups(3, 7, 2)) == "3+2+2");
    CHECK(str(aksakGroups(3, 7, 3)) == "2+2+3"); // varijante se ponavljaju
    CHECK(str(aksakGroups(4, 9, 0)) == "2+2+2+3");
    CHECK(str(aksakGroups(2, 5, 0)) == "2+3");
    CHECK(str(aksakGroups(3, 8, 0)) == "2+3+3");
    CHECK(str(aksakGroups(3, 8, 2)) == "3+2+3");
    CHECK(aksakGroups(0, 7, 0).count == 0);
    CHECK(str(patternFromGroups(aksakGroups(3, 7, 0), 7)) == "x.x.x..");
}

static void testPatterns()
{
    const auto p = buildPatterns(defaultSettings());
    CHECK(str(p[Dum]) == "x.x.x..");
    for (int i = 0; i < 7; ++i) {
        const auto k = static_cast<size_t>(i);
        const int base = int(p[Dum].hit[k]) + int(p[Tak].hit[k]) + int(p[Slap].hit[k]);
        CHECK(base <= 1);                            // nema sudara u osnovi
        CHECK(p[Ghost].hit[k] == (base == 0));       // ghost popunjava praznine
    }
    CHECK(p[Kontra].steps == 5);
    CHECK(p[Tekstura].steps == 11);
}

static void testOneCycle()
{
    Settings s = defaultSettings();
    s.layers[Ghost].enabled = false;
    Sequencer seq;
    seq.setSettings(s);
    std::vector<NoteEvent> ev;
    seq.process(0.0, 3.5, ev); // jedan ciklus 7/8
    const auto p = buildPatterns(s);
    CHECK(static_cast<int>(ev.size()) == p[Dum].count() + p[Tak].count());

    sortEvents(ev);
    CHECK(!ev.empty() && near(ev[0].ppq, 0.0) && ev[0].note == 36);
    for (const auto& e : ev)
        CHECK(e.ppq >= 0.0 && e.ppq < 3.5);
}

static void testBlockPartition()
{
    Settings s = defaultSettings();
    for (auto& l : s.layers) l.enabled = true;
    s.layers[Slap].enabled = true;

    Sequencer a, b;
    a.setSettings(s);
    b.setSettings(s);

    std::vector<NoteEvent> whole, parts;
    a.process(0.0, 35.0, whole);

    const double block = 0.0137; // proizvoljna, "ružna" veličina bloka
    for (double t = 0.0; t < 35.0; t += block)
        b.process(t, std::min(35.0, t + block), parts);

    sortEvents(whole);
    sortEvents(parts);
    CHECK(whole.size() == parts.size());
    const size_t n = std::min(whole.size(), parts.size());
    for (size_t i = 0; i < n; ++i) {
        CHECK(near(whole[i].ppq, parts[i].ppq));
        CHECK(whole[i].note == parts[i].note);
    }
}

static void testPolyrhythm()
{
    Settings s = onlyRole(defaultSettings(), Kontra);
    s.layers[Kontra].hits = 5;
    s.layers[Kontra].steps = 5;

    Sequencer seq;
    seq.setSettings(s);
    std::vector<NoteEvent> ev;
    seq.process(0.0, 3.5, ev);
    sortEvents(ev);

    CHECK(ev.size() == 5);
    for (size_t i = 0; i < ev.size(); ++i)
        CHECK(near(ev[i].ppq, 0.7 * static_cast<double>(i))); // 5 jednakih dijelova od 3.5
}

static void testQuantizedChange()
{
    Settings s = onlyRole(defaultSettings(), Dum); // Dum aksak, 3 grupe
    Sequencer seq;
    seq.setSettings(s);

    std::vector<NoteEvent> ev;
    seq.process(0.0, 1.0, ev);

    s.cyclePulses = 9; // 9/8 → grupe 3+3+3
    seq.setSettings(s);

    std::vector<NoteEvent> before;
    seq.process(1.0, 3.5, before); // ostatak starog ciklusa 7/8
    sortEvents(before);
    CHECK(before.size() == 2); // stari Dum na koracima 2 i 4
    if (before.size() == 2) {
        CHECK(near(before[0].ppq, 1.0));
        CHECK(near(before[1].ppq, 2.0));
    }

    std::vector<NoteEvent> after;
    seq.process(3.5, 8.0, after); // novi ciklus 9/8 počinje na 3.5
    sortEvents(after);
    CHECK(after.size() == 3);
    if (after.size() == 3) {
        CHECK(near(after[0].ppq, 3.5));
        CHECK(near(after[1].ppq, 5.0));
        CHECK(near(after[2].ppq, 6.5));
    }
    CHECK(seq.activeSettings().cyclePulses == 9);
}

static void testLiveParamsImmediate()
{
    Settings s = onlyRole(defaultSettings(), Dum);
    Sequencer seq;
    seq.setSettings(s);

    s.layers[Dum].note = 50;
    s.layers[Dum].velocity = 64;
    seq.setSettings(s); // nota i velocity se mijenjaju odmah, usred ciklusa

    std::vector<NoteEvent> ev;
    seq.process(0.5, 3.5, ev);
    CHECK(!ev.empty());
    for (const auto& e : ev)
        CHECK(e.note == 50 && e.velocity == 64);
}

static void testProbability()
{
    Settings s = onlyRole(defaultSettings(), Ghost);
    s.layers[Ghost].probability = 0.5f;

    Sequencer a, b;
    a.setSettings(s);
    b.setSettings(s);
    std::vector<NoteEvent> ea, eb;
    a.process(0.0, 350.0, ea); // 100 ciklusa
    b.process(0.0, 350.0, eb);
    CHECK(ea.size() == eb.size()); // determinizam

    const int slots = buildPatterns(s)[Ghost].count() * 100;
    const double ratio = static_cast<double>(ea.size()) / slots;
    CHECK(ratio > 0.35 && ratio < 0.65);

    s.layers[Ghost].probability = 0.0f;
    Sequencer z;
    z.setSettings(s);
    std::vector<NoteEvent> ez;
    z.process(0.0, 35.0, ez);
    CHECK(ez.empty());
}

static void testNegativePpq()
{
    // Pre-roll prije početka projekta ne smije srušiti sekvencer.
    Settings s = onlyRole(defaultSettings(), Dum);
    Sequencer seq;
    seq.setSettings(s);
    std::vector<NoteEvent> ev;
    seq.process(-3.5, 0.0, ev);
    CHECK(ev.size() == 3);
}

int main()
{
    testEuclid();
    testAksak();
    testPatterns();
    testOneCycle();
    testBlockPartition();
    testPolyrhythm();
    testQuantizedChange();
    testLiveParamsImmediate();
    testProbability();
    testNegativePpq();

    std::printf("%d provjera, %d neuspjelih\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
