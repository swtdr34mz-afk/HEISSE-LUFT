/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (HEISSE LUFT) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "WindowSize.h"
using namespace hlp;

static constexpr float LEVEL = .15f;
static float tapeOf(float v) { const float a[] = { 0, .22f, .42f, .80f }; return a[juce::jlimit(0, 3, juce::roundToInt(v))]; }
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
    if (p == TAPE) { const char *n[] = { "OFF", "LIGHT", "WARM", "DARK" }; return n[juce::jlimit(0, 3, juce::roundToInt(v))]; }
    if (p == SAG) { const char *n[] = { "OFF", "LIGHT", "MEDIUM", "HEAVY" }; return n[juce::jlimit(0, 3, juce::roundToInt(v))]; }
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
        if (p == TAPE || p == SAG) { juce::StringArray a; for (int i = 0; i < 4; i++) a.add(shownAs(p, (float)i)); l.add(std::make_unique<juce::AudioParameterChoice>(id, d.name, a, (int)d.def)); continue; }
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
    if (const int k = juce::jlimit(0, 3, winsize::kept("sag", 2)); k != 2) params[SAG]->setValueNotifyingHost((float)k / 3.f);      /* it belongs to the way one plays: a new window starts with it */
}
bool HeisseLuftProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
void HeisseLuftProcessor::prepareToPlay(double sr, int block)
{
    player = hl::Player(); player.prepare((float)sr, bank->notes); stage.prepare((float)sr); guard.prepare((float)sr, .74f);
    nheld = 0; pedal = false; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false); cc11 = faded = 1; cc2 = -1; wheel = 0; untilControls = 0; nlate = 0; lastWait = 0; sinceUp = 1 << 29; still = 1 << 30; tape.prepare((float)sr); tape.set(tapeOf(value(TAPE))); tape.amt = tape.to; tape.tune(); vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f);
    auto &s = player.s; s = { value(BOTTOM), value(MOUTH), value(AIR), value(GROWL), value(PUMPE), value(SCOOP), value(VIB) }; stage.room = value(ROOM); stage.clear();
    L.assign((size_t)juce::jmax(block, 512), 0.f); R = L; setLatencySamples((int)guard.d[0].size() + hl::Tape::LAG); ready = bank->good;
}
void HeisseLuftProcessor::controls()
{
    auto g = [](float &a, float b) { a += (b - a) * .08f; }; auto &s = player.s; blower.step();
    g(s.bottom, value(BOTTOM)); g(s.mouth, value(MOUTH)); g(s.air, value(AIR)); g(s.growl, value(GROWL)); g(s.pump, value(PUMPE)); s.scoop = value(SCOOP); g(s.vib, juce::jmin(1.3f, value(VIB) + (blower.wheel() ? 0.f : wheel) * .8f)); stage.room = value(ROOM); player.mpe = value(MPE) > .5f; g(player.expr, blower.chosen() ? 1.f : cc11); player.blown = blower.blown(); player.touchOnly = blower.touch(); player.breath = blower.chosen() ? -1.f : cc2; player.sag = value(SAG) / 3.f; tape.set(tapeOf(value(TAPE)));
}
void HeisseLuftProcessor::now(const Late &e) { if (e.note < 0) player.noteOff(); else player.noteOn(e.note, e.vel, e.ch, e.apart); }
/* tied: another key is still down */
void HeisseLuftProcessor::later(int note, float vel, int ch, bool tied)
{
    const float sag = value(SAG) / 3.f; if (note >= 0) lastWait = sag * (tied ? .001f + .012f * dice.uni() : .002f + .036f * dice.uni()) * (1.25f - .5f * vel); else sinceUp = 0;
    const bool apart = note >= 0 && !tied && sinceUp > (int)(.035 * getSampleRate());
    const int in = juce::jmax(nlate > 0 ? late[nlate - 1].in : 0, (int)(lastWait * (float)getSampleRate())); const Late e { in, note, vel, ch, apart }; if (in == 0 && nlate == 0) { now(e); return; }
    if (nlate == 32) { now(late[0]); std::copy(late + 1, late + 32, late); nlate--; } late[nlate++] = e;
}
void HeisseLuftProcessor::silence() { nlate = 0; player.noteOff(); nheld = 0; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false); }
/* one player, one line: the last key wins, letting it go returns to the one still held */
void HeisseLuftProcessor::play(int n, float v, int ch)
{
    int k = 0; for (int i = 0; i < nheld; i++) if (held[i].note != n) held[k++] = held[i]; nheld = k; if (nheld == 32) { for (int i = 1; i < 32; i++) held[i - 1] = held[i]; nheld--; }
    held[nheld++] = { n, v, ch }; later(n, v, ch, nheld > 1);
}
void HeisseLuftProcessor::stop(int n)
{
    const bool top = nheld > 0 && held[nheld - 1].note == n; int k = 0; for (int i = 0; i < nheld; i++) if (held[i].note != n) held[k++] = held[i]; nheld = k; if (!top) return;
    if (nheld > 0) { const auto h = held[nheld - 1]; later(h.note, h.vel, h.ch, true); } else later(-1, 0, 1);
}
/* the pedal comes up: all it held end at once, he never steps back through them */
void HeisseLuftProcessor::letGo()
{
    const int was = nheld > 0 ? held[nheld - 1].note : -1; int k = 0; for (int i = 0; i < nheld; i++) { const int n = held[i].note; if (!waits[n] || isDown[n]) held[k++] = held[i]; } std::fill(std::begin(waits), std::end(waits), false); if (k == nheld) return;
    nheld = k; if (nheld == 0) later(-1, 0, 1); else if (held[nheld - 1].note != was) { const auto h = held[nheld - 1]; later(h.note, h.vel, h.ch, true); }
}
void HeisseLuftProcessor::handle(const juce::MidiMessage &m)
{
    const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = value(MPE) > .5f && ch > 1;
    if (m.isNoteOn()) { if (tuning.skips(m.getNoteNumber())) return; const int n = m.getNoteNumber(); isDown[n] = true; waits[n] = false; play(n, m.getFloatVelocity(), ch); }
    else if (m.isNoteOff()) { const int n = m.getNoteNumber(); isDown[n] = false; if (pedal) waits[n] = true; else stop(n); }
    else if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; if (own) player.bend[ch] = 48 * x; else player.bendAll = 2 * x; }
    else if (m.isChannelPressure()) { const float x = (float)m.getChannelPressureValue() / 127.f; if (own) player.press[ch] = x; else player.push = x; }
    else if (m.isAftertouch()) player.push = (float)m.getAfterTouchValue() / 127.f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) silence();
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; switch (m.getControllerNumber()) {
        case 1: wheel = x; break; case 2: cc2 = x; if (!blower.chosen()) player.breath = x; break; case 11: cc11 = x; break; case 121: wheel = 0; cc11 = 1; cc2 = player.breath = -1; player.push = 0; player.bendAll = 0; pedal = false; letGo(); break;
        case 64: pedal = x >= .5f; if (!pedal) letGo(); break; default: break; } }
}
void HeisseLuftProcessor::render(float *l, float *r, int n)
{
    float m[32]; const float loud = blower.chosen() ? blower.down(player.touched(), 5) : juce::jmin(1.0f, cc11 * 4);
    while (n > 0) {
        if (untilControls <= 0) { controls(); untilControls = 32; }
        while (nlate > 0 && late[0].in <= 0) { const Late e = late[0]; std::copy(late + 1, late + nlate, late); nlate--; now(e); }
        const int k = nlate > 0 ? juce::jmin(n, untilControls, late[0].in) : juce::jmin(n, untilControls); for (int i = 0; i < nlate; i++) late[i].in -= k; sinceUp = juce::jmin(sinceUp + k, 1 << 29); const bool live = player.sounding(); player.render(m, k); const float to = juce::Decibels::decibelsToGain(value(VOL), -30.0f);
        for (int i = 0; i < k; i++) {
            vol += (to - vol) * .002f; float x, y; faded += (loud - faded) * .001f; stage.run(m[i] * faded, live, x, y); still = stage.busy() ? 0 : juce::jmin(still + 1, 1 << 30);
            if (still < 4096) { x *= LEVEL; y *= LEVEL; tape.run(x, y); } else x = y = 0; x *= vol; y *= vol;      /* nothing sounds: nothing is computed */
            guard.run(x, y);
            auto safe = [](float v) { return v > .9f ? .9f + .07f * std::tanh((v - .9f) / .07f) : v < -.9f ? -.9f + .07f * std::tanh((v + .9f) / .07f) : v; };
            l[i] = safe(x); r[i] = safe(y); if (!std::isfinite(l[i]) || !std::isfinite(r[i])) { l[i] = r[i] = 0; guard.prepare((float)getSampleRate(), .74f); player.prepare((float)getSampleRate(), bank->notes); stage.clear(); tape.prepare((float)getSampleRate()); nheld = nlate = 0; } }
        l += k; r += k; n -= k; untilControls -= k; }
}
void HeisseLuftProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; tuning.update(); player.tuned = tuning.semis; const int n = buf.getNumSamples(); if (!ready || L.empty()) { buf.clear(); return; }
    auto out = [&](int from, int to) { while (from < to) { const int c = juce::jmin(to - from, (int)L.size()); render(L.data(), R.data(), c);
        if (buf.getNumChannels() >= 2) { buf.copyFrom(0, from, L.data(), c); buf.copyFrom(1, from, R.data(), c); } else if (buf.getNumChannels() == 1) for (int i = 0; i < c; i++) buf.setSample(0, from + i, .5f * (L[(size_t)i] + R[(size_t)i]));
        from += c; } };
    int pos = 0;
    for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { out(pos, at); pos = at; } if (meta.numBytes > 3) continue; const auto m = meta.getMessage(); const bool blew = blower.take(m); if (!midiLearn.handle(m, *this, value(MPE) > .5f && m.getChannel() > 1) && !blew) handle(m); }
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
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); blower.save(st); midiLearn.save(st, *this);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void HeisseLuftProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); blower.load(t); midiLearn.load(t, *this); apvts.replaceState(t); }
}
juce::AudioProcessorEditor *HeisseLuftProcessor::createEditor() { return new HeisseLuftEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new HeisseLuftProcessor(); }
