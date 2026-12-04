// Spreekbuis 2 — the window, in the Luftlinie look: three flat dark fields, hairlines, Inter and IBM Plex Mono, one
// orange. A header strip (the name, the three pages, the bank's status, the page counter), the karaoke line with
// Sanne, the page's columns of rows, the keys, and a footer strip. Dark only.
#pragma once
#include "Processor.h"
#include "ui/Controls.h"

namespace sbui {
// what JUCE draws by itself (lists, tips, the text fields, the list editor's two buttons), flat
struct Look : juce::LookAndFeel_V4 {
    Look();
    void drawPopupMenuBackground(juce::Graphics&, int, int) override;
    void drawPopupMenuItem(juce::Graphics&, const juce::Rectangle<int>&, bool, bool, bool, bool, bool, const juce::String&, const juce::String&,
                           const juce::Drawable*, const juce::Colour*) override;
    void drawPopupMenuSectionHeader(juce::Graphics&, const juce::Rectangle<int>&, const juce::String&) override;
    void getIdealPopupMenuItemSize(const juce::String&, bool, int, int&, int&) override;
    int getPopupMenuBorderSize() override { return 0; }
    int getMenuWindowFlags() override { return 0; }   // no shadow
    juce::Font getPopupMenuFont() override { return mono(13); }
    juce::Font getLabelFont(juce::Label&) override { return mono(11); }
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return sans(13); }
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;
    void fillTextEditorBackground(juce::Graphics&, int, int, juce::TextEditor&) override;
    void drawTextEditorOutline(juce::Graphics&, int, int, juce::TextEditor&) override;
    void drawScrollbar(juce::Graphics&, juce::ScrollBar&, int, int, int, int, bool, int, int, bool, bool) override;
    juce::Rectangle<int> getTooltipBounds(const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
    void drawTooltip(juce::Graphics&, const juce::String&, int, int) override;
    void drawCornerResizer(juce::Graphics&, int, int, bool, bool) override;
};
} // namespace sbui

class SpreekbuisEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit SpreekbuisEditor(SpreekbuisProcessor&);
    ~SpreekbuisEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
    static constexpr int W = 1180, H = 800;
    static constexpr int kPages = 3;   // klanken (1.0's panels), spraak + fx, mod

    // tests / screenshots
    void showPage(int page);
    void tickForTest();
    void typeForTest(const juce::String& t);

private:
    void timerCallback() override;
    SpreekbuisProcessor& proc;
    sbui::Look look;
    struct Content;
    std::unique_ptr<Content> content;
    juce::TooltipWindow tips { this, 700 };
    double typedUntil = 0;
};
