/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (HEISSE LUFT) */
/* The saxophone close up, its keys follow the player's fingers; below it the deck with PUMPE, whose lights show the breath.
 * All parts are rendered 3D models (tools/design), this code only moves and lights them. */
#pragma once
#include "../common/SwtdPicture.h"
#include "PluginProcessor.h"
#include "Pictures.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdWelcome.h"
#include "SectionZoom.h"

namespace hl_ui {
class Panel;
class Control : public juce::Component      /* a knob: its body lies in the picture, this is what turns with it */
{
public:
    Control(Panel &p, int param, juce::Point<int> centre, float radius);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    const int param; const float radius; float drawn = -1;
private:
    Panel &panel; float start = 0; bool open = false;
};
class Lights : public juce::Component       /* the forty lights round PUMPE */
{
public:
    explicit Lights(Panel &p) : panel(p) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics &) override;
    void tick(float dt);
private:
    Panel &panel; float level = 0, shown = -1, mark = -1;
};
class Works : public juce::Component        /* the window: the saxophone */
{
public:
    explicit Works(Panel &p) : panel(p) { setOpaque(true); }
    void paint(juce::Graphics &) override;
    void step(float dt);
    void fit(int w, int h);
    const juce::Image &whole() const { return out; }
    static void fingers(int note, bool closed[19]);
    enum { KEYS = 19 };                     /* eight cups, six touches, three palm keys, two on the bell */
private:
    void draw(juce::Rectangle<int>); void hand(juce::Rectangle<int>);
    Panel &panel; pics::Rgb state[3]; std::vector<uint8_t> a, b, c, w, w3, warm; juce::Rectangle<int> area[KEYS]; float key[KEYS] {}, drawn[KEYS] {}, glow[KEYS] {}, dglow[KEYS] {}; juce::Image out, screen; bool first = true;
    static constexpr int TX = 10, TY = 4; juce::Rectangle<int> tileArea(int i) const;
};
class Breath : public swtd::BreathKey      /* what blows the saxophone: a plate at the foot of the window, and a thread of light as long as the breath that comes in */
{
public:
    explicit Breath(Panel &);
private:
    void draw(juce::Graphics &, const juce::String &says, float level, bool over) override;
    Panel &panel;
};
class Help : public swtd::HelpButton
{
public:
    using swtd::HelpButton::HelpButton;
    void paint(juce::Graphics &) override;
};
/* SAG and TAPE: a small display beside the name, a click goes one further */
class Switch : public juce::Component
{
public:
    Switch(Panel &p, int q, juce::Rectangle<int> r) : param(q), panel(p) { setBounds(r); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    void paint(juce::Graphics &) override; void mouseDown(const juce::MouseEvent &) override; void mouseEnter(const juce::MouseEvent &) override { repaint(); } void mouseExit(const juce::MouseEvent &) override { repaint(); }
    void tick();
    const int param;
private:
    Panel &panel; float drawn = -1; bool learning = false;
};
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 1024;
    explicit Panel(HeisseLuftProcessor &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(int dir);
    void askName();
    juce::String at(juce::Point<int>) const;
    juce::String soundName() const { const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale, double near = 0);     /* near: the size under a section zoom, 0: none */
    static std::vector<szoom::Section> sections();
    void show(int p); void say(const juce::String &t, double ms = 1300);
    void tick(float dt);
    HeisseLuftProcessor &proc;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Switch> switches; Works works; Lights lights;
    Breath blows;
    swtd::KofiButton kofi; Help help { "heisse-luft" };
    struct Look { juce::Image back, lit; double px = 0; };      /* the front, made for one size */
    const Look &look() const { return zoomed && closer.px > 0 ? closer : plain; }
    juce::Image tag; juce::Typeface::Ptr face;
private:
    static void make(Look &, double s);
    Look plain, closer; bool zoomed = false;
    void timerCallback() override;
    void menu(); void done(bool keep);
    juce::TextEditor entry; int shown = -1; juce::String seen, note; double noteEnd = 0, last = 0;
};
}
class HeisseLuftEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HeisseLuftEditor(HeisseLuftProcessor &);
    ~HeisseLuftEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff060606)); }
    void resized() override;
    void sharp() { stopTimer(); timerCallback(); timerCallback(); }
    hl_ui::Panel panel;
    szoom::Driver zoom;                      /* (after the panel: gone before it) */
    juce::Component *welcomeCard() const { return card.get(); }
private:
    void timerCallback() override; double wanted() const;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card;
    double nearBefore = 0; bool ready = false; HeisseLuftProcessor &proc;
    swtd::SoftWindow softWindow { *this };      /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HeisseLuftEditor)
};
