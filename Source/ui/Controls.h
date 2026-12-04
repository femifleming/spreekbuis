// Table rows as controls (Luftlinie's Source/ui/Controls.h, in Spreekbuis's namespace): a name on the left, the value
// on the right, an orange fill under the pointer, ink while dragging. A value row is dragged (up or to the right is
// more, shift is fine), turned with the wheel, typed after a double-click and reset with alt/option-click; a choice
// row opens its list on a click and steps on a drag or the wheel; a switch row is a word that changes (on / off).
#pragma once
#include "Theme.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>

namespace sbui
{
class Row : public juce::Component, public juce::SettableTooltipClient
{
public:
    juce::String label;
    juce::Colour bg = col::grey;
    float textH = 13.5f;
    bool monoLabel = false;
    bool head = false;               // a section's own row: its name as a headline
    bool cell = false;               // a board cell: the value alone, on the left
    bool highlight = false;          // drawn orange regardless of hover
    bool poll = false;               // the value is not a parameter: look for changes on every tick
    std::function<juce::String()> valueText;
    std::function<bool()> lit;       // a 3 px orange bar on the left ("this one is on")
    std::function<bool()> quiet;     // the value in dim type (off)

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const bool hot = isMouseOverOrDragging() || highlight;
        juce::Colour fill = bg, fg = col::on (bg);
        if (dragging) { fill = col::ink; fg = col::night; }
        else if (hot) { fill = col::orange; fg = col::onOrange; }
        if (fill != bg) { g.setColour (fill); g.fillRect (r); }
        const bool plain = fill == bg;
        if (plain && lit && lit()) { g.setColour (col::orange); g.fillRect (r.withWidth (3.0f)); }
        const float pad = head ? 12.0f : 8.0f;
        const auto inner = r.withTrimmedLeft (pad).withTrimmedRight (8.0f);
        shown = valueText ? valueText() : juce::String();
        const auto v = scr.get ("v", shown, nowS());
        const auto vf = mono (cell ? textH : std::min (textH, 13.5f));
        if (cell)
        {
            g.setColour ((plain && quiet && quiet()) ? col::dim : fg); g.setFont (vf);
            g.drawText (v, inner, juce::Justification::centredLeft, true);
            return;
        }
        const float vw = std::min (inner.getWidth() * 0.72f, width (vf, v) + 2.0f);
        g.setColour (fg.withAlpha (enabled() ? 1.0f : 0.45f));
        g.setFont (head ? sans (textH, true) : monoLabel ? mono (textH) : sans (textH));
        g.drawText (label, inner.withTrimmedRight (vw + 6.0f), juce::Justification::centredLeft, true);
        g.setColour ((plain && quiet && quiet()) ? col::dim : fg.withAlpha (enabled() ? 1.0f : 0.45f));
        g.setFont (vf);
        g.drawText (v, inner, juce::Justification::centredRight, true);
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    virtual bool enabled() const { return true; }
    // once a frame: a flapping value keeps drawing until it has settled; a polled one is drawn when it changed
    void tick()
    {
        if (! scr.settled ("v", nowS())) { repaint(); return; }
        if (poll && valueText && valueText() != shown) repaint();
    }

protected:
    bool dragging = false;
    Scramble scr;
    juce::String shown;
};

class ParamRow : public Row, private juce::AudioProcessorParameter::Listener, private juce::AsyncUpdater
{
public:
    enum Kind { value, choice, toggle };

    ParamRow (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& lbl, Kind k)
        : param (s.getParameter (id)), kind (k)
    {
        jassert (param != nullptr);
        label = lbl.isNotEmpty() ? lbl : (param ? param->getName (64) : id);
        if (kind == toggle)
        {
            valueText = [this] { return juce::String (param && param->getValue() > 0.5f ? "on" : "off"); };
            quiet = [this] { return param == nullptr || param->getValue() <= 0.5f; };
        }
        else valueText = [this] { return param ? param->getCurrentValueAsText() : juce::String(); };
        itemText = [this] (int i) { return param->getText ((float) i / (float) std::max (1, param->getNumSteps() - 1), 64); };
        if (param) param->addListener (this);
    }
    ~ParamRow() override { cancelPendingUpdate(); if (param) param->removeListener (this); }

    std::function<juce::String (int)> itemText;   // a choice's entries, as its list shows them

    int steps() const { return param ? param->getNumSteps() : 0; }
    bool stepped() const { const int n = steps(); return n > 1 && n < 200; }
    int index() const { return (int) std::round (param->getValue() * (float) (steps() - 1)); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! param) return;
        if (e.mods.isAltDown()) { set (param->getDefaultValue()); return; }
        start = param->getValue(); moved = false; dragging = true; down = e.getPosition();
        param->beginChangeGesture();
        repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! param || ! dragging) return;
        const float d = (float) (down.y - e.y) + (float) (e.x - down.x);   // up or to the right is more
        if (std::abs (d) > 3) moved = true;
        if (! moved) return;
        if (kind != value && stepped())
        {
            const int k = (int) std::round (d / 12.0f);
            set (juce::jlimit (0.0f, 1.0f, start + (float) k / (float) (steps() - 1)), false);
        }
        else set (juce::jlimit (0.0f, 1.0f, start + d / (e.mods.isShiftDown() ? 1200.0f : 240.0f)), false);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (! param || ! dragging) return;
        const bool click = ! moved && ! e.mods.isAltDown() && getLocalBounds().contains (e.getPosition());
        if (click && kind == toggle) set (param->getValue() > 0.5f ? 0.0f : 1.0f, false);
        param->endChangeGesture();
        dragging = false; repaint();
        if (click && kind == choice) showList();
    }
    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if (! param || kind != value) return;
        typing = std::make_unique<juce::TextEditor>();
        auto* ed = typing.get();
        ed->setFont (mono (std::min (textH, 13.5f)));
        ed->setColour (juce::TextEditor::backgroundColourId, col::night);
        ed->setColour (juce::TextEditor::textColourId, col::ink);
        ed->setColour (juce::TextEditor::outlineColourId, col::orange);
        ed->setColour (juce::TextEditor::focusedOutlineColourId, col::orange);
        ed->setText (valueText ? valueText() : param->getCurrentValueAsText(), false);
        ed->setJustification (juce::Justification::centredRight);
        ed->setBounds (getLocalBounds().withTrimmedLeft (getWidth() / 2));
        ed->onReturnKey = [this, ed] { set (param->getValueForText (ed->getText())); closeTyping (ed); };
        ed->onEscapeKey = [this, ed] { closeTyping (ed); };
        ed->onFocusLost = [this, ed] { closeTyping (ed); };
        addAndMakeVisible (ed);
        ed->grabKeyboardFocus();
        ed->selectAll();
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        if (! param) return;
        const float d = (std::abs (w.deltaY) > 0.0f ? w.deltaY : w.deltaX) * (w.isReversed ? -1.0f : 1.0f);
        if (stepped())
        {
            if (std::abs (d) < 0.01f) return;
            set (juce::jlimit (0.0f, 1.0f, param->getValue() + (d > 0 ? 1.0f : -1.0f) / (float) (steps() - 1)));
        }
        else set (juce::jlimit (0.0f, 1.0f, param->getValue() + d * 0.05f));
    }
    juce::RangedAudioParameter* param = nullptr;

private:
    Kind kind;
    float start = 0; bool moved = false; juce::Point<int> down;
    std::unique_ptr<juce::TextEditor> typing;   // the field a double-click opens
    // hide it now, let go of it once its own callback has returned
    void closeTyping (juce::TextEditor* ed)
    {
        ed->setVisible (false);
        juce::Component::SafePointer<ParamRow> safe (this);
        juce::MessageManager::callAsync ([safe, ed] { if (safe && safe->typing.get() == ed) safe->typing.reset(); });
    }
    void set (float v, bool gesture = true)
    {
        if (gesture) param->beginChangeGesture();
        param->setValueNotifyingHost (v);
        if (gesture) param->endChangeGesture();
    }
    // the choice's whole list, the current one marked
    void showList()
    {
        juce::PopupMenu m;
        m.setLookAndFeel (&getLookAndFeel());
        const int n = steps(), cur = index();
        for (int i = 0; i < n; ++i) m.addItem (i + 1, itemText (i), true, i == cur);
        juce::Component::SafePointer<ParamRow> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()), [safe, n] (int r) {
            if (safe && r > 0 && n > 1) safe->set ((float) (r - 1) / (float) (n - 1));
        });
    }
    void parameterValueChanged (int, float) override { triggerAsyncUpdate(); }
    void parameterGestureChanged (int, bool) override {}
    void handleAsyncUpdate() override { repaint(); }
};

// a row that runs an action or shows something that is not a plug-in parameter (the preset, reload, speak...)
class ActionRow : public Row
{
public:
    ActionRow() { poll = true; }
    std::function<void()> onClick;
    void mouseDown (const juce::MouseEvent&) override { dragging = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        dragging = false; repaint();
        if (onClick && getLocalBounds().contains (e.getPosition()) && enabled()) onClick();
    }
};

// a row whose value is typed in place (the Orca port)
class TextRow : public Row
{
public:
    explicit TextRow (juce::TextEditor& e) : ed (e) { addAndMakeVisible (ed); }
    void resized() override { ed.setBounds (getLocalBounds().withTrimmedLeft (getWidth() / 2).reduced (0, 2)); }
    void mouseUp (const juce::MouseEvent&) override { ed.grabKeyboardFocus(); ed.selectAll(); }
private:
    juce::TextEditor& ed;
};
}
