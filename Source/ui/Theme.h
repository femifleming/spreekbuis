// The look (Luftlinie's, copied from its Source/ui/Theme.h into Spreekbuis's own namespace): three flat dark fields,
// light type on all of them, one orange with dark type on it; Inter for names and sentences, IBM Plex Mono for every
// number, label and status. No borders, no shadows, no gradients, nothing rounded or slanted. Dark only.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "SbFonts.h"
#include <unordered_map>

namespace sbui
{
namespace col
{
inline const juce::Colour grey     { 0xff252321 };   // field A: the main field (columns of rows)
inline const juce::Colour paper    { 0xff1a1917 };   // field B: the second field (boards, the keys)
inline const juce::Colour night    { 0xff0d0d0c };   // field C: header, footer, and where the work happens
inline const juce::Colour ink      { 0xffe9e5dc };   // type on every field
inline const juce::Colour orange   { 0xfff2a71d };   // "this one"
inline const juce::Colour onOrange { 0xff131311 };   // type on orange
inline const juce::Colour dim      { 0xff716c66 };   // secondary type
inline const juce::Colour dimInk   { 0xff8e8982 };   // column heads and labels
inline const juce::Colour pill     { 0xff2e2c29 };   // the page counter
inline const juce::Colour warn     { 0xffe5484d };   // a warning, where data needs it
inline const juce::Colour hair = ink.withAlpha (0.13f);   // hairlines: ink at 13 %
inline juce::Colour on (juce::Colour bg) { return bg == orange ? onOrange : ink; }
}

struct Fonts
{
    juce::Typeface::Ptr sans, sansMed, mono, monoLight, monoMed;
    Fonts()
    {
        sans = juce::Typeface::createSystemTypefaceFor (SbFonts::InterRegular_ttf, SbFonts::InterRegular_ttfSize);
        sansMed = juce::Typeface::createSystemTypefaceFor (SbFonts::InterMedium_ttf, SbFonts::InterMedium_ttfSize);
        mono = juce::Typeface::createSystemTypefaceFor (SbFonts::IBMPlexMonoRegular_ttf, SbFonts::IBMPlexMonoRegular_ttfSize);
        monoLight = juce::Typeface::createSystemTypefaceFor (SbFonts::IBMPlexMonoLight_ttf, SbFonts::IBMPlexMonoLight_ttfSize);
        monoMed = juce::Typeface::createSystemTypefaceFor (SbFonts::IBMPlexMonoMedium_ttf, SbFonts::IBMPlexMonoMedium_ttfSize);
    }
    static Fonts& get() { static Fonts f; return f; }
};
inline juce::Font sans (float h, bool med = false) { return juce::Font (juce::FontOptions (med ? Fonts::get().sansMed : Fonts::get().sans).withHeight (h)); }
inline juce::Font mono (float h, bool light = false) { return juce::Font (juce::FontOptions (light ? Fonts::get().monoLight : Fonts::get().mono).withHeight (h)); }
inline juce::Font monoMed (float h) { return juce::Font (juce::FontOptions (Fonts::get().monoMed).withHeight (h)); }
// labels and column heads: small, lower case, letter-spaced a little
inline juce::Font label (float h = 9.5f) { return mono (h).withExtraKerningFactor (0.06f); }
inline float width (const juce::Font& f, const juce::String& s) { return juce::GlyphArrangement::getStringWidth (f, s); }

inline double nowS() { return juce::Time::getMillisecondCounterHiRes() / 1000.0; }

// flap-board scramble: a changed value cycles through glyphs, settling left to right (about 300 ms)
class Scramble
{
public:
    juce::String get (const juce::String& key, const juce::String& target, double now)
    {
        auto& e = m[key];
        if (e.target != target)
        {
            const bool live = now - e.changed < 0.8;   // changing all the time (a live read-out): no flap
            e.from = e.shown.isEmpty() ? juce::String() : e.shown;
            e.target = target; e.t0 = live ? now - 10 : now;
            e.changed = now;
            if (e.first) { e.first = false; e.t0 = now - 10; }   // what is there when the window opens does not flap
        }
        const double age = now - e.t0;
        if (age > 0.12 + 0.025 * target.length() + 0.1) { e.shown = target; return target; }
        static const char* pool = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789#%&*+-/";
        juce::String out;
        const int len = std::max (target.length(), e.from.length());
        for (int i = 0; i < len; ++i)
        {
            const double settle = 0.12 + 0.025 * i;
            const juce::juce_wchar tc = i < target.length() ? target[i] : ' ';
            if (age >= settle || tc == ' ') out += tc;
            else
            {
                const int k = (int) (juce::Random::getSystemRandom().nextInt (43));
                out += (juce::juce_wchar) pool[k];
            }
        }
        e.shown = out.trimEnd();
        return out;
    }
    bool settled (const juce::String& key, double now) const
    {
        auto it = m.find (key);
        return it == m.end() || now - it->second.t0 > 0.12 + 0.025 * it->second.target.length() + 0.1;
    }
    void prune (size_t max) { if (m.size() > max) m.clear(); }
private:
    struct E { juce::String target, from, shown; double t0 = 0, changed = -100; bool first = true; };
    std::unordered_map<juce::String, E> m;
};

// a value that glides
struct Glide
{
    float v = 0; bool init = false;
    float to (float target, float k) { if (! init) { v = target; init = true; } v += (target - v) * k; return v; }
};

inline void dottedRect (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float dash = 2.0f)
{
    g.setColour (c);
    const float d[] = { dash, dash };
    juce::Path p; p.addRectangle (r);
    juce::Path out;
    juce::PathStrokeType (1.0f).createDashedStroke (out, p, d, 2);
    g.fillPath (out);
}
inline void dashedLine (juce::Graphics& g, juce::Line<float> l, juce::Colour c, float on = 3, float off = 3, float w = 1)
{
    g.setColour (c);
    const float d[] = { on, off };
    g.drawDashedLine (l, d, 2, w);
}
inline void handle (juce::Graphics& g, float x, float y, juce::Colour c, float s = 5, juce::Colour fill = col::night)
{
    g.setColour (fill); g.fillRect (x - s / 2, y - s / 2, s, s);
    g.setColour (c); g.drawRect (x - s / 2, y - s / 2, s, s, 1.0f);
}
// small filled tag with mono text ("C#4"); anchor = left-middle
inline juce::Rectangle<float> tag (juce::Graphics& g, const juce::String& s, float x, float y, juce::Colour bg, juce::Colour fg, float h = 13)
{
    const auto f = monoMed (h * 0.72f);
    const float w = width (f, s) + h * 0.6f;
    juce::Rectangle<float> r (x, y - h / 2, w, h);
    g.setColour (bg); g.fillRect (r);
    g.setColour (fg); g.setFont (f);
    g.drawText (s, r, juce::Justification::centred, false);
    return r;
}
inline void hairH (juce::Graphics& g, float x0, float x1, float y) { g.setColour (col::hair); g.fillRect (x0, y, x1 - x0, 1.0f); }
inline void hairV (juce::Graphics& g, float x, float y0, float y1) { g.setColour (col::hair); g.fillRect (x, y0, 1.0f, y1 - y0); }
}
