/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (HEISSE LUFT) */
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "room.h"
#include "tape.h"
#include "SwtdMidiLearn.h"
#include "SwtdBreath.h"
#include "SwtdTuning.h"

namespace hlp {
enum Param { BOTTOM, MOUTH, AIR, GROWL, PUMPE, SCOOP, VIB, ROOM, VOL, MPE, TAPE, SAG, NPARAM };
juce::String shownAs(int param, float value);
inline bool ofTheSound(int p) { return p != VOL && p != MPE && p != SAG; }
struct Def { const char *id, *name; float lo, hi, def; };
inline const Def DEF[NPARAM] = {
    { "bottom", "BOTTOM", 0, 1, .5f }, { "mouth", "MOUTH", 0, 1, .5f }, { "air", "AIR", 0, 1, .5f }, { "growl", "GROWL", 0, 1, .35f }, { "pumpe", "PUMPE", 0, 1, .5f },
    { "scoop", "SCOOP", 0, 1, .35f }, { "vib", "VIBRATO", 0, 1, .5f }, { "room", "ROOM", 0, 1, .5f }, { "vol", "VOLUME", -30, 12, 0 }, { "mpe", "MPE", 0, 1, 1 }, { "tape", "TAPE", 0, 3, 1 }, { "sag", "SAG", 0, 3, 2 } };
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", {} },
        { "LAST TRAIN", { { BOTTOM, .62f }, { MOUTH, .42f }, { AIR, .80f }, { GROWL, .08f }, { PUMPE, .36f }, { SCOOP, .52f }, { VIB, .62f }, { ROOM, .52f }, { TAPE, 2 } } },      /* a ballad, half breath */
        { "ROOFTOP", { { BOTTOM, .36f }, { MOUTH, .72f }, { AIR, .30f }, { GROWL, .78f }, { PUMPE, .66f }, { SCOOP, .46f }, { VIB, .56f }, { ROOM, .50f } } },          /* the lungs out */
        { "BASEMENT", { { BOTTOM, .92f }, { MOUTH, .34f }, { AIR, .44f }, { GROWL, .22f }, { PUMPE, .47f }, { SCOOP, .12f }, { VIB, .20f }, { ROOM, .26f }, { TAPE, 2 } } },        /* low lines */
        { "NIGHT RAIN", { { BOTTOM, .52f }, { MOUTH, .50f }, { AIR, .56f }, { GROWL, .14f }, { PUMPE, .52f }, { SCOOP, .60f }, { VIB, .70f }, { ROOM, .90f }, { TAPE, 2 } } } };        /* slow and singing, the whole city as the room */
    return p;
}
/* the recorded notes, unpacked once for all instances */
struct Bank { Bank(); std::vector<std::vector<int16_t>> d; hl::Data notes[hl::NNOTES]; bool good = false; };
}
class HeisseLuftProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    HeisseLuftProcessor();
    /* another sound picked in the window: every knob it turns is one gesture for the host */
    struct Turning { HeisseLuftProcessor &p; explicit Turning(HeisseLuftProcessor &q) : p(q) { for (int i = 0; i < hlp::NPARAM; i++) if (hlp::ofTheSound(i)) swtd::gestureBegin(p.param(i)); } ~Turning() { for (int i = 0; i < hlp::NPARAM; i++) if (hlp::ofTheSound(i)) swtd::gestureEnd(p.param(i)); } };
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "HEISSE LUFT"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 10.0; }
    int getNumPrograms() override { return (int)hlp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? hlp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    float breath() const { return breathShown.load(); }      /* for the picture: how hard it is blown */
    int phrases() const { return player.phrases; }
    int fingered() const { return noteShown.load(); }         /* and the key the fingers hold, -1: none */
    bool notesGood() const { return bank->good; }
    float passed() const { return guard.g; }
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    swtd::Breath blower;      /* what blows: velocity and everything on top, or one chosen controller */
    juce::AudioProcessorValueTreeState apvts;
private:
    swtd::Tuning tuning;                                                /* M1CR0 or another MTS-ESP master sets the scale */
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &); void play(int note, float vel, int ch); void stop(int note); void silence(); void letGo(); void controls(); void render(float *, float *, int);
    juce::SharedResourcePointer<hlp::Bank> bank; hl::Player player; hl::Stage stage; hl::Guard guard; hl::Tape tape; int still = 1 << 30;
    struct Down { int note; float vel; int ch; }; Down held[32] {}; int nheld = 0; bool pedal = false, waits[128] {}, isDown[128] {};
    /* SAG: what the fingers do reaches him a little later, always in order */
    struct Late { int in, note; float vel; int ch; bool apart; } late[32] {}; int nlate = 0; float lastWait = 0; hl::Rng dice; int sinceUp = 0;      /* samples since the last key came up: whether a note is bound is decided by the keys, not by what SAG makes of them */
    void later(int note, float vel, int ch, bool tied = false); void now(const Late &);
    float faded = 1, cc11 = 1, cc2 = -1, wheel = 0, vol = 1; int untilControls = 0; bool ready = false;
    juce::RangedAudioParameter *params[hlp::NPARAM] {}; std::atomic<float> *raw[hlp::NPARAM] {}; std::atomic<float> breathShown { 0 }; std::atomic<int> noteShown { -1 };
    juce::CriticalSection nameLock; juce::String user; std::vector<float> L, R;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HeisseLuftProcessor)
};
