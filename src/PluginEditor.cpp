/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (HEISSE LUFT) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
using namespace hl_ui; using namespace hlp; using juce::Colour;

/* the layout is that of tools/design/front.py and sax.py */
namespace {
const Colour AMBER(0xffffb25c), INK(0xffffd09a);      /* one light for everything that shines */
constexpr int YK = 844, PX = 750, PY = 828; constexpr float RK = 40, RP = 63;
struct Place { int param, x; }; constexpr Place KNOBS[8] = { { BOTTOM, 126 }, { MOUTH, 256 }, { AIR, 386 }, { GROWL, 516 }, { SCOOP, 984 }, { VIB, 1114 }, { ROOM, 1244 }, { VOL, 1374 } };
const juce::Rectangle<int> WINDOW(50, 44, 1400, 576), DISPLAY(1111, 650, 346, 32), PREV(1111, 650, 32, 32), NEXT(1430, 650, 27, 32), SAVE(1374, 650, 54, 32), NAME(1143, 650, 231, 32), LIT(640, 718, 220, 222);
}

Control::Control(Panel &p, int pr, juce::Point<int> c, float r) : param(pr), radius(r), panel(p) { const int e = juce::roundToInt(r) + 14; setBounds(c.x - e, c.y - e, 2 * e, 2 * e); setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { const float c = (float)getWidth() * 0.5f; return juce::Point<float>((float)x + .5f, (float)y + .5f).getDistanceFrom({ c, c }) < radius + 5; }
/* the line, and the traces of use that turn with it: every knob its own */
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); drawn = pr->getValue(); const float c = (float)getWidth() * 0.5f; const bool big = param == PUMPE; const float turn = juce::degreesToRadians(drawn * 270.0f - 135.0f), cap = big ? radius : radius * .88f;
    { juce::Graphics::ScopedSaveState keep(g); g.addTransform(juce::AffineTransform::rotation(turn, c, c)); juce::Random r(param * 7919 + 13);
      { juce::Graphics::ScopedSaveState in(g); juce::Path round; round.addEllipse(c - cap, c - cap, 2 * cap, 2 * cap); g.reduceClipRegion(round);
        const float a = r.nextFloat() * 6.28f, d = cap * (0.25f + 0.4f * r.nextFloat()), mx = c + d * std::cos(a), my = c + d * std::sin(a), m = cap * (0.45f + 0.35f * r.nextFloat());
        g.setGradientFill(juce::ColourGradient(Colour(0xff6d5c46).withAlpha(0.06f + 0.07f * r.nextFloat()), mx, my, Colour(0x006d5c46), mx + m, my, true)); g.fillEllipse(mx - m, my - m, 2 * m, 2 * m);
        for (int i = 4 + r.nextInt(5); i > 0; i--) { const float b = r.nextFloat() * 6.28f, e = cap * 0.9f * r.nextFloat(), x = c + e * std::cos(b), y = c + e * std::sin(b), w = r.nextFloat() * 6.28f, l = cap * (0.15f + 0.5f * r.nextFloat()); g.setColour((r.nextInt(3) ? juce::Colours::white : juce::Colours::black).withAlpha(0.05f + 0.11f * r.nextFloat())); g.drawLine(x, y, x + l * std::cos(w), y + l * std::sin(w), 0.5f); } }
      /* the line is milled into the cap: dark, its lower edge catches light */
      const juce::Rectangle<float> line = big ? juce::Rectangle<float>(c - 2.1f, c - 57.8f, 4.2f, 7.8f) : juce::Rectangle<float>(c - 2.0f, c - 34.0f, 4.0f, 22.5f);
      g.setColour(juce::Colours::white.withAlpha(0.35f)); g.fillRoundedRectangle(line.expanded(.5f), 1.6f); g.setColour(Colour(0xff0b0a09)); g.fillRoundedRectangle(line, 1.2f); }
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { g.setColour(AMBER); g.drawEllipse(c - radius - 6, c - radius - 6, 2 * radius + 12, 2 * radius + 12, 2.5f); }
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; swtd::gestureBegin(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f));
    if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v);
}
void Control::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; swtd::gestureEnd(panel.proc.param(param)); if (!isMouseOver()) panel.show(-1); }
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}

/* ---- the breath: the lights that are lit come out of the second picture, with their glow. Silent, one of them shows where PUMPE stands */
void Lights::tick(float dt)
{
    const float to = panel.proc.breath(); level += (to - level) * juce::jmin(1.0f, dt * (to > level ? 30.0f : 9.0f)); if (level < 0.002f) level = 0; const float m = panel.proc.value(PUMPE);
    if (std::abs(level - shown) > 0.003f || (level == 0 && shown != 0) || std::abs(m - mark) > 1e-4f) { shown = level; mark = m; repaint(); }
}
void Lights::paint(juce::Graphics &g)
{
    const auto &lit = panel.look().lit; const auto all = getLocalBounds().toFloat(); const float cx = (float)(PX - getX()), cy = (float)(PY - getY()); const float at = mark * 40, own = juce::jmax(0.0f, 1 - level * 12) * 0.75f;
    for (int k = 0; k <= 40; k++) {
        const float on = juce::jlimit(0.0f, 1.0f, level * 41 - (float)k), near = own * juce::jlimit(0.0f, 1.0f, 1 - std::abs((float)k - at)), i = juce::jmax(on, near); if (i < 0.02f) continue;
        const float a = juce::degreesToRadians(225.0f - 270.0f * (float)k / 40), x = cx + 71 * std::cos(a), y = cy - 71 * std::sin(a);
        { juce::Graphics::ScopedSaveState keep(g); juce::Path p; p.addEllipse(x - 3.1f, y - 3.1f, 6.2f, 6.2f); g.reduceClipRegion(p); g.setOpacity(i); if (lit.isValid()) g.drawImage(lit, all); }
        g.setGradientFill(juce::ColourGradient(AMBER.withAlpha(0.42f * i), x, y, AMBER.withAlpha(0.0f), x + 8, y, true)); g.fillEllipse(x - 8, y - 8, 16, 16); }
}

/* ---- the saxophone. three pictures: all keys up, half way, down; every key takes its own mixture of them */
/* the fingering of a tenor: it reads a ninth higher than it sounds */
void Works::fingers(int n, bool c[KEYS])
{
    for (int i = 0; i < KEYS; i++) c[i] = false; if (n < 0) return;
    const int w = n + 14, s = w % 12; const bool deep = w < 62; bool l1, l2, l3, r1 = false, r2 = false, r3 = false;
    if (deep) l1 = l2 = l3 = r1 = r2 = r3 = true;                                  /* C sharp and below: everything down */
    else { l1 = s != 1 && s != 0; l2 = s == 0 || (s <= 9 && s > 1); l3 = s <= 8 && s > 1; r1 = s <= 5 && s > 1; r2 = (s <= 4 && s > 1) || s == 6; r3 = s <= 3 && s > 1; }
    if (w >= 86) { l1 = l2 = l3 = r1 = r2 = r3 = false; c[14] = true; c[15] = w >= 87; c[16] = w >= 88; if (w >= 90) { l1 = w % 2 == 0; l2 = w % 3 != 0; } }      /* the palm keys; above them the tricks */
    const bool rh = r1 || r2 || r3; c[8] = l1; c[9] = l2; c[10] = l3; c[11] = r1; c[12] = r2; c[13] = r3;
    c[0] = l1 || l2; c[1] = l1 || l2; c[2] = l2; c[3] = l3; c[4] = rh; c[5] = r1; c[6] = r2; c[7] = r3; c[17] = w <= 59; c[18] = w <= 58;
}
juce::Rectangle<int> Works::tileArea(int i) const { const int x = i % TX, y = i / TX, wd = out.getWidth(), h = out.getHeight(); return juce::Rectangle<int>::leftTopRightBottom(x * wd / TX, y * h / TY, (x + 1) * wd / TX, (y + 1) * h / TY); }
void Works::fit(int wd, int h)
{
    static const char *const N[3] = { "sax0_jpg", "sax1_jpg", "sax2_jpg" }; pics::each(3, [&](int i) { state[i] = pics::sized(N[i], wd, h); });
    /* where each key moves something, in the picture's 1400 x 576 */
    static constexpr float ST[8][2] = { { 85, 56 }, { 228, 59 }, { 378, 62 }, { 538, 66 }, { 762, 72 }, { 938, 77 }, { 1124, 82 }, { 1322, 87 } }, TO[6] = { 158, 303, 458, 850, 1031, 1223 }, PA[3] = { 65, 225, 385 };
    juce::Rectangle<float> r[KEYS]; for (int i = 0; i < 8; i++) r[i] = { ST[i][0] - ST[i][1] - 10, 268, 2 * ST[i][1] + 26, 200 }; for (int i = 0; i < 6; i++) r[8 + i] = { TO[i] - 38, 190, 76, 66 }; for (int i = 0; i < 3; i++) r[14 + i] = { PA[i] - 32, 78, 200, 100 }; r[17] = { 1018, 0, 190, 140 }; r[18] = { 1276, 0, 124, 140 };
    const float u = 1400.0f / (float)wd, soft = 7; const size_t n = (size_t)(wd * h); a.assign(n, 0); b.assign(n, 0); c.assign(n, 0); w.assign(n, 255); w3.assign(n, 0); warm.assign(n, 0); int x0[KEYS], y0[KEYS], x1[KEYS], y1[KEYS]; for (int i = 0; i < KEYS; i++) { x0[i] = wd; y0[i] = h; x1[i] = y1[i] = 0; }
    for (int y = 0; y < h; y++) for (int x = 0; x < wd; x++) {      /* every pixel follows the key whose place is nearest; on the borders two or three, softly */
        const float px = ((float)x + .5f) * u, py = ((float)y + .5f) * u; float d0 = 1e9f, d1 = 1e9f, d2 = 1e9f; int p = 0, q = 0, o = 0;
        for (int i = 0; i < KEYS; i++) { const float dx = juce::jmax(r[i].getX() - px, px - r[i].getRight()), dy = juce::jmax(r[i].getY() - py, py - r[i].getBottom()), d = dx > 0 && dy > 0 ? std::sqrt(dx * dx + dy * dy) : juce::jmax(dx, dy); if (d < d0) { d2 = d1; o = q; d1 = d0; q = p; d0 = d; p = i; } else if (d < d1) { d2 = d1; o = q; d1 = d; q = i; } else if (d < d2) { d2 = d; o = i; } }
        const size_t at = (size_t)(y * wd + x); a[at] = (uint8_t)p; b[at] = (uint8_t)q; const float e1 = juce::jmax(0.0f, 1 - (d1 - d0) / soft), e2 = juce::jmax(0.0f, 1 - (d2 - d0) / soft), all = 1 + e1 + e2; c[at] = (uint8_t)o; w3[at] = (uint8_t)juce::roundToInt(255 * e2 / all); w[at] = (uint8_t)juce::jlimit(0, 255 - w3[at], juce::roundToInt(255 / all));
        {   /* the glow lies on the metal of the key itself and runs out softly round it */
            float d = 1e9f; auto to = [&](float x0_, float y0_, float x1_, float y1_, float rad) { const float vx = x1_ - x0_, vy = y1_ - y0_, t = juce::jlimit(0.0f, 1.0f, ((px - x0_) * vx + (py - y0_) * vy) / juce::jmax(1.0f, vx * vx + vy * vy)); d = juce::jmin(d, juce::jmax(0.0f, std::hypot(px - x0_ - t * vx, py - y0_ - t * vy) - rad)); };
            for (int z : { p, q, o }) { if (z < 8) { to(ST[z][0], 316, ST[z][0], 316, ST[z][1]); to(ST[z][0], 316, ST[z][0], 446, 11); } else if (z < 14) to(TO[z - 8] + 3, 226, TO[z - 8] + 3, 226, 30); else if (z < 17) { to(PA[z - 14] + 20, 158, PA[z - 14] + 70, 120, 10); to(PA[z - 14] + 70, 120, PA[z - 14] + 132, 104, 20); } else { const float cx = z == 17 ? 1111.0f : 1376.0f; to(cx, 34, cx, 34, 78); } }
            warm[at] = (uint8_t)juce::roundToInt(255 * std::exp(-(d / 22) * (d / 22))); }
        for (int i : { p, q, o }) { if ((i == q && w[at] == 255) || (i == o && w3[at] == 0)) continue; x0[i] = juce::jmin(x0[i], x); x1[i] = juce::jmax(x1[i], x + 1); y0[i] = juce::jmin(y0[i], y); y1[i] = juce::jmax(y1[i], y + 1); } }
    for (int i = 0; i < KEYS; i++) area[i] = juce::Rectangle<int>::leftTopRightBottom(x0[i], y0[i], x1[i], y1[i]);
    out = juce::Image(juce::Image::RGB, wd, h, false, juce::SoftwareImageType()); screen = juce::Image(juce::Image::ARGB, wd, h, true, juce::NativeImageType()); draw(out.getBounds()); hand(out.getBounds()); repaint();
}
void Works::step(float dt)
{
    if (!out.isValid()) return;
    bool c[KEYS]; fingers(panel.proc.fingered(), c); const float breath = panel.proc.breath(); juce::RectangleList<int> dirty;
    for (int i = 0; i < KEYS; i++) {
        const float to = c[i] ? 1.0f : 0.0f, go = dt * (to > key[i] ? 24.0f : 14.0f); key[i] = first ? to : to > key[i] ? juce::jmin(to, key[i] + go) : juce::jmax(to, key[i] - go);
        const float g = c[i] ? breath : 0.0f; glow[i] += (g - glow[i]) * juce::jmin(1.0f, dt * (g > glow[i] ? 16.0f : 7.0f)); if (glow[i] < 0.004f && g == 0) glow[i] = 0;
        if (std::abs(key[i] - drawn[i]) > 1e-4f || std::abs(glow[i] - dglow[i]) > 0.025f || (glow[i] == 0 && dglow[i] != 0)) { drawn[i] = key[i]; dglow[i] = glow[i]; dirty.add(area[i]); } }
    first = false; if (dirty.isEmpty()) return;
    dirty.consolidate(); for (auto &q : dirty) draw(q);
    for (auto &q : dirty) hand(q);
}
/* the changed part goes to the screen's kind of picture, field by field, pixel on pixel. The window is then drawn as ONE picture: fields drawn side by side
   at a size between two pixels showed their edges as a grid */
void Works::hand(juce::Rectangle<int> q)
{
    const float s = (float)getWidth() / (float)out.getWidth(); juce::Graphics g(screen);
    for (int i = 0; i < TX * TY; i++) { const auto t = tileArea(i); if (!t.intersects(q)) continue; g.drawImageAt(pics::finished(out.getClippedImage(t).createCopy()), t.getX(), t.getY()); repaint((t.toFloat() * s).getSmallestIntegerContainer().expanded(1)); }
}
void Works::draw(juce::Rectangle<int> q)
{
    const int wd = out.getWidth(); q = q.getIntersection(out.getBounds()); if (q.isEmpty()) return;
    struct Part { int m[3], r, g, b; } part[KEYS];
    for (int i = 0; i < KEYS; i++) { const float k = drawn[i], o = juce::jmax(0.0f, 1 - 2 * k), c = juce::jmax(0.0f, 2 * k - 1), l = dglow[i]; auto &p = part[i]; p.m[0] = (int)(4096 * o); p.m[2] = (int)(4096 * c); p.m[1] = 4096 - p.m[0] - p.m[2]; p.r = juce::roundToInt(256 * (1 + .34f * l)); p.g = juce::roundToInt(256 * (1 + .22f * l)); p.b = juce::roundToInt(256 * (1 + .07f * l)); }
    juce::Image::BitmapData o(out, q.getX(), q.getY(), q.getWidth(), q.getHeight(), juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < q.getHeight(); y++) {
        size_t s = (size_t)((y + q.getY()) * wd + q.getX()); uint8_t *d = o.getLinePointer(y); const uint8_t *p0 = &state[0].p[s * 3], *p1 = &state[1].p[s * 3], *p2 = &state[2].p[s * 3];
        for (int x = 0; x < q.getWidth(); x++, s++, p0 += 3, p1 += 3, p2 += 3, d += o.pixelStride) {
            Part u = part[a[s]]; const int h = warm[s]; if (const int f = w[s]; f < 255) { const Part &v = part[b[s]], &t = part[c[s]]; const int f3 = w3[s], f2 = 255 - f - f3; auto mix = [=](int i, int j, int k) { return (i * f + j * f2 + k * f3) / 255; }; for (int k = 0; k < 3; k++) u.m[k] = mix(u.m[k], v.m[k], t.m[k]); u.r = mix(u.r, v.r, t.r); u.g = mix(u.g, v.g, t.g); u.b = mix(u.b, v.b, t.b); }
            auto one = [&](int k) { return (p0[k] * u.m[0] + p1[k] * u.m[1] + p2[k] * u.m[2] + 2048) >> 12; };
            d[juce::PixelRGB::indexR] = (uint8_t)juce::jmin(255, one(0) * (256 + ((u.r - 256) * h >> 8)) >> 8); d[juce::PixelRGB::indexG] = (uint8_t)juce::jmin(255, one(1) * (256 + ((u.g - 256) * h >> 8)) >> 8); d[juce::PixelRGB::indexB] = (uint8_t)juce::jmin(255, one(2) * (256 + ((u.b - 256) * h >> 8)) >> 8); } }
}
void Works::paint(juce::Graphics &g)
{
    if (!out.isValid()) { g.fillAll(Colour(0xff060606)); return; }
    g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); g.drawImageTransformed(screen, juce::AffineTransform::scale((float)getWidth() / (float)out.getWidth()));
}

Breath::Breath(Panel &p) : swtd::BreathKey(p.proc.blower, "WHAT BLOWS THE SAXOPHONE"), panel(p) {}
void Breath::draw(juce::Graphics &g, const juce::String &says, float level, bool over)
{
    const auto r = getLocalBounds().toFloat().reduced(1); g.setGradientFill(juce::ColourGradient(Colour(0xff120e09).brighter(over ? 0.10f : 0.0f), r.getCentreX(), r.getCentreY(), Colour(0xff060504), r.getX(), r.getY(), true)); g.fillRoundedRectangle(r, 5);
    const auto in = r.reduced(15, 0).withTrimmedBottom(level < 0 ? 0.0f : 3.0f); auto lit = [&](juce::Rectangle<float> r, juce::Justification j) { for (int i = 0; i < 8; i++) { const float q = (float)i * juce::MathConstants<float>::pi / 4; g.setColour(AMBER.withAlpha(0.055f)); g.drawText(says, r.translated(2.2f * std::cos(q), 2.2f * std::sin(q)), j, false); } g.setColour(over ? INK.brighter(0.2f) : INK); g.drawText(says, r, j, false); };
    g.setFont(juce::Font(juce::FontOptions(panel.face)).withHeight(16).withExtraKerningFactor(0.06f)); g.setColour(AMBER.withAlpha(0.8f)); g.drawText("BREATH", in, juce::Justification::centredLeft, false);
    g.setFont(juce::Font(juce::FontOptions(panel.face)).withHeight(21).withExtraKerningFactor(0.06f)); lit(in, juce::Justification::centredRight);
    { juce::Graphics::ScopedSaveState s(g); juce::Path c; c.addRoundedRectangle(r, 5); g.reduceClipRegion(c); g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.09f), r.getX() + 40, r.getY(), juce::Colours::transparentWhite, r.getX() + 62, r.getBottom() + 6, false)); g.fillRect(r); }
    g.setColour(AMBER.withAlpha(over ? 1.0f : 0.72f)); g.drawRoundedRectangle(r, 5, 1.2f); if (level >= 0) thread(g, { in.getX(), r.getBottom() - 6.5f, in.getWidth(), 2 }, level, AMBER.withAlpha(0.18f), AMBER, INK);
}
Panel::Panel(HeisseLuftProcessor &p) : proc(p), works(*this), lights(*this), blows(*this)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("BarlowSemiBold_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    works.setBounds(WINDOW); addAndMakeVisible(works); lights.setBounds(LIT); addAndMakeVisible(lights);
    for (auto &k : KNOBS) addAndMakeVisible(controls.add(new Control(*this, k.param, { k.x, YK }, RK))); addAndMakeVisible(controls.add(new Control(*this, PUMPE, { PX, PY }, RP)));
    help.withManual(kManual, "HEISSE LUFT"); help.setBounds(293, 653, 26, 26); addAndMakeVisible(help); kofi.setBounds(329, 653, 26, 26); addAndMakeVisible(kofi);
    blows.setBounds(W / 2 - 138, 570, 276, 36); addAndMakeVisible(blows);
    addAndMakeVisible(switches.add(new Switch(*this, SAG, { 434, 650, 178, 32 }))); addAndMakeVisible(switches.add(new Switch(*this, TAPE, { 888, 650, 178, 32 })));
    tag = pics::load("swtdr34mztag_png");
    entry.setBounds(NAME.reduced(2, 2)); entry.setFont(juce::Font(juce::FontOptions(face)).withHeight(20)); entry.setJustification(juce::Justification::centred); entry.setIndents(4, 0); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", AMBER.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff15110b)); entry.setColour(juce::TextEditor::outlineColourId, AMBER.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, AMBER); entry.setColour(juce::TextEditor::textColourId, INK); entry.setColour(juce::TextEditor::highlightColourId, AMBER.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry);
    startTimerHz(60);
}
void Switch::tick() { auto *p = panel.proc.param(param); const bool l = panel.proc.midiLearn.isLearning(p->getParameterIndex()); if (std::abs(p->getValue() - drawn) > 1e-5f || l != learning) { learning = l; repaint(); } }
void Switch::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    const int k = (juce::roundToInt(panel.proc.value(param)) + 1) % 4; swtd::gestureTouch(this, p); p->setValueNotifyingHost((float)k / 3.0f); if (param == SAG) winsize::keep("sag", k); repaint();
}
void Switch::paint(juce::Graphics &g)
{
    const auto r = getLocalBounds().toFloat(); drawn = panel.proc.param(param)->getValue(); const int k = juce::roundToInt(drawn * 3); const float lit = learning ? 0.5f : k == 0 ? 0.45f : 1.0f;
    g.setGradientFill(juce::ColourGradient(Colour(0xff120e09).brighter(isMouseOver() ? 0.10f : 0.0f), r.getCentreX(), r.getCentreY(), Colour(0xff060504), r.getX(), r.getY(), true)); g.fillRoundedRectangle(r, 4);
    const auto name = r.withTrimmedLeft(14).withWidth(48), val = r.withTrimmedLeft(66).withTrimmedRight(10); const juce::String t = shownAs(param, (float)k);
    g.setFont(juce::Font(juce::FontOptions(panel.face)).withHeight(16).withExtraKerningFactor(0.06f)); g.setColour(AMBER.withAlpha(0.8f)); g.drawText(DEF[param].name, name, juce::Justification::centredLeft, false);
    g.setFont(juce::Font(juce::FontOptions(panel.face)).withHeight(21).withExtraKerningFactor(0.06f));
    if (k > 0) for (int i = 0; i < 8; i++) { const float a = (float)i * juce::MathConstants<float>::pi / 4; g.setColour(AMBER.withAlpha(0.055f)); g.drawText(t, val.translated(2.2f * std::cos(a), 2.2f * std::sin(a)), juce::Justification::centredRight, false); }
    g.setColour(INK.withMultipliedAlpha(lit)); g.drawText(t, val, juce::Justification::centredRight, false);
    { juce::Graphics::ScopedSaveState s(g); juce::Path c; c.addRoundedRectangle(r, 4); g.reduceClipRegion(c); g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.09f), r.getX() + 40, r.getY(), juce::Colours::transparentWhite, r.getX() + 62, r.getBottom() + 6, false)); g.fillRect(r); }
}
/* a section: the knobs under its name, the name itself is the click */
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v; for (auto q : { std::pair<float, float> { 191, 1 }, { 451, 1 }, { 1049, 1 }, { 1309, 1 } }) v.push_back({ { q.first - 128, 724, 256, 224 }, juce::Rectangle<float>(120, 24).withCentre({ q.first, 744 }) });
    v.push_back({ { 600, 716, 300, 258 }, juce::Rectangle<float>(100, 24).withCentre({ 750, 957 }) }); return v;
}
void Panel::fit(double s, double near)
{
    auto at = [s](int v) { return juce::jmax(1, juce::roundToInt(v * s)); }; bool changed = zoomed != (near > 0); zoomed = near > 0; near = juce::jmin(near, 2.0);
    if (std::abs(s - plain.px) > 1e-4) { works.fit(at(WINDOW.getWidth()), at(WINDOW.getHeight())); make(plain, s); changed = true; }
    if (zoomed && near <= s) near = s;
    if (zoomed && std::abs(near - closer.px) > 1e-4) { make(closer, near); changed = true; }
    if (changed) repaint();
}
void Panel::make(Look &l, double s)
{
    auto at = [s](int v) { return juce::jmax(1, juce::roundToInt(v * s)); }; l.px = s;
    l.back = pics::finished(pics::image(pics::sized("panel_jpg", at(W), at(H)))); l.lit = pics::finished(pics::image(pics::sized("lit_jpg", at(LIT.getWidth()), at(LIT.getHeight()))));
}
void Panel::paint(juce::Graphics &g)
{
    if (const auto &back = look().back; back.isValid()) g.drawImage(back, getLocalBounds().toFloat()); else g.fillAll(Colour(0xff060606));
    if (tag.isValid()) { g.setOpacity(0.92f); g.drawImage(tag, juce::Rectangle<float>(56, 654, 202, 24), juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid); g.setOpacity(1.0f); }
    const auto r = DISPLAY.toFloat(); g.setGradientFill(juce::ColourGradient(Colour(0xff120e09), r.getCentreX(), r.getCentreY(), Colour(0xff060504), r.getX(), r.getY(), true)); g.fillRoundedRectangle(r, 4);
    const juce::String t = !proc.notesGood() ? juce::String("THE NOTES ARE MISSING") : shown >= 0 ? juce::String(DEF[shown].name) + "   " + shownAs(shown, proc.value(shown)) : note.isNotEmpty() ? note : soundName();
    { auto f = juce::Font(juce::FontOptions(face)).withHeight(21).withExtraKerningFactor(0.06f); const float w = juce::GlyphArrangement::getStringWidth(f, t), room = (float)NAME.getWidth() - 8; if (w > room) f = f.withHeight(juce::jmax(12.0f, 21 * room / w)); g.setFont(f); }
    for (int i = 0; i < 8; i++) { const float a = (float)i * juce::MathConstants<float>::pi / 4; g.setColour(AMBER.withAlpha(0.055f)); g.drawText(t, NAME.toFloat().translated(2.2f * std::cos(a), 2.2f * std::sin(a)), juce::Justification::centred, false); }
    g.setColour(INK); g.drawText(t, NAME, juce::Justification::centred, false);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 4, c.y - 7, c.x - d * 4, c.y + 7, c.x + d * 7, c.y); g.setColour(AMBER.withAlpha(0.9f)); g.fillPath(p); };
    arrow(PREV, -1); arrow(NEXT, 1);
    g.setColour(AMBER.withAlpha(0.8f)); g.setFont(juce::Font(juce::FontOptions(face)).withHeight(14).withExtraKerningFactor(0.06f)); g.drawText(entry.isVisible() ? "OK" : "SAVE", SAVE, juce::Justification::centred, false); g.drawRoundedRectangle(SAVE.toFloat().withSizeKeepingCentre(46, 20), 4, 1.0f);
    { juce::Graphics::ScopedSaveState s(g); juce::Path c; c.addRoundedRectangle(r, 4); g.reduceClipRegion(c); g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.09f), r.getX() + 60, r.getY(), juce::Colours::transparentWhite, r.getX() + 90, r.getBottom() + 6, false)); g.fillRect(r); }
}
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    HeisseLuftProcessor::Turning all(proc); if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY);
    if (keep) { note = userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED"; noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; }
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, MPEITEM, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program);
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder"); m.addSeparator(); m.addItem(MPEITEM, "MPE (a breath for every finger)", true, proc.value(MPE) > .5f);
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), [me, own, u](int r) {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) { HeisseLuftProcessor::Turning all(p); userpresets::load(p, own[r - OWN]); }
        else if (r >= FACTORY) { HeisseLuftProcessor::Turning all(p); p.setCurrentProgram(r - FACTORY); }
        else if (r == MPEITEM) { auto *q = p.param(MPE); swtd::gestureTouch(me.getComponent(), q); q->setValueNotifyingHost(q->getValue() > .5f ? 0.0f : 1.0f); me->say(juce::String("MPE   ") + shownAs(MPE, p.value(MPE))); }
        else if (r == ASK) me->askName();
        else if (r == OVER) { me->note = userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"; me->noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; me->repaint(DISPLAY); }
        else if (r == DEL) { userpresets::file(u).moveToTrash(); HeisseLuftProcessor::Turning all(p); p.setCurrentProgram(p.program); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
juce::String Panel::at(juce::Point<int> p) const { return SAVE.contains(p) ? "SAVE" : NAME.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const auto at = e.getPosition();
    if (SAVE.contains(at)) { if (entry.isVisible()) done(true); else askName(); }
    else if (PREV.contains(at)) step(-1);
    else if (NEXT.contains(at)) step(1);
    else if (DISPLAY.contains(at)) menu();
    else done(false);
}
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1); const bool over = isMouseOver();
    g.setColour(Colour(0xff0c0a08).withAlpha(over ? 1.0f : 0.85f)); g.fillEllipse(c); g.setColour(AMBER.withAlpha(over ? 1.0f : 0.8f)); g.drawEllipse(c.reduced(0.6f), 1.2f);
    g.setFont(juce::Font(juce::FontOptions(c.getWidth() * 0.68f, juce::Font::bold))); g.drawText("?", c.translated(0, -0.3f), juce::Justification::centred);
}
void Panel::tick(float dt)
{
    works.step(dt); lights.tick(dt);
    blows.tick();
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    for (auto *s : switches) s->tick();
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (seen != soundName()) { seen = soundName(); repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

HeisseLuftEditor::HeisseLuftEditor(HeisseLuftProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, Colour(0xffffb25c), Colour(0xffffb25c)), proc(p)
{
    addAndMakeVisible(panel); zoom.setSections(Panel::sections());
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "heisse-luft", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<hl_ui::Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *s = dynamic_cast<hl_ui::Switch *>(&c)) f.label = DEF[s->param].name;
        else if (&c == &panel.works) f.label = "THE WORKS";
        else if (&c == &panel.blows) f.label = "BREATH";
        else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("HEISSE LUFT", false);
    if (welcome::pending("HEISSE LUFT")) {
        welcome::Card::Info i; i.plugin = "HEISSE LUFT"; i.title = "Heisse Luft"; i.signature = { "LAST TRAIN", "ROOFTOP", "BASEMENT" }; i.glow = Colour(0xffffb25c);
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<HeisseLuftEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
HeisseLuftEditor::~HeisseLuftEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double HeisseLuftEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void HeisseLuftEditor::timerCallback()      /* also when the window moves to a screen with other pixels */
{
    const double s = wanted(), near = zoom.zoomedSection() < 0 ? 0.0 : s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth());
    if (std::abs(near - nearBefore) < 1e-4) panel.fit(s, near);      /* (under way to a section: wait) */
    nearBefore = near; startTimer(150);
}
void HeisseLuftEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
