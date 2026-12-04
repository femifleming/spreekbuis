#include "Editor.h"
#include "Sanne.h"
#include "Phonemes.h"

using namespace sbui;

namespace {
double now() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }
juce::String U(const char* s) { return juce::String::fromUTF8(s); }
juce::String noteName(int n) {
    static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return juce::String(names[((n % 12) + 12) % 12]) + juce::String(n / 12 - 2);
}
} // namespace

// ---------------------------------------------------------------- what JUCE draws by itself, flat
Look::Look() {
    setColour(juce::Label::textColourId, col::ink);
    setColour(juce::PopupMenu::backgroundColourId, col::night);
    setColour(juce::PopupMenu::textColourId, col::ink);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, col::orange);
    setColour(juce::PopupMenu::highlightedTextColourId, col::onOrange);
    setColour(juce::PopupMenu::headerTextColourId, col::dimInk);
    setColour(juce::TextEditor::backgroundColourId, col::night);
    setColour(juce::TextEditor::textColourId, col::ink);
    setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    setColour(juce::TextEditor::focusedOutlineColourId, col::orange);
    setColour(juce::TextEditor::highlightColourId, col::orange);
    setColour(juce::TextEditor::highlightedTextColourId, col::onOrange);
    setColour(juce::CaretComponent::caretColourId, col::ink);
    setColour(juce::ResizableWindow::backgroundColourId, col::grey);
    setColour(juce::TooltipWindow::backgroundColourId, col::ink);
    setColour(juce::TooltipWindow::textColourId, col::night);
    setColour(juce::TooltipWindow::outlineColourId, juce::Colours::transparentBlack);
    setColour(juce::ScrollBar::thumbColourId, col::dim);
    setColour(juce::TextButton::buttonColourId, col::paper);
    setColour(juce::TextButton::textColourOffId, col::ink);
}
void Look::drawPopupMenuBackground(juce::Graphics& g, int w, int h) {
    g.fillAll(col::night);
    g.setColour(col::hair); g.drawRect(0, 0, w, h, 1);
}
void Look::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                             bool hasSubMenu, const juce::String& text, const juce::String& shortcut, const juce::Drawable*, const juce::Colour*) {
    if (isSeparator) { g.setColour(col::hair); g.fillRect(area.getX(), area.getCentreY(), area.getWidth(), 1); return; }
    const bool hot = isHighlighted && isActive;
    if (hot) { g.setColour(col::orange); g.fillRect(area); }
    else if (isTicked) { g.setColour(col::orange); g.fillRect(area.getX(), area.getY(), 3, area.getHeight()); }   // the one that is chosen: a bar on its left
    g.setColour(hot ? col::onOrange : col::ink.withAlpha(isActive ? 1.0f : 0.45f));
    g.setFont(mono(13));
    const auto r = area.reduced(12, 0);
    g.drawText(text, r, juce::Justification::centredLeft, true);
    if (hasSubMenu) g.drawText(">", r, juce::Justification::centredRight, false);
    else if (shortcut.isNotEmpty()) g.drawText(shortcut, r, juce::Justification::centredRight, false);
}
void Look::drawPopupMenuSectionHeader(juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name) {
    g.setColour(col::dimInk); g.setFont(sbui::label(10));
    g.drawText(name.toLowerCase(), area.reduced(12, 0), juce::Justification::centredLeft, true);
}
void Look::getIdealPopupMenuItemSize(const juce::String& text, bool isSeparator, int, int& w, int& h) {
    if (isSeparator) { w = 50; h = 9; return; }
    h = 24; w = (int) std::ceil(width(mono(13), text)) + 52;
}
void Look::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) {
    g.setColour(down ? col::ink : over || b.getToggleState() ? col::orange : col::paper);
    g.fillRect(b.getLocalBounds());
}
void Look::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool over, bool down) {
    g.setColour(down ? col::night : over || b.getToggleState() ? col::onOrange : col::ink);
    g.setFont(sans(13));
    g.drawText(b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}
void Look::fillTextEditorBackground(juce::Graphics& g, int, int, juce::TextEditor& e) { g.fillAll(e.findColour(juce::TextEditor::backgroundColourId)); }
void Look::drawTextEditorOutline(juce::Graphics& g, int w, int h, juce::TextEditor& e) {
    if (e.hasKeyboardFocus(true) && !e.isReadOnly()) { g.setColour(e.findColour(juce::TextEditor::focusedOutlineColourId)); g.drawRect(0, 0, w, h, 1); }
}
void Look::drawScrollbar(juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool, bool) {
    g.setColour(col::dim);
    if (vertical) g.fillRect(x + w - 4, thumbStart, 3, thumbSize); else g.fillRect(thumbStart, y + h - 4, thumbSize, 3);
}
juce::Rectangle<int> Look::getTooltipBounds(const juce::String& tip, juce::Point<int> pos, juce::Rectangle<int> parent) {
    const int w = std::min(560, (int) std::ceil(width(mono(11), tip)) + 16), h = 20;
    return juce::Rectangle<int>(pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 24, pos.y > parent.getCentreY() ? pos.y - (h + 6) : pos.y + 6, w, h)
        .constrainedWithin(parent);
}
void Look::drawTooltip(juce::Graphics& g, const juce::String& text, int w, int h) {
    g.fillAll(col::ink);
    g.setColour(col::night); g.setFont(mono(11));
    g.drawText(text, juce::Rectangle<int>(0, 0, w, h).reduced(8, 0), juce::Justification::centredLeft, true);
}
void Look::drawCornerResizer(juce::Graphics& g, int w, int h, bool, bool) {
    g.setColour(col::dim);   // three small squares in the corner
    g.fillRect(w - 5, h - 5, 2, 2); g.fillRect(w - 9, h - 5, 2, 2); g.fillRect(w - 5, h - 9, 2, 2);
}

// ---------------------------------------------------------------- widgets
namespace {
// the value of what was a knob, said as it always was
std::function<juce::String()> knobText(const juce::String& sid, juce::RangedAudioParameter* rp) {
    auto val = [rp] { return (double) rp->convertFrom0to1(rp->getValue()); };
    if (sid == "loop_note" || sid == "root") return [val] { return noteName((int) std::lround(val())); };
    if (sid == "list") return [val] { return juce::String((int) std::lround(val())).paddedLeft('0', 2); };
    if (sid == "down") return [val] { return "1/" + juce::String((int) std::lround(val())); };
    if (rp->getVersionHint() >= 2)   // the speech computer's: as its parameters say them
        return [rp] { return rp->getText(rp->getValue(), 12); };
    return [val] {   // 1.0's numbers
        const double v = val();
        return std::abs(v) >= 100 || (std::abs(v) >= 10 && v == std::floor(v)) ? juce::String((int) std::lround(v)) : juce::String(v, std::abs(v) >= 10 ? 1 : 2);
    };
}

// a line or two of quiet mono text that says how things stand
struct Info : juce::Component {
    std::function<juce::String()> get; juce::Colour colour;
    std::function<juce::Colour()> liveColour;
    Info(std::function<juce::String()> f, juce::Colour c = col::dimInk) : get(std::move(f)), colour(c) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics& g) override {
        g.setColour(liveColour ? liveColour() : colour); g.setFont(mono(10.5f));
        g.drawFittedText(get(), getLocalBounds(), juce::Justification::topLeft, std::max(1, getHeight() / 13), 1.0f);
    }
};

// ---------------------------------------------------------------- the karaoke line: the item you are hearing, word by word; Sanne says the speech computer
struct Karaoke : juce::Component {
    SpreekbuisProcessor& p;
    juce::String typed; bool typing = false;
    float time = 0;
    explicit Karaoke(SpreekbuisProcessor& pr) : p(pr) { setInterceptsMouseClicks(false, false); }

    // Sanne: her pixels are set in a small picture, which is then drawn large without smoothing (no seams at any window size)
    void paintSanne(juce::Graphics& g, float x0, float y0, float px) {
        namespace sn = sm::sanne;
        juce::Image img(juce::Image::ARGB, sn::W, sn::H, true);
        const bool blink = std::fmod(time, 3.7f) < 0.13f;
        const auto& spr = blink ? sn::eyesClosed : sn::eyesOpen;
        for (int py = 0; py < sn::H; ++py)
            for (int qx = 0; qx < sn::W; ++qx) {
                const char c = spr[py][qx];
                const int v = c <= '9' ? c - '0' : c - 'a' + 10;
                if (v > 0) img.setPixelAt(qx, py, col::night.interpolatedWith(col::ink, (float) v / 15.0f));
            }
        sn::Viseme vis = sn::Rest;
        const float lvl = juce::jlimit(0.0f, 1.0f, p.meter() * 9.0f);
        if (lvl >= 0.06f) vis = sn::visemeFor(sm::phon(p.display().phon).id);
        else { const float bl = p.layerLevel[0].load(); vis = bl > 0.22f ? sn::AA : bl > 0.07f ? sn::Mid : sn::Rest; }
        const auto& m = sn::mouths[vis];
        const int mx = sn::mouthX - m.w / 2, my = sn::mouthY - m.h / 2;
        for (int r = 0; r < m.h; ++r)
            for (int c = 0; c < m.w; ++c) {
                const char k = m.rows[r][c];
                if (k == '.') continue;
                img.setPixelAt(mx + c, my + r, k == 'L' ? col::night.interpolatedWith(col::ink, 0.42f) : k == 'T' ? juce::Colours::white : col::night);
            }
        juce::Graphics::ScopedSaveState ss(g);
        g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
        g.drawImage(img, juce::Rectangle<float>(x0, y0, (float) sn::W * px, (float) sn::H * px));
    }

    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        g.fillAll(col::night);
        // Sanne at the right, standing on the floor of the field
        const float px = 2.5f, sw = sm::sanne::W * px, sh = sm::sanne::H * px;
        paintSanne(g, r.getRight() - sw - 22, r.getBottom() - sh, px);
        auto inner = getLocalBounds().withTrimmedLeft(16).withTrimmedTop(14).withTrimmedBottom(12);
        inner.removeFromRight((int) sw + 44);
        auto bottom = inner.removeFromBottom(18);
        auto b = p.uiBank();
        int item = p.shownItem.load(), word = p.shownWord.load();
        g.setColour(col::dimInk); g.setFont(sbui::label(10));
        if (!b || !b->manifestFound) {
            g.drawText("karaoke", inner.removeFromTop(16), juce::Justification::centredLeft);
            g.setColour(col::ink); g.setFont(sans(26, true));
            g.drawFittedText(b ? (b->status.isNotEmpty() ? b->status : juce::String("Geen stemmen - run tools/render.sh")) : U("Laden\xe2\x80\xa6"), inner, juce::Justification::centredLeft, 2);
        } else if (item < 0 || item >= (int) b->items.size()) {
            g.drawText("les " + juce::String(b->unit) + "  druk op play of een toets", inner.removeFromTop(16), juce::Justification::centredLeft);
            g.setColour(col::ink); g.setFont(sans(48, true));
            const float y = (float) inner.getY() + 4;
            g.drawText("spreekbuis", juce::Rectangle<float>((float) inner.getX(), y, (float) inner.getWidth(), 48 * 1.2f), juce::Justification::centredLeft);
            g.setColour(col::dimInk); g.setFont(sans(17));
            g.drawText("Nederlands als instrument", juce::Rectangle<float>((float) inner.getX(), y + 48 * 1.3f, (float) inner.getWidth(), 24), juce::Justification::centredLeft, true);
        } else {
            auto& it = b->items[(size_t) item];
            juce::String kind = it.kind == "w" || it.kind == "w0" ? "woord" : it.kind == "s" ? "zin" : "gesprek";
            g.drawText(kind + "  les " + juce::String(it.unit), inner.removeFromTop(16), juce::Justification::centredLeft);
            // words, marked as they are spoken (as large as fits on one line)
            float size = it.nl.length() > 40 ? 30.0f : it.nl.length() > 22 ? 38.0f : 48.0f;
            auto widthAt = [&](float sz) { auto f = sans(sz, true); float w = 0; for (auto& wd : it.words) w += width(f, wd + " "); return w; };
            while (size > 18 && widthAt(size) > (float) inner.getWidth()) size -= 2;
            auto f = sans(size, true);
            float x = (float) inner.getX(), y = (float) inner.getY() + 4;
            for (int i = 0; i < it.words.size(); ++i) {
                auto w = it.words[i];
                float ww = width(f, w + " ");
                bool lit = i == word;
                if (lit) { g.setColour(col::orange); g.fillRect(juce::Rectangle<float>(x - 4, y, width(f, w) + 8, size * 1.18f).toNearestInt()); }
                g.setColour(lit ? col::onOrange : (word >= 0 && i < word ? col::dim : col::ink));
                g.setFont(f);
                g.drawText(w, juce::Rectangle<float>(x, y, ww + 10, size * 1.2f), juce::Justification::centredLeft);
                x += ww;
            }
            g.setColour(col::dimInk); g.setFont(sans(17));
            g.drawText(it.en, juce::Rectangle<float>((float) inner.getX(), y + size * 1.3f, (float) inner.getWidth(), 24), juce::Justification::centredLeft, true);
        }
        // the speech computer's line: what is typed, or what it says
        const auto mf = mono(11);
        g.setFont(mf);
        if (typing) {
            const juce::String s = "> " + typed;
            g.setColour(col::ink);
            g.drawText(s, bottom, juce::Justification::centredLeft, true);
            if ((int) (time * 3.0f) % 2)   // a block cursor
                g.fillRect((float) bottom.getX() + std::min((float) bottom.getWidth() - 7, width(mf, s) + 2), (float) bottom.getY() + 3, 6.0f, 12.0f);
        } else {
            const auto d = p.display();
            const bool spraakOn = *p.apvts.getRawParameterValue("spraak_on") > 0.5f;
            const bool live = spraakOn || p.speaking();
            g.setColour(live ? col::ink : col::dim);
            juce::String s("spraak  ");
            if (!p.speaking()) s << (spraakOn ? "typ iets + enter" : "uit  typ iets + enter");
            g.drawText(s, bottom, juce::Justification::centredLeft, true);
            if (p.speaking()) {   // the phoneme and the word, in the face that has the phonetic letters
                g.setFont(sans(12.5f));
                g.drawText("/" + juce::String::fromUTF8(sm::phon(d.phon).id) + "/  " + juce::String::fromUTF8(d.word), bottom.withTrimmedLeft((int) width(mf, s)),
                           juce::Justification::centredLeft, true);
            }
        }
    }
};

// ---------------------------------------------------------------- the Dutch vowel chart as an XY pad (1.0's)
struct VowelPad : juce::Component {
    SpreekbuisProcessor& p;
    explicit VowelPad(SpreekbuisProcessor& pr) : p(pr) {}
    juce::Point<float> toPx(float x, float y) const {
        auto r = getLocalBounds().toFloat().reduced(16);
        float lx = r.getX() + r.getWidth() * (0.35f * y + x * (1 - 0.35f * y));
        return { lx, r.getY() + y * r.getHeight() };
    }
    std::pair<float, float> fromPx(juce::Point<float> pt) const {
        auto r = getLocalBounds().toFloat().reduced(16);
        float y = juce::jlimit(0.0f, 1.0f, (pt.y - r.getY()) / r.getHeight());
        float x = juce::jlimit(0.0f, 1.0f, ((pt.x - r.getX()) / r.getWidth() - 0.35f * y) / (1 - 0.35f * y));
        return { x, y };
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(col::night);
        // the chart's own shape (front vowels spread wider than open ones)
        juce::Path tr; tr.startNewSubPath(toPx(0, 0)); tr.lineTo(toPx(1, 0)); tr.lineTo(toPx(1, 1)); tr.lineTo(toPx(0, 1)); tr.closeSubPath();
        g.setColour(col::ink.withAlpha(0.22f)); g.strokePath(tr, juce::PathStrokeType(1.0f));
        int glide = (int) *p.apvts.getRawParameterValue("vowel_glide");
        if (glide > 0) {   // the diphthong: from the open square to the filled one
            auto& gl = sb::glides()[(size_t) glide - 1];
            const auto a = toPx(gl.x0, gl.y0), b = toPx(gl.x1, gl.y1);
            dashedLine(g, { a, b }, col::orange, 3, 3, 1);
            handle(g, a.x, a.y, col::orange, 7);
            g.setColour(col::orange); g.fillRect(b.x - 3.5f, b.y - 3.5f, 7.0f, 7.0f);
        }
        // where the pad is: guides through it, and an orange square
        const auto dot = toPx(p.padX.load(), p.padY.load());
        const auto full = getLocalBounds().toFloat();
        g.setColour(col::ink.withAlpha(0.13f));
        g.fillRect(full.getX(), std::floor(dot.y), full.getWidth(), 1.0f);
        g.fillRect(std::floor(dot.x), full.getY(), 1.0f, full.getHeight());
        g.setFont(sans(16, true));
        for (auto& v : sb::vowelChart()) {
            auto c = toPx(v.x, v.y);
            g.setColour(col::ink); g.drawText(juce::String::fromUTF8(v.ipa), juce::Rectangle<float>(c.x - 12, c.y - 11, 24, 22), juce::Justification::centred);
        }
        g.setColour(col::orange); g.fillRect(std::floor(dot.x) - 5, std::floor(dot.y) - 5, 11.0f, 11.0f);
    }
    // why it might be quiet (said on the line above the chart); strong: something is on and still silent
    juce::String hint(bool& strong) const {
        juce::String h;
        const int src = (int) *p.apvts.getRawParameterValue("vowel_src");
        const bool on = *p.apvts.getRawParameterValue("vowel_on") > 0.5f;
        const bool loopOn = *p.apvts.getRawParameterValue("loop_on") > 0.5f, cloudOn = *p.apvts.getRawParameterValue("cloud_on") > 0.5f;
        const bool spraakOn = *p.apvts.getRawParameterValue("spraak_on") > 0.5f;
        if (src == 2 && p.inputLevel.load() < 1.0e-4f) h = "bron Ingang: er komt geen audio binnen";
        else if (src == 4 && !loopOn) h = "bron Loop: zet LOOP aan";
        else if (src == 5 && !cloudOn) h = "bron Wolk: zet WOLK aan";
        else if (src == 6 && !loopOn && !cloudOn) h = "bron Loop + Wolk: zet ze aan";
        else if (src == 7 && !spraakOn) h = "bron Spraak: zet SPRAAK aan";
        else if (src == 8 && !loopOn && !cloudOn && !spraakOn) h = "bron Alles: zet een laag aan";
        else if (src >= 4 && on) h = "";
        else if (on && !p.notesReachVowel()) h = "noten: zet Toetsen op Klinker";
        else if (!on) h = "klik of sleep om te horen";
        strong = on || src == 2;
        return h;
    }
    void set(const juce::MouseEvent& e) {
        auto [x, y] = fromPx(e.position);
        if (auto* px = p.apvts.getParameter("vowel_x")) px->setValueNotifyingHost(x);
        if (auto* py = p.apvts.getParameter("vowel_y")) py->setValueNotifyingHost(y);
        p.padX = x; p.padY = y;
        repaint();
    }
    void mouseDown(const juce::MouseEvent& e) override {
        p.apvts.getParameter("vowel_x")->beginChangeGesture(); p.apvts.getParameter("vowel_y")->beginChangeGesture(); set(e);
        p.padHeld = true;   // pressing the chart plays the vowel
    }
    void mouseDrag(const juce::MouseEvent& e) override { set(e); }
    void mouseUp(const juce::MouseEvent&) override {
        p.padHeld = false;
        p.apvts.getParameter("vowel_x")->endChangeGesture(); p.apvts.getParameter("vowel_y")->endChangeGesture();
    }
};

// an LFO drawn as it runs
struct Trace : juce::Component {
    std::function<float()> get;
    static constexpr int kN = 120;
    std::array<float, kN> hist {}; int pos = 0;
    explicit Trace(std::function<float()> f) : get(std::move(f)) { setInterceptsMouseClicks(false, false); }
    void tick() { hist[(size_t) pos] = get(); pos = (pos + 1) % kN; repaint(); }
    void paint(juce::Graphics& g) override {
        const auto b = getLocalBounds().toFloat();
        g.fillAll(col::night);
        g.setColour(col::hair); g.fillRect(b.getX(), std::floor(b.getCentreY()), b.getWidth(), 1.0f);
        juce::Path path;
        for (int i = 0; i < kN; ++i) {
            const float v = hist[(size_t) ((pos + i) % kN)] * 0.5f + 0.5f;
            const float x = b.getX() + 4 + (b.getWidth() - 8) * (float) i / (float) (kN - 1), y = b.getBottom() - 5 - v * (b.getHeight() - 10);
            if (i == 0) path.startNewSubPath(x, y); else path.lineTo(x, y);
        }
        g.setColour(col::ink); g.strokePath(path, juce::PathStrokeType(1.5f));
    }
};

// ---------------------------------------------------------------- the keys: a plain keyboard on the second field
struct Keys : juce::Component {
    SpreekbuisProcessor& p; int base = 36, down = -1;
    static constexpr int kOct = 4;
    explicit Keys(SpreekbuisProcessor& pr) : p(pr) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    juce::Rectangle<float> keyArea() const { return getLocalBounds().toFloat().withTrimmedLeft(26).withTrimmedRight(26); }
    float whiteW() const { return keyArea().getWidth() / (7.0f * kOct); }
    juce::Rectangle<float> rectFor(int k) const {   // k: 0 .. 12*kOct-1
        static const int whiteIdx[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
        const auto a = keyArea(); const float w = whiteW();
        const int oct = k / 12, n = k % 12;
        const float x = a.getX() + (float) (oct * 7 + whiteIdx[n]) * w;
        if (juce::MidiMessage::isMidiNoteBlack(n)) return { x + w * 0.68f, a.getY(), w * 0.64f, a.getHeight() * 0.6f };
        return { x, a.getY(), w, a.getHeight() };
    }
    void paint(juce::Graphics& g) override {
        auto b = getLocalBounds().toFloat();
        g.setColour(col::ink); g.setFont(mono(13));
        g.drawText("<", b.withWidth(22), juce::Justification::centred);
        g.drawText(">", b.withLeft(b.getRight() - 22), juce::Justification::centred);
        for (int pass = 0; pass < 2; ++pass)
            for (int k = 0; k < 12 * kOct; ++k) {
                const int nn = base + k;
                const bool black = juce::MidiMessage::isMidiNoteBlack(nn);
                if (black != (pass == 1)) continue;
                auto r = rectFor(k).reduced(1.0f, 0);
                const bool on = p.keyState.isNoteOnForChannels(0xffff, nn);
                g.setColour(on ? col::orange : black ? col::night : col::grey);
                g.fillRect(r);
                if (nn % 12 == 0) {
                    g.setColour(on ? col::onOrange : col::dimInk); g.setFont(mono(9.5f));
                    g.drawText("C" + juce::String(nn / 12 - 2), r.withTrimmedTop(r.getHeight() - 14), juce::Justification::centred);
                }
            }
    }
    int noteAt(juce::Point<float> pt) const {
        for (int pass = 1; pass >= 0; --pass)
            for (int k = 0; k < 12 * kOct; ++k)
                if (juce::MidiMessage::isMidiNoteBlack(k % 12) == (pass == 1) && rectFor(k).contains(pt)) return base + k;
        return -1;
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if (e.x < 24) { base = std::max(0, base - 12); repaint(); return; }
        if (e.x > getWidth() - 24) { base = std::min(72, base + 12); repaint(); return; }
        down = noteAt(e.position);
        if (down >= 0) p.keyState.noteOn(1, down, 0.6f + 0.4f * (float) e.y / (float) getHeight());
        repaint();
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        const int n = noteAt(e.position);
        if (n >= 0 && n != down) { const int old = down; down = n; p.keyState.noteOn(1, n, 0.85f); if (old >= 0) p.keyState.noteOff(1, old, 0.0f); repaint(); }
    }
    void mouseUp(const juce::MouseEvent&) override { if (down >= 0) p.keyState.noteOff(1, down, 0.0f); down = -1; repaint(); }
};

// ---------------------------------------------------------------- presets: a row, with every kind of preset in its list
struct PresetRow : ActionRow {
    SpreekbuisProcessor& p;
    juce::Array<juce::File> files;
    std::unique_ptr<juce::FileChooser> chooser;
    explicit PresetRow(SpreekbuisProcessor& pr) : p(pr) {
        label = "Preset";
        valueText = [this] { return name(); };
        onClick = [this] { showList(); };
        setTooltip("presets: fabriek, eigen, Spraakmaker 1.0, bewaren, importeren");
    }
    juce::String name() const { return p.presetLabel().isNotEmpty() ? p.presetLabel() : p.getProgramName(p.getCurrentProgram()); }
    void showList() {
        const int n = p.getNumPrograms(), cur = p.getCurrentProgram();
        juce::PopupMenu m, fab, sp, both, own, old;
        m.setLookAndFeel(&getLookAndFeel());
        for (int i = 0; i < n; ++i) {
            auto& dst = i == 0 ? m : i <= 9 ? fab : i <= 29 ? sp : both;
            dst.addItem(i + 1, p.getProgramName(i), true, i == cur && p.presetLabel().isEmpty());
        }
        m.addSubMenu("Woordenbank (Spreekbuis 1.0)", fab);
        m.addSubMenu("Spraakcomputer (Spraakmaker 1.0)", sp);
        m.addSubMenu("Samen", both);
        files.clear();
        for (auto& f : p.presetDir().findChildFiles(juce::File::findFiles, false, "*.xml")) { files.add(f); own.addItem(1000 + files.size(), f.getFileNameWithoutExtension()); }
        if (own.getNumItems() > 0) m.addSubMenu("Eigen presets", own);
        for (auto& f : sb::legacySpraakmakerDir().getChildFile("presets").findChildFiles(juce::File::findFiles, false, "p*.xml")) {
            juce::String nm = f.getFileNameWithoutExtension();
            if (auto x = juce::XmlDocument::parse(f)) nm << " " << x->getStringAttribute("presetName");
            files.add(f); old.addItem(1000 + files.size(), nm);
        }
        if (old.getNumItems() > 0) m.addSubMenu("Opgeslagen in Spraakmaker 1.0", old);
        m.addSeparator();
        m.addItem(900, U("Bewaar als\xe2\x80\xa6"));
        m.addItem(901, U("Open of importeer (ook Spraakmaker 1.0)\xe2\x80\xa6"));
        juce::Component::SafePointer<PresetRow> safe(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [safe](int r) {
            if (!safe || r <= 0) return;
            if (r == 900) safe->save();
            else if (r == 901) safe->open();
            else if (r > 1000) safe->p.loadPresetFile(safe->files[r - 1001]);
            else safe->p.loadProgram(r - 1);
            safe->repaint();
        });
    }
    void save() {
        p.presetDir().createDirectory();
        chooser = std::make_unique<juce::FileChooser>("Bewaar preset", p.presetDir().getChildFile(name().isEmpty() ? "preset" : name()).withFileExtension("xml"), "*.xml");
        chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this](const juce::FileChooser& fc) {
            auto f = fc.getResult();
            if (f != juce::File()) p.savePresetFile(f.withFileExtension("xml"), f.getFileNameWithoutExtension());
        });
    }
    void open() {
        chooser = std::make_unique<juce::FileChooser>("Open een preset (Spreekbuis, of iets dat Spraakmaker 1.0 bewaarde)", p.presetDir(), "*.xml;*.vstpreset;*.aupreset;*.fxp;*.fxb;*");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc) {
            auto f = fc.getResult();
            if (f.existsAsFile() && !p.loadPresetFile(f)) juce::NativeMessageBox::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Spreekbuis", "Daar zit geen Spreekbuis- of Spraakmaker-preset in.");
        });
    }
};

} // namespace

// ---------------------------------------------------------------- content (laid out at W x H, scaled)
struct SpreekbuisEditor::Content : juce::Component {
    using W_ = SpreekbuisEditor;
    SpreekbuisProcessor& p;
    Karaoke karaoke;
    PresetRow presets;
    Keys keys;
    ParamRow voiceRow, allItems;
    ActionRow reload;
    juce::String statusText;
    juce::String flashMsg; double flashUntil = 0;
    int hoverTab = -1;
    Glide lineGlide;

    struct Sec { juce::Rectangle<int> r; juce::String title, sub; int page; };
    std::vector<Sec> sections;
    juce::Rectangle<int> board;   // the matrix (page 2)
    juce::Rectangle<int> padWords;   // under the vowel chart: which side is front, which is back
    struct Page { juce::Component body; };
    Page pages[kPages];
    int page = 0;
    std::map<juce::String, juce::Component*> byId;
    juce::OwnedArray<juce::Component> owned;
    std::vector<Row*> rows[kPages];
    std::vector<Trace*> traces;
    std::unique_ptr<juce::FileChooser> chooser;

    // page 0 (1.0's panels)
    VowelPad pad;
    juce::TextEditor port;
    TextRow portRow { port };
    // page 1
    juce::TextEditor say;

    static constexpr int headerH = 44, footerH = 24, karaH = 150, keysH = 60, sideW = 260;
    static constexpr int top = headerH + karaH;          // the page's columns start here
    static constexpr int bottom = H - footerH - keysH;   // and end here
    static constexpr int rh = 24;                        // a row

    template <class T> T* own(int pg, T* c) { owned.add(c); pages[pg].body.addAndMakeVisible(c); return c; }
    ParamRow* row(int pg, const char* id, const char* label, ParamRow::Kind kind) {
        auto* r = own(pg, new ParamRow(p.apvts, id, label, kind));
        byId[id] = r; rows[pg].push_back(r);
        return r;
    }
    // what was a knob: a value row that says its number as the knob did
    ParamRow* knob(int pg, const char* id, const char* label) {
        auto* r = row(pg, id, label, ParamRow::value);
        r->valueText = knobText(id, r->param);
        return r;
    }
    // what was a box: a choice row; a click opens the same list
    ParamRow* choice(int pg, const char* id, const char* label) {
        auto* r = row(pg, id, label, ParamRow::choice);
        const juce::String sid(id);
        if (auto* ip = dynamic_cast<juce::AudioParameterInt*>(r->param)) {
            const int lo = ip->getRange().getStart();
            r->itemText = [sid, lo](int i) {
                const int v = lo + i;
                if (v == 0 && sid == "loop_unit") return juce::String("current (Tongval)");
                if (sid == "chord") return sm::prm::kChord[juce::jlimit(0, 9, v - 1)];
                return juce::String(v);
            };
            r->valueText = [r] { return r->itemText(r->index()); };
        }
        return r;
    }
    ParamRow* toggle(int pg, const char* id, const char* label) { return row(pg, id, label, ParamRow::toggle); }
    // a layer's own switch: its name as the column's headline, an orange bar while it is on
    ParamRow* headToggle(int pg, const char* id, const char* label) {
        auto* r = toggle(pg, id, label);
        r->head = true; r->textH = 18;
        r->lit = [r] { return r->param->getValue() > 0.5f; };
        return r;
    }
    ActionRow* button(int pg, const char* key, const char* label, const char* value, std::function<void()> f) {
        auto* b = own(pg, new ActionRow());
        b->label = label; b->valueText = [v = juce::String(value)] { return v; }; b->onClick = std::move(f);
        byId[key] = b; rows[pg].push_back(b);
        return b;
    }
    Info* info(int pg, const char* key, std::function<juce::String()> f, juce::Colour c = col::dimInk) { auto* i = own(pg, new Info(std::move(f), c)); byId[key] = i; return i; }

    explicit Content(SpreekbuisProcessor& pr)
        : p(pr), karaoke(pr), presets(pr), keys(pr),
          voiceRow(pr.apvts, "voice", "Stem", ParamRow::choice), allItems(pr.apvts, "all_items", "Alle items", ParamRow::toggle), pad(pr) {
        for (auto* c : std::initializer_list<juce::Component*> { &karaoke, &voiceRow, &presets, &allItems, &reload, &keys }) addAndMakeVisible(*c);
        // man's or woman's voice: the words, the vowel chart and the speech computer
        voiceRow.setTooltip("de stem: de woorden, de klinkerkaart en de spraakcomputer");
        reload.label = "Herlaad"; reload.valueText = [] { return juce::String("bank"); };
        reload.onClick = [this] { p.requestReload(); };
        for (int i = 0; i < kPages; ++i) {
            pages[i].body.setInterceptsMouseClicks(false, true);   // the header's pages and the keys lie under it
            addChildComponent(pages[i].body);
        }

        // ================= page 0: the word bank (1.0's five panels)
        headToggle(0, "loop_on", "Loop"); toggle(0, "loop_whisper", "Fluister vertaling"); toggle(0, "loop_midi", "MIDI uit");
        toggle(0, "loop_echo", "Spraak antwoordt");
        choice(0, "loop_unit", "Les"); choice(0, "loop_set", "Speelt"); choice(0, "loop_bars", "Roep (maten)"); choice(0, "loop_gap", "Antwoord (maten)");
        choice(0, "loop_order", "Volgorde"); choice(0, "loop_trig", "Woord > spraak");
        knob(0, "loop_level", "Niveau"); knob(0, "loop_pitch", "Toon"); knob(0, "loop_bpm", "Vrije BPM"); knob(0, "loop_note", "MIDI noot");
        headToggle(0, "cloud_on", "Wolk");
        knob(0, "cloud_level", "Niveau"); knob(0, "cloud_density", "Dichtheid"); knob(0, "cloud_size", "Korrel ms"); knob(0, "cloud_scatter", "Spreiding");
        knob(0, "cloud_pos", "Positie"); knob(0, "cloud_pitch", "Toon"); knob(0, "cloud_spread", "Stereo"); knob(0, "cloud_reverse", "Achteruit");
        knob(0, "cloud_whisper", "Vertaling"); knob(0, "whisper_level", "Fluister");
        headToggle(0, "vowel_on", "Klinker");
        pages[0].body.addAndMakeVisible(pad);
        info(0, "vowel_hint", [this] { bool strong = false; return pad.hint(strong); })->liveColour = [this] { bool strong = false; pad.hint(strong); return strong ? col::orange : col::dimInk; };
        choice(0, "vowel_glide", "Tweeklank"); choice(0, "vowel_src", "Bron");
        knob(0, "vowel_level", "Niveau"); knob(0, "vowel_rate", "Snelheid"); knob(0, "vowel_noise", "Adem"); knob(0, "vowel_q", "Resonantie");
        knob(0, "vowel_shift", "Formant"); knob(0, "vowel_attack", "Aanzet"); knob(0, "vowel_release", "Uitklank");
        headToggle(0, "g_on", "G");
        knob(0, "g_level", "Niveau"); knob(0, "g_soft", "NL - BE"); knob(0, "g_rasp", "Rasp"); knob(0, "g_voice", "Stem");
        knob(0, "g_harm", "Resonantie x"); knob(0, "g_release", "Uitklank");
        headToggle(0, "orca_on", "Orca");
        portRow.label = "UDP-poort";
        pages[0].body.addAndMakeVisible(portRow); byId["port"] = &portRow;
        port.setFont(mono(13)); port.setInputRestrictions(5, "0123456789");
        port.setJustification(juce::Justification::centredRight);
        port.setIndents(4, 0);
        port.setText(juce::String(p.orcaPort()), false);
        port.onReturnKey = [this] { p.setOrcaPort(port.getText().getIntValue()); };
        port.onFocusLost = [this] { p.setOrcaPort(port.getText().getIntValue()); };
        info(0, "orca_info", [this] {
            return p.orcaListening ? "udp :" + juce::String(p.orcaPort()) + "\n" + juce::String(p.orcaPackets.load()) + " berichten" : juce::String("niet verbonden\n(poort bezet?)");
        });
        choice(0, "keys", "Toetsen"); knob(0, "master", "Master"); knob(0, "space", "Ruimte");

        // ================= page 1: the speech computer and the effects
        headToggle(1, "spraak_on", "Spraak");
        knob(1, "level", "Niveau"); knob(1, "pitch", "Toonhoogte"); knob(1, "formant", "Formant"); knob(1, "inton", "Intonatie");
        knob(1, "bright", "Helderheid"); knob(1, "speed", "Tempo"); knob(1, "emotion", "Emotie");
        pages[1].body.addAndMakeVisible(say);
        say.setFont(mono(13)); say.setTextToShowWhenEmpty("typ iets + enter", col::dim);
        say.setIndents(8, 0);
        say.setJustification(juce::Justification::centredLeft);
        say.setInputRestrictions(120);
        say.onReturnKey = [this] { const auto t = say.getText().trim(); if (t.isNotEmpty()) { p.typeAndSpeak(t); flash("> " + t); } else p.manualTrigger(); say.clear(); };
        say.onEscapeKey = [this] { say.clear(); if (auto* e = findParentComponentOfClass<SpreekbuisEditor>()) e->grabKeyboardFocus(); };
        button(1, "speak", "Spreek", "enter", [this] { p.manualTrigger(); });
        info(1, "spraak_info", [this] {
            if (now() < flashUntil) return flashMsg;
            const bool on = *p.apvts.getRawParameterValue("spraak_on") > 0.5f;
            const int trig = (int) *p.apvts.getRawParameterValue("trig");
            const bool fed = *p.apvts.getRawParameterValue("loop_trig") > 0.5f || *p.apvts.getRawParameterValue("loop_echo") > 0.5f;
            if (!on) return juce::String("de laag staat uit: enter en Spreek spreken toch");
            if (trig != 0 && !p.notesReachSpraak() && !fed) return juce::String("noten: zet Toetsen op Spraak of Alles");
            if ((int) *p.apvts.getRawParameterValue("engine") == 1) return juce::String("ingang 1: draaggolf ") + (p.externalCarrier() ? "(signaal)" : "(eigen)") + " / ingang 2: modulator " + (p.externalModulator() ? "(signaal)" : "(-)");
            return juce::String::fromUTF8(p.display().text);
        }, col::ink);
        choice(1, "trig", "Trigger"); choice(1, "rate", "Maat"); choice(1, "source", "Bron"); choice(1, "order", "Volgorde"); choice(1, "trgout", "Trg uit");
        toggle(1, "retrig", "Hertrigger");
        knob(1, "list", "Lijst"); knob(1, "start", "Startpunt");
        button(1, "editlist", "Lijst bewerken", "open", [this] { editList(); });
        info(1, "trig_info", [] { return juce::String("bron les: de woordenbank (wat de loop speelt). trg uit: midi 60 per woord, 62 per foneem"); });
        choice(1, "lang", "Taal"); choice(1, "engine", "Motor"); choice(1, "poly", "Stemmen"); choice(1, "chord", "Akkoord");
        choice(1, "micro", "Stemming"); choice(1, "carrier", "Draaggolf"); choice(1, "vocmod", "Modulator");
        knob(1, "fine", "Fijn"); knob(1, "glide", "Glijden"); knob(1, "root", "Grondtoon"); knob(1, "bands", "Banden");
        button(1, "scl", ".scl laden", "kies", [this] { loadScl(); });
        info(1, "motor_info", [this] { return p.sclName().isNotEmpty() ? "scala: " + p.sclName() : juce::String("modulator loop / wolk: de stem van de bank door de vocoder"); });
        choice(1, "fx_src", "Bewerkt"); choice(1, "dlytime", "Echo tijd");
        knob(1, "bits", "Bits"); knob(1, "down", "Downsample"); knob(1, "width", "Breedte");
        knob(1, "dlyfb", "Echo terug"); knob(1, "dlymix", "Echo mix"); knob(1, "revsize", "Galm"); knob(1, "revmix", "Galm mix");
        info(1, "fx_info", [] { return juce::String("Spraak: alleen de spraakcomputer gaat door de effecten. Alles: ook loop, wolk, fluister, klinker en g"); });

        // ================= page 2: modulation
        for (int k = 1; k <= 4; ++k) {
            const juce::String n(k);
            auto* t = own(2, new Trace([this, k] { return p.lfoShown[(size_t) k - 1].load(); }));
            traces.push_back(t); byId["trace" + n] = t;
            knob(2, ("lfo" + n + "rate").toRawUTF8(), ("LFO " + n).toRawUTF8());
            choice(2, ("lfo" + n + "shape").toRawUTF8(), "Vorm");
            // the matrix is a board: its cells say their value alone, under the column heads
            for (auto* c : { choice(2, ("cv" + n + "src").toRawUTF8(), ("Bron " + n).toRawUTF8()), choice(2, ("cv" + n + "dst").toRawUTF8(), "Doel"),
                             knob(2, ("cv" + n + "amt").toRawUTF8(), "Diepte"), knob(2, ("cv" + n).toRawUTF8(), "Knop") }) {
                c->cell = true; c->bg = col::paper; c->textH = 16;
            }
        }
        for (int k = 1; k <= 3; ++k) {
            const juce::String n(k);
            knob(2, ("m" + n).toRawUTF8(), ("M" + n).toRawUTF8());
            choice(2, ("m" + n + "dst").toRawUTF8(), "Doel");
        }
        info(2, "mod_info", [] { return juce::String("bronnen: knop, lfo 1-4, aanslag, modwiel, toeval, en uit de bank: woord (elk woord), bank (hoe luid), spraak (hoe luid), klink x / y.\n\ndoelen: de spraakcomputer, de effecten, de klinkerkaart, de wolk, de loop, de g, het gefluister."); });

        setPage((int) p.state.getProperty("uiTab", 0));
        refresh();
    }

    // the tab (uiTab; 2.0.0 kept its eight strips in uiPage)
    void setPage(int pg) {
        page = juce::jlimit(0, kPages - 1, pg);
        for (int i = 0; i < kPages; ++i) pages[i].body.setVisible(i == page);
        p.state.setProperty("uiTab", page, nullptr);
        repaint();
    }
    void flash(const juce::String& m, double secs = 2.0) { flashMsg = m; flashUntil = now() + secs; }

    // ---- the header's pages
    static const char* tabName(int i) { static const char* names[kPages] = { "klanken", "spraak + fx", "mod" }; return names[i]; }
    juce::Rectangle<float> tabRect(int i) const {
        float x = 190;
        for (int k = 0; k < i; ++k) x += width(mono(13), tabName(k)) + 26;
        return { x - 8, 10, width(mono(13), tabName(i)) + 16, 24 };
    }
    int tabAt(juce::Point<float> pt) const {
        for (int i = 0; i < kPages; ++i) if (tabRect(i).contains(pt)) return i;
        return -1;
    }
    void mouseMove(const juce::MouseEvent& e) override { const int t = tabAt(e.position); if (t != hoverTab) { hoverTab = t; repaint(0, 0, W, headerH); } }
    void mouseExit(const juce::MouseEvent&) override { if (hoverTab != -1) { hoverTab = -1; repaint(0, 0, W, headerH); } }
    void mouseUp(const juce::MouseEvent& e) override { const int t = tabAt(e.position); if (t >= 0) setPage(t); }

    void paint(juce::Graphics& g) override {
        g.fillAll(col::grey);
        // ---- the header strip: the name, the pages, the bank's status, the page counter
        g.setColour(col::night); g.fillRect(0, 0, W, headerH);
        g.setColour(col::ink); g.setFont(sans(22, true));
        g.drawSingleLineText(JucePlugin_Name, 16, 30);
        for (int i = 0; i < kPages; ++i) {
            const auto r = tabRect(i);
            const bool on = i == page;
            if (on) { g.setColour(col::orange); g.fillRect(r); }
            else if (i == hoverTab) { g.setColour(col::ink.withAlpha(0.12f)); g.fillRect(r); }
            g.setColour(on ? col::onOrange : col::ink);
            g.setFont(mono(13));
            g.drawText(tabName(i), r, juce::Justification::centred, false);
        }
        const juce::Rectangle<float> pr((float) W - 64, 12, 44, 20);
        g.setColour(col::pill); g.fillRoundedRectangle(pr, 10);
        g.setColour(col::ink); g.setFont(monoMed(11));
        g.drawText(juce::String(page + 1) + "/" + juce::String(kPages), pr, juce::Justification::centred, false);
        {
            const float x0 = tabRect(kPages - 1).getRight() + 24, x1 = (float) W - 80;
            g.setColour(col::ink.withAlpha(0.75f)); g.setFont(mono(12));
            g.drawText(statusText, juce::Rectangle<float>(x0, 12, x1 - x0, 20), juce::Justification::centredRight, true);
        }
        // a thin orange line under the header shows which page this is
        const float lw = (float) W / (float) kPages;
        g.setColour(col::orange); g.fillRect(lineGlide.to((float) page * lw, 0.35f), (float) headerH - 2, lw, 2.0f);

        // ---- beside the karaoke line: the voice, the preset, the bank
        g.setColour(col::dimInk); g.setFont(sbui::label(9.5f));
        g.drawText("stem + bank", W - sideW + 14, headerH + 12, sideW - 28, 12, juce::Justification::centredLeft);
        hairV(g, (float) (W - sideW), (float) headerH, (float) top);
        hairH(g, 0, (float) W, (float) top);

        // ---- the page's columns
        for (auto& s : sections) {
            if (s.page != page) continue;
            if (s.r.getX() > 0) hairV(g, (float) s.r.getX(), (float) top + 1, (float) bottom);
            if (s.title.isNotEmpty()) {
                g.setColour(col::ink); g.setFont(sans(18, true));
                g.drawText(s.title, s.r.getX() + 14, s.r.getY() + 8, s.r.getWidth() - 28, 30, juce::Justification::centredLeft);
            }
            g.setColour(col::dimInk); g.setFont(sbui::label(9.5f));
            g.drawText(s.sub, s.r.getX() + 14, s.r.getY() + 40, s.r.getWidth() - 28, 12, juce::Justification::centredLeft);
        }
        if (page == 0) {
            g.setColour(col::dimInk); g.setFont(sbui::label(9.5f));
            g.drawText("voor", padWords, juce::Justification::centredLeft);
            g.drawText("achter", padWords, juce::Justification::centredRight);
        }
        if (page == 2 && !board.isEmpty()) {   // the matrix: a board on the second field, small column heads
            g.setColour(col::paper); g.fillRect(board);
            g.setColour(col::dimInk); g.setFont(sbui::label(9.5f));
            static const char* heads[4] = { "bron", "doel", "diepte", "knop" };
            for (int c = 0; c < 4; ++c)
                if (auto* cell = byId["cv1" + juce::String(c == 0 ? "src" : c == 1 ? "dst" : c == 2 ? "amt" : "")])
                    g.drawText(heads[c], cell->getX() + 8, board.getY(), cell->getWidth() - 8, kBoardHead, juce::Justification::centredLeft);
            for (int n = 0; n < 4; ++n) {
                const int y = board.getY() + kBoardHead + n * kBoardRow;
                hairH(g, (float) board.getX(), (float) board.getRight(), (float) y);
                g.setColour(col::dim); g.setFont(mono(16));
                g.drawText(juce::String(n + 1), board.getX() + 10, y, 24, kBoardRow, juce::Justification::centredLeft);
            }
        }

        // ---- the keys on the second field, and the footer strip
        g.setColour(col::paper); g.fillRect(0, bottom, W, keysH);
        hairH(g, 0, (float) W, (float) bottom);
        const juce::Rectangle<int> fr(0, H - footerH, W, footerH);
        g.setColour(col::night); g.fillRect(fr);
        g.setColour(col::ink.withAlpha(0.8f)); g.setFont(mono(11));
        g.drawText("orca  ;fiets  ;g  ;g7  ;vui  ;veu  ;1a  ;=hallo_jij", fr.reduced(12, 0), juce::Justification::centredLeft, false);
        g.drawText("typ in het venster + enter: de spraakcomputer zegt het", fr, juce::Justification::centred, false);
        g.drawText(juce::String("natural voices: tools/render.sh   v") + JucePlugin_VersionString, fr.reduced(22, 0), juce::Justification::centredRight, false);
    }

    void place(const juce::String& id, juce::Rectangle<int> r) { if (byId.count(id)) byId[id]->setBounds(r); }

    static constexpr int kBoardHead = 22, kBoardRow = 38;

    void resized() override {
        karaoke.setBounds(0, headerH, W - sideW, karaH);
        {   // beside it: four rows
            juce::Rectangle<int> a(W - sideW + 6, headerH + 30, sideW - 12, karaH - 30);
            for (auto* r : std::initializer_list<juce::Component*> { &voiceRow, &presets, &allItems, &reload }) { r->setBounds(a.removeFromTop(rh)); a.removeFromTop(2); }
        }
        for (auto& pg : pages) pg.body.setBounds(getLocalBounds());
        keys.setBounds(0, bottom + 1, W, keysH - 1);

        sections.clear();
        int x = 0, pg = 0;
        // a column: its headline at the top (a layer's switch, or just a name), a small label under it, then rows
        auto sec = [&](int w, juce::String title, juce::String sub, const char* headId = nullptr) {
            juce::Rectangle<int> r(x, top, w, bottom - top); sections.push_back({ r, title, sub, pg }); x += w;
            if (headId) place(headId, { r.getX() + 6, r.getY() + 8, r.getWidth() - 12, 30 });
            return r.withTrimmedTop(62).reduced(6, 0);
        };
        auto stack = [&](juce::Rectangle<int>& a, std::initializer_list<const char*> ids) { for (auto* id : ids) { place(id, a.removeFromTop(rh)); a.removeFromTop(2); } };

        // ---------------- page 0: LOOP WOLK KLINKER G ORCA
        auto a = sec(240, "", "les als loop", "loop_on");
        stack(a, { "loop_unit", "loop_set", "loop_order", "loop_bars", "loop_gap" }); a.removeFromTop(8);
        stack(a, { "loop_whisper", "loop_midi", "loop_echo" }); a.removeFromTop(8);
        stack(a, { "loop_level", "loop_pitch", "loop_bpm", "loop_note", "loop_trig" });
        a = sec(220, "", "woordwolk", "cloud_on");
        stack(a, { "cloud_level", "cloud_density", "cloud_size", "cloud_scatter", "cloud_pos", "cloud_pitch", "cloud_spread", "cloud_reverse" }); a.removeFromTop(8);
        stack(a, { "cloud_whisper", "whisper_level" });
        a = sec(290, "", "klinkerkaart", "vowel_on");
        place("vowel_hint", { a.getX() + 8, a.getY() - 9, a.getWidth() - 16, 13 }); a.removeFromTop(8);
        pad.setBounds(a.removeFromTop(184).reduced(8, 0));
        padWords = a.removeFromTop(16).reduced(8, 0);
        stack(a, { "vowel_glide", "vowel_src" }); a.removeFromTop(8);
        stack(a, { "vowel_level", "vowel_rate", "vowel_noise", "vowel_q", "vowel_shift", "vowel_attack", "vowel_release" });
        a = sec(200, "", "g / ch", "g_on");
        stack(a, { "g_level", "g_soft", "g_rasp", "g_voice", "g_harm", "g_release" });
        a = sec(W - x, "", "orca + uit", "orca_on");
        stack(a, { "port" });
        a.removeFromTop(4); place("orca_info", a.removeFromTop(30).reduced(8, 0)); a.removeFromTop(8);
        stack(a, { "keys", "master", "space" });

        // ---------------- page 1: SPRAAK TRIGGER MOTOR FX
        x = 0; pg = 1;
        a = sec(300, "", "spraakcomputer", "spraak_on");
        stack(a, { "level", "pitch", "formant", "inton", "bright", "speed", "emotion" }); a.removeFromTop(10);
        say.setBounds(a.removeFromTop(28).reduced(8, 0)); a.removeFromTop(6);
        stack(a, { "speak" }); a.removeFromTop(6);
        place("spraak_info", a.removeFromTop(44).reduced(8, 0));
        a = sec(270, "Trigger + bron", "");
        stack(a, { "retrig", "trig", "rate", "source", "order", "trgout" }); a.removeFromTop(8);
        stack(a, { "list", "start", "editlist" }); a.removeFromTop(8);
        place("trig_info", a.removeFromTop(54).reduced(8, 0));
        a = sec(300, "Motor", "");
        stack(a, { "lang", "engine", "poly", "chord", "micro", "carrier", "vocmod" }); a.removeFromTop(8);
        stack(a, { "fine", "glide", "root", "bands", "scl" }); a.removeFromTop(8);
        place("motor_info", a.removeFromTop(40).reduced(8, 0));
        a = sec(W - x, "Effecten", "");
        stack(a, { "fx_src", "dlytime" }); a.removeFromTop(8);
        stack(a, { "bits", "down", "width", "dlyfb", "dlymix", "revsize", "revmix" }); a.removeFromTop(8);
        place("fx_info", a.removeFromTop(54).reduced(8, 0));

        // ---------------- page 2: LFO MATRIX MACRO
        x = 0; pg = 2;
        a = sec(380, "LFO's", "vier lfo's");
        for (int n = 1; n <= 4; ++n) {
            const juce::String s(n);
            auto blk = a.removeFromTop(2 * rh + 2); a.removeFromTop(14);
            auto left = blk.removeFromLeft(180);
            place("lfo" + s + "rate", left.removeFromTop(rh)); left.removeFromTop(2); place("lfo" + s + "shape", left);
            blk.removeFromLeft(8); blk.removeFromRight(8);
            place("trace" + s, blk);
        }
        a = sec(460, "Matrix", "bron > doel");
        board = a.removeFromTop(kBoardHead + 4 * kBoardRow).reduced(8, 0);
        for (int n = 1; n <= 4; ++n) {
            const juce::String s(n);
            juce::Rectangle<int> rr(board.getX(), board.getY() + kBoardHead + (n - 1) * kBoardRow + 1, board.getWidth(), kBoardRow - 1);
            rr.removeFromLeft(34);
            place("cv" + s + "src", rr.removeFromLeft(124)); place("cv" + s + "dst", rr.removeFromLeft(124));
            place("cv" + s + "amt", rr.removeFromLeft(rr.getWidth() / 2)); place("cv" + s, rr);
        }
        a = sec(W - x, "Macro's", "");
        for (int n = 1; n <= 3; ++n) {
            const juce::String s(n);
            stack(a, { ("m" + s).toRawUTF8(), ("m" + s + "dst").toRawUTF8() }); a.removeFromTop(10);
        }
        a.removeFromTop(4);
        place("mod_info", a.reduced(8, 0).withTrimmedBottom(8));
    }

    void refresh() {
        karaoke.time = (float) now();
        auto b = p.uiBank();
        const juce::String st = b ? b->status : U("woordenbank wordt geladen\xe2\x80\xa6");
        if (st != statusText) { statusText = st; repaint(0, 0, W, headerH); }
        if (std::abs(lineGlide.v - (float) page * (float) W / (float) kPages) > 0.5f) repaint(0, 0, W, headerH);
        if (!port.hasKeyboardFocus(true) && port.getText().getIntValue() != p.orcaPort()) port.setText(juce::String(p.orcaPort()), false);
        karaoke.repaint(); keys.repaint();
        for (auto* r : std::initializer_list<Row*> { &voiceRow, &presets, &allItems, &reload }) r->tick();
        for (auto* r : rows[page]) r->tick();
        if (page == 0) { pad.repaint(); for (auto* k : { "orca_info", "vowel_hint" }) if (auto* i = byId[k]) i->repaint(); }
        if (page == 1) for (auto* k : { "spraak_info", "motor_info" }) if (auto* i = byId[k]) i->repaint();
        if (page == 2) for (auto* t : traces) t->tick();
    }

    // ---- the lists the speech computer reads (1..99), one entry per line
    void editList() {
        const int n = (int) p.apvts.getRawParameterValue("list")->load();
        auto* ed = new juce::TextEditor();
        ed->setMultiLine(true, true); ed->setReturnKeyStartsNewLine(true);
        ed->setFont(mono(13.0f));
        ed->setText(p.planner().getList(n).joinIntoString("\n"));
        struct Holder : juce::Component {
            Holder(juce::TextEditor* e, std::function<void(juce::String)> onSave) : editor(e) {
                addAndMakeVisible(editor.get());
                save.setButtonText("Bewaar"); cancel.setButtonText("Annuleer");
                addAndMakeVisible(save); addAndMakeVisible(cancel);
                save.onClick = [this, onSave] { onSave(editor->getText()); close(); };
                cancel.onClick = [this] { close(); };
                setSize(440, 420);
            }
            void close() { if (auto* dw = findParentComponentOfClass<juce::DialogWindow>()) dw->exitModalState(0); }
            void resized() override {
                auto r = getLocalBounds().reduced(10);
                auto b = r.removeFromBottom(30);
                save.setBounds(b.removeFromRight(100)); b.removeFromRight(8); cancel.setBounds(b.removeFromRight(100));
                r.removeFromBottom(8); editor->setBounds(r);
            }
            void paint(juce::Graphics& g) override { g.fillAll(col::grey); }
            std::unique_ptr<juce::TextEditor> editor;
            juce::TextButton save, cancel;
        };
        juce::DialogWindow::LaunchOptions o;
        auto* holder = new Holder(ed, [this, n](juce::String text) {
            juce::StringArray a; a.addLines(text); a.trim(); a.removeEmptyStrings();
            p.planner().setList(n, a);
            flash(juce::String::formatted("lijst %02d bewaard (", n) + juce::String(a.size()) + ")");
        });
        holder->setLookAndFeel(&getLookAndFeel());
        o.content.setOwned(holder);
        o.dialogTitle = juce::String::formatted("Spreekbuis - lijst %02d (een regel per item)", n);
        o.dialogBackgroundColour = col::grey;
        o.useNativeTitleBar = true; o.resizable = true;
        o.launchAsync();
    }
    void loadScl() {
        chooser = std::make_unique<juce::FileChooser>("Laad een Scala-stemming (.scl)", juce::File(), "*.scl");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc) {
            auto f = fc.getResult();
            if (f.existsAsFile()) flash(p.loadScl(f) ? "scala: " + p.sclName() : juce::String("dit .scl-bestand is niet te lezen"));
        });
    }
};

// ---------------------------------------------------------------- editor
SpreekbuisEditor::SpreekbuisEditor(SpreekbuisProcessor& p) : AudioProcessorEditor(&p), proc(p) {
    setLookAndFeel(&look);
    content = std::make_unique<Content>(p);
    addAndMakeVisible(*content);
    content->setBounds(0, 0, W, H);
    setWantsKeyboardFocus(true);
    setResizable(true, true);
    setResizeLimits(W * 6 / 10, H * 6 / 10, W * 2, H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio((double) W / H);
    const int w = juce::jlimit(W * 6 / 10, W * 2, (int) p.state.getProperty("uiW", W));
    setSize(w, juce::roundToInt(w * (double) H / W));
    startTimerHz(30);
}
SpreekbuisEditor::~SpreekbuisEditor() { stopTimer(); setLookAndFeel(nullptr); }
void SpreekbuisEditor::paint(juce::Graphics& g) { g.fillAll(col::grey); }
void SpreekbuisEditor::resized() {
    content->setTransform(juce::AffineTransform::scale((float) getWidth() / W));
    proc.state.setProperty("uiW", getWidth(), nullptr);
    proc.state.setProperty("uiH", getHeight(), nullptr);
}
void SpreekbuisEditor::timerCallback() {
    auto& k = content->karaoke;
    if (k.typing && now() > typedUntil) { k.typing = false; k.typed.clear(); }
    content->refresh();
}
void SpreekbuisEditor::showPage(int page) { content->setPage(page); content->lineGlide.init = false; }   // (no glide in a still picture)
void SpreekbuisEditor::tickForTest() { content->refresh(); }
void SpreekbuisEditor::typeForTest(const juce::String& t) { content->karaoke.typed = t; content->karaoke.typing = t.isNotEmpty(); typedUntil = now() + 60; }

// Typing anywhere in the window is typing to the speech computer: Enter makes it say that.
bool SpreekbuisEditor::keyPressed(const juce::KeyPress& key) {
    auto& a = content->karaoke;
    if (key == juce::KeyPress::returnKey) {
        if (a.typed.isNotEmpty()) { proc.typeAndSpeak(a.typed); content->flash("> " + a.typed); }
        else proc.manualTrigger();
        a.typed.clear(); a.typing = false;
        return true;
    }
    if (key == juce::KeyPress::escapeKey) { a.typed.clear(); a.typing = false; return true; }
    if (key == juce::KeyPress::backspaceKey) { a.typed = a.typed.dropLastCharacters(1); a.typing = a.typed.isNotEmpty(); typedUntil = now() + 6; return true; }
    if (key == juce::KeyPress::leftKey) { content->setPage((content->page + kPages - 1) % kPages); return true; }
    if (key == juce::KeyPress::rightKey) { content->setPage((content->page + 1) % kPages); return true; }
    const juce::juce_wchar c = key.getTextCharacter();
    if (c == 32 && a.typed.isEmpty()) return false;   // (a first space is the host's: play / stop)
    if (c >= 32 && !key.getModifiers().isCommandDown() && !key.getModifiers().isCtrlDown() && a.typed.length() < 120) {
        a.typed += juce::String::charToString(c);
        a.typing = true; typedUntil = now() + 6;
        return true;
    }
    return false;
}
