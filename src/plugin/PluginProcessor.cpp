#include "plugin/PluginProcessor.h"

#include <algorithm>
#include <cmath>

namespace {

struct RoleInfo {
    const char* id;
    const char* name;
};

constexpr std::array<RoleInfo, rit::NumRoles> kRoles { {
    { "dum", "Dum" },
    { "tak", "Tak" },
    { "slap", "Slap" },
    { "ghost", "Ghost" },
    { "temelj", "Temelj" },
    { "kontra", "Kontra" },
    { "tekstura", "Tekstura" },
} };

constexpr std::array<double, 3> kPulseQuarters { 1.0, 0.5, 0.25 }; // 1/4, 1/8, 1/16

juce::String pid(int role, const char* suffix)
{
    return juce::String(kRoles[static_cast<size_t>(role)].id) + "_" + suffix;
}

juce::String pname(int role, const char* suffix)
{
    return juce::String(kRoles[static_cast<size_t>(role)].name) + " " + suffix;
}

int toInt(const std::atomic<float>* p) { return static_cast<int>(std::lround(p->load())); }

} // namespace

RitmarijumProcessor::RitmarijumProcessor()
    : AudioProcessor(BusesProperties())
    , apvts(*this, nullptr, "Ritmarijum", createLayout())
{
    pCycle = apvts.getRawParameterValue("cyclePulses");
    pPulseUnit = apvts.getRawParameterValue("pulseUnit");
    pDumAksak = apvts.getRawParameterValue("dumAksak");
    pAksakVariant = apvts.getRawParameterValue("aksakVariant");
    pSeed = apvts.getRawParameterValue("seed");
    pPassThrough = apvts.getRawParameterValue("passThrough");

    for (int r = 0; r < rit::NumRoles; ++r) {
        auto& lp = layerParams[static_cast<size_t>(r)];
        lp.on = apvts.getRawParameterValue(pid(r, "on"));
        lp.note = apvts.getRawParameterValue(pid(r, "note"));
        lp.vel = apvts.getRawParameterValue(pid(r, "vel"));
        lp.prob = apvts.getRawParameterValue(pid(r, "prob"));
        if (r != rit::Ghost) {
            lp.hits = apvts.getRawParameterValue(pid(r, "hits"));
            lp.rot = apvts.getRawParameterValue(pid(r, "rot"));
        }
        if (rit::isPolyRole(r))
            lp.steps = apvts.getRawParameterValue(pid(r, "steps"));
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout RitmarijumProcessor::createLayout()
{
    using namespace juce;
    const rit::Settings d = rit::defaultSettings();
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto group = std::make_unique<AudioProcessorParameterGroup>("ciklus", "Ciklus", "|");
    group->addChild(std::make_unique<AudioParameterInt>(ParameterID { "cyclePulses", 1 },
                                                        "Ciklus (pulsevi)", 2, 32, d.cyclePulses));
    group->addChild(std::make_unique<AudioParameterChoice>(ParameterID { "pulseUnit", 1 },
                                                           "Jedinica pulsa",
                                                           StringArray { "1/4", "1/8", "1/16" }, 1));
    group->addChild(std::make_unique<AudioParameterBool>(ParameterID { "dumAksak", 1 },
                                                         "Dum aksak", d.dumAksak));
    group->addChild(std::make_unique<AudioParameterInt>(ParameterID { "aksakVariant", 1 },
                                                        "Aksak varijanta", 0, 7, d.aksakVariant));
    group->addChild(std::make_unique<AudioParameterInt>(ParameterID { "seed", 1 },
                                                        "Seed", 1, 9999, static_cast<int>(d.seed)));
    group->addChild(std::make_unique<AudioParameterBool>(ParameterID { "passThrough", 1 },
                                                         "Propusti ulaz", false));
    layout.add(std::move(group));

    for (int r = 0; r < rit::NumRoles; ++r) {
        const auto& l = d.layers[static_cast<size_t>(r)];
        const auto& info = kRoles[static_cast<size_t>(r)];
        auto g = std::make_unique<AudioProcessorParameterGroup>(info.id, info.name, "|");

        g->addChild(std::make_unique<AudioParameterBool>(ParameterID { pid(r, "on"), 1 },
                                                         pname(r, "uklj."), l.enabled));
        if (r != rit::Ghost) {
            g->addChild(std::make_unique<AudioParameterInt>(ParameterID { pid(r, "hits"), 1 },
                                                            pname(r, "udarci"), 0, 32, l.hits));
            if (rit::isPolyRole(r))
                g->addChild(std::make_unique<AudioParameterInt>(ParameterID { pid(r, "steps"), 1 },
                                                                pname(r, "koraci"), 1, 32, l.steps));
            g->addChild(std::make_unique<AudioParameterInt>(ParameterID { pid(r, "rot"), 1 },
                                                            pname(r, "rotacija"), 0, 31, l.rotation));
        }
        g->addChild(std::make_unique<AudioParameterInt>(ParameterID { pid(r, "note"), 1 },
                                                        pname(r, "nota"), 0, 127, l.note));
        g->addChild(std::make_unique<AudioParameterInt>(ParameterID { pid(r, "vel"), 1 },
                                                        pname(r, "velocity"), 1, 127, l.velocity));
        g->addChild(std::make_unique<AudioParameterFloat>(
            ParameterID { pid(r, "prob"), 1 }, pname(r, "vjerojatnost"),
            NormalisableRange<float>(0.f, 100.f, 1.f), l.probability * 100.f,
            AudioParameterFloatAttributes().withLabel("%")));
        layout.add(std::move(g));
    }
    return layout;
}

rit::Settings RitmarijumProcessor::readSettings() const
{
    rit::Settings s = rit::defaultSettings();
    s.cyclePulses = toInt(pCycle);
    s.pulseQuarters = kPulseQuarters[static_cast<size_t>(juce::jlimit(0, 2, toInt(pPulseUnit)))];
    s.dumAksak = pDumAksak->load() > 0.5f;
    s.aksakVariant = toInt(pAksakVariant);
    s.seed = static_cast<std::uint32_t>(toInt(pSeed));

    for (int r = 0; r < rit::NumRoles; ++r) {
        const auto& lp = layerParams[static_cast<size_t>(r)];
        auto& l = s.layers[static_cast<size_t>(r)];
        l.enabled = lp.on->load() > 0.5f;
        l.note = toInt(lp.note);
        l.velocity = toInt(lp.vel);
        l.probability = lp.prob->load() / 100.f;
        if (lp.hits) l.hits = toInt(lp.hits);
        if (lp.rot) l.rotation = toInt(lp.rot);
        if (lp.steps) l.steps = toInt(lp.steps);
    }
    return s;
}

void RitmarijumProcessor::prepareToPlay(double sr, int)
{
    sampleRate = sr > 0.0 ? sr : 44100.0;
    events.clear();
    events.reserve(2048);
    pendingOffs.clear();
    pendingOffs.reserve(512);
    outBuffer.ensureSize(4096);
    wasPlaying = false;
    sequencer.setSettings(readSettings());
    sequencer.reset(0.0);
}

void RitmarijumProcessor::flushOffsUntil(juce::MidiBuffer& out, juce::int64 untilExclusive, int clampTo)
{
    for (auto it = pendingOffs.begin(); it != pendingOffs.end();) {
        if (it->samplePos < untilExclusive) {
            const int pos = static_cast<int>(juce::jlimit<juce::int64>(0, clampTo, it->samplePos));
            out.addEvent(juce::MidiMessage::noteOff(kMidiChannel, it->note), pos);
            it = pendingOffs.erase(it);
        } else {
            ++it;
        }
    }
}

void RitmarijumProcessor::flushAllOffs(juce::MidiBuffer& out)
{
    for (const auto& p : pendingOffs)
        out.addEvent(juce::MidiMessage::noteOff(kMidiChannel, p.note), 0);
    pendingOffs.clear();
}

void RitmarijumProcessor::addNote(juce::MidiBuffer& out, int note, int velocity, int sample, int lengthSamples)
{
    // Ako ista nota još zvuči, prvo je ugasi, da kasni note-off ne bi prekinuo novu notu.
    for (auto it = pendingOffs.begin(); it != pendingOffs.end();) {
        if (it->note == note) {
            out.addEvent(juce::MidiMessage::noteOff(kMidiChannel, note), sample);
            it = pendingOffs.erase(it);
        } else {
            ++it;
        }
    }
    out.addEvent(juce::MidiMessage::noteOn(kMidiChannel, note, static_cast<juce::uint8>(velocity)), sample);
    if (pendingOffs.size() < pendingOffs.capacity())
        pendingOffs.push_back({ note, static_cast<juce::int64>(sample) + lengthSamples });
    else
        out.addEvent(juce::MidiMessage::noteOff(kMidiChannel, note), sample);
}

void RitmarijumProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;
    outBuffer.clear();

    if (pPassThrough->load() > 0.5f)
        outBuffer.addEvents(midi, 0, numSamples, 0);

    sequencer.setSettings(readSettings());

    bool playing = false;
    double bpm = 0.0;
    double ppq = 0.0;
    if (auto* ph = getPlayHead()) {
        if (auto pos = ph->getPosition()) {
            const auto b = pos->getBpm();
            const auto q = pos->getPpqPosition();
            if (pos->getIsPlaying() && b.hasValue() && q.hasValue() && *b > 0.0) {
                playing = true;
                bpm = *b;
                ppq = *q;
            }
        }
    }

    if (!playing) {
        if (wasPlaying)
            flushAllOffs(outBuffer);
        wasPlaying = false;
        midi.swapWith(outBuffer);
        return;
    }

    const double quartersPerSample = bpm / 60.0 / sampleRate;

    if (!wasPlaying) {
        // Start transporta: ciklusi se poravnavaju s početkom projekta.
        sequencer.reset(0.0);
        expectedPpq = ppq;
    } else if (std::abs(ppq - expectedPpq) > kJumpThresholdQuarters) {
        // Skok (loop, premotavanje): ugasi note i ponovno poravnaj.
        flushAllOffs(outBuffer);
        sequencer.reset(0.0);
        expectedPpq = ppq;
    }

    // Početak bloka nastavlja se točno gdje je prethodni stao (nijedan udarac ne
    // ponavlja se ni ne preskače), a kraj prati poziciju hosta (npr. promjene tempa).
    const double p0 = expectedPpq;
    const double p1 = ppq + numSamples * quartersPerSample;
    if (!(p1 > p0)) {
        // Host kasni za nama više od jednog bloka: ovaj blok nema novih udaraca.
        flushOffsUntil(outBuffer, numSamples, numSamples - 1);
        for (auto& p : pendingOffs)
            p.samplePos -= numSamples;
        wasPlaying = true;
        midi.swapWith(outBuffer);
        return;
    }

    events.clear();
    sequencer.process(p0, p1, events);
    std::sort(events.begin(), events.end(),
              [](const rit::NoteEvent& a, const rit::NoteEvent& b) { return a.ppq < b.ppq; });

    const double blockQuarters = p1 - p0;
    const double stepSamples = sequencer.shortestStepQuarters() / quartersPerSample;
    const auto toSample = [&](double eventPpq) {
        return static_cast<int>(std::floor((eventPpq - p0) / blockQuarters * numSamples));
    };
    const int noteLen = juce::jmax(1, static_cast<int>(std::min(sampleRate * 0.05, stepSamples * 0.5)));

    for (const auto& e : events) {
        const int pos = juce::jlimit(0, numSamples - 1, toSample(e.ppq));
        flushOffsUntil(outBuffer, static_cast<juce::int64>(pos) + 1, numSamples - 1);
        addNote(outBuffer, e.note, e.velocity, pos, noteLen);
    }

    flushOffsUntil(outBuffer, numSamples, numSamples - 1);
    for (auto& p : pendingOffs)
        p.samplePos -= numSamples;

    expectedPpq = p1;
    wasPlaying = true;
    midi.swapWith(outBuffer);
}

juce::AudioProcessorEditor* RitmarijumProcessor::createEditor()
{
    // Faza 1: generički editor s parametrima. Radijalni sekvencer dolazi u fazi 5.
    return new juce::GenericAudioProcessorEditor(*this);
}

void RitmarijumProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    const auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void RitmarijumProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RitmarijumProcessor();
}
