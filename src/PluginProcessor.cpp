/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (HEISSE LUFT) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace hlp;

static constexpr float LEVEL = .15f;
Bank::Bank()
{
    d.resize(hl::NNOTES); std::atomic<int> fine { 0 };
    pics::each(hl::NNOTES, [&](int i) {
        int n = 0; const char *p = BinaryData::getNamedResource((juce::String(hl::NOTES[i].name) + "_flac").toRawUTF8(), n); if (p == nullptr) return;
        juce::FlacAudioFormat f; std::unique_ptr<juce::AudioFormatReader> r(f.createReaderFor(new juce::MemoryInputStream(p, (size_t)n, false), true)); if (r == nullptr || r->numChannels != 3) return;
        const int len = (int)r->lengthInSamples; if (len < hl::NOTES[i].le + 3) return; std::vector<int> c[3]; int *q[3]; for (int k = 0; k < 3; k++) { c[k].resize((size_t)len); q[k] = c[k].data(); }
        if (!r->read(q, 3, 0, len, false)) return;
        auto &o = d[(size_t)i]; o.resize((size_t)len * 3); for (int s = 0; s < len; s++) for (int k = 0; k < 3; k++) o[(size_t)(s * 3 + k)] = (int16_t)(c[k][(size_t)s] >> 16);
        notes[i] = { o.data(), len }; fine++; });
    good = fine == hl::NNOTES; jassert(good);
}
juce::String hlp::shownAs(int p, float v)
{
    if (p == MPE) return v > .5f ? "ON" : "OFF";
    if (p == VOL) return (v > .05f ? "+" : "") + juce::String(v, 1) + " dB";
    return juce::String(juce::roundToInt(v * 100));
}
juce::AudioProcessorValueTreeState::ParameterLayout HeisseLuftProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p]; const juce::ParameterID id { d.id, 1 }; const auto name = juce::String(d.name).toLowerCase();
        if (p == MPE) { l.add(std::make_unique<juce::AudioParameterChoice>(id, "MPE", juce::StringArray { "OFF", "ON" }, (int)d.def)); continue; }
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi), d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { return t.getFloatValue() * (p == VOL ? 1.f : .01f); })));
    }
    return l;
}
HeisseLuftProcessor::HeisseLuftProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "HEISSELUFT", layout())
{
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); }
}
bool HeisseLuftProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
void HeisseLuftProcessor::prepareToPlay(double sr, int block)
{
    player = hl::Player(); player.prepare((float)sr, bank->notes); stage.prepare((float)sr); guard.prepare((float)sr, .74f);
    nheld = 0; pedal = false; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false); cc11 = 1; wheel = 0; untilControls = 0; vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f);
    auto &s = player.s; s = { value(BOTTOM), value(MOUTH), value(AIR), value(GROWL), value(PUMPE), value(SCOOP), value(VIB) }; stage.room = value(ROOM); stage.clear();
    L.assign((size_t)juce::jmax(block, 512), 0.f); R = L; setLatencySamples((int)guard.d[0].size()); ready = bank->good;
}
void HeisseLuftProcessor::controls()
{
    auto g = [](float &a, float b) { a += (b - a) * .08f; }; auto &s = player.s;
    g(s.bottom, value(BOTTOM)); g(s.mouth, value(MOUTH)); g(s.air, value(AIR)); g(s.growl, value(GROWL)); g(s.pump, value(PUMPE)); s.scoop = value(SCOOP); g(s.vib, juce::jmin(1.3f, value(VIB) + wheel * .8f)); stage.room = value(ROOM); player.mpe = value(MPE) > .5f; g(player.expr, cc11);
}
void HeisseLuftProcessor::silence() { player.noteOff(); nheld = 0; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false); }
/* one player, one line: the last key wins, letting it go returns to the one still held */
void HeisseLuftProcessor::play(int n, float v, int ch)
{
    int k = 0; for (int i = 0; i < nheld; i++) if (held[i].note != n) held[k++] = held[i]; nheld = k; if (nheld == 32) { for (int i = 1; i < 32; i++) held[i - 1] = held[i]; nheld--; }
    held[nheld++] = { n, v, ch }; player.noteOn(n, v, ch);
}
void HeisseLuftProcessor::stop(int n)
{
    const bool top = nheld > 0 && held[nheld - 1].note == n; int k = 0; for (int i = 0; i < nheld; i++) if (held[i].note != n) held[k++] = held[i]; nheld = k; if (!top) return;
    if (nheld > 0) { const auto h = held[nheld - 1]; player.noteOn(h.note, h.vel, h.ch); } else player.noteOff();
}
void HeisseLuftProcessor::handle(const juce::MidiMessage &m)
{
    const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = value(MPE) > .5f && ch > 1;
    if (m.isNoteOn()) { const int n = m.getNoteNumber(); isDown[n] = true; waits[n] = false; play(n, m.getFloatVelocity(), ch); }
    else if (m.isNoteOff()) { const int n = m.getNoteNumber(); isDown[n] = false; if (pedal) waits[n] = true; else stop(n); }
    else if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; if (own) player.bend[ch] = 48 * x; else player.bendAll = 2 * x; }
    else if (m.isChannelPressure()) { const float x = (float)m.getChannelPressureValue() / 127.f; if (own) player.press[ch] = x; else player.push = x; }
    else if (m.isAftertouch()) player.push = (float)m.getAfterTouchValue() / 127.f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) silence();
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; switch (m.getControllerNumber()) {
        case 1: wheel = x; break; case 2: player.breath = x; break; case 11: cc11 = x; break; case 121: wheel = 0; cc11 = 1; player.breath = -1; player.push = 0; player.bendAll = 0; break;
        case 64: pedal = x >= .5f; if (!pedal) for (int n = 0; n < 128; n++) if (waits[n]) { waits[n] = false; if (!isDown[n]) stop(n); } break; default: break; } }
}
void HeisseLuftProcessor::render(float *l, float *r, int n)
{
    float m[32];
    while (n > 0) {
        if (untilControls <= 0) { controls(); untilControls = 32; }
        const int k = juce::jmin(n, untilControls); const bool live = player.sounding(); player.render(m, k); const float to = juce::Decibels::decibelsToGain(value(VOL), -30.0f) * LEVEL;
        for (int i = 0; i < k; i++) {
            vol += (to - vol) * .002f; float x, y; stage.run(m[i], live, x, y); x *= vol; y *= vol; guard.run(x, y);
            auto safe = [](float v) { return v > .9f ? .9f + .07f * std::tanh((v - .9f) / .07f) : v < -.9f ? -.9f + .07f * std::tanh((v + .9f) / .07f) : v; };
            l[i] = safe(x); r[i] = safe(y); if (!std::isfinite(l[i]) || !std::isfinite(r[i])) { l[i] = r[i] = 0; guard.prepare((float)getSampleRate(), .74f); player.prepare((float)getSampleRate(), bank->notes); stage.clear(); nheld = 0; } }
        l += k; r += k; n -= k; untilControls -= k; }
}
void HeisseLuftProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (!ready || L.empty()) { buf.clear(); return; }
    auto out = [&](int from, int to) { while (from < to) { const int c = juce::jmin(to - from, (int)L.size()); render(L.data(), R.data(), c);
        if (buf.getNumChannels() >= 2) { buf.copyFrom(0, from, L.data(), c); buf.copyFrom(1, from, R.data(), c); } else if (buf.getNumChannels() == 1) for (int i = 0; i < c; i++) buf.setSample(0, from + i, .5f * (L[(size_t)i] + R[(size_t)i]));
        from += c; } };
    int pos = 0;
    for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { out(pos, at); pos = at; } if (meta.numBytes > 3) continue; const auto m = meta.getMessage(); if (!midiLearn.handle(m, *this, value(MPE) > .5f && m.getChannel() > 1)) handle(m); }
    if (pos < n) out(pos, n);
    for (int ch = 2; ch < buf.getNumChannels(); ch++) buf.clear(ch, 0, n);
    breathShown = player.blowing(); noteShown = player.fingers();
}
void HeisseLuftProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    program = i; setUserName({}); float v[NPARAM]; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def; for (auto &s : presets()[(size_t)i].set) v[s.p] = s.v;
    for (int p = 0; p < NPARAM; p++) if (ofTheSound(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p]));
}
void HeisseLuftProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); midiLearn.save(st, *this);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void HeisseLuftProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); midiLearn.load(t, *this); apvts.replaceState(t); }
}
juce::AudioProcessorEditor *HeisseLuftProcessor::createEditor() { return new HeisseLuftEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new HeisseLuftProcessor(); }
