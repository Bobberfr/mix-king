#include "PluginEditor.h"

namespace
{
const juce::Colour kRed (0xffff2b2b);
const juce::Colour kSoftRed (0xffff7070);
const juce::Colour kDeep (0xffb80000);

constexpr int kCellW = 70;
constexpr int kCellH = 100;
constexpr int kPad = 10;
constexpr int kTitleH = 24;
constexpr int kGap = 12;
constexpr int kMargin = 14;
constexpr int kTop = 84;
constexpr int kRowH = kTitleH + kCellH + 10;

juce::Font makeFont (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}
} // namespace

//==============================================================================
MixKingLookAndFeel::MixKingLookAndFeel()
{
    const auto clear = juce::Colours::transparentBlack;

    setColour (juce::Slider::textBoxTextColourId, kRed);
    setColour (juce::Slider::textBoxBackgroundColourId, clear);
    setColour (juce::Slider::textBoxOutlineColourId, clear);
    setColour (juce::Slider::textBoxHighlightColourId, kDeep);

    setColour (juce::Label::textColourId, kRed);

    setColour (juce::TextEditor::backgroundColourId, juce::Colours::black);
    setColour (juce::TextEditor::textColourId, kRed);
    setColour (juce::TextEditor::highlightColourId, kDeep);
    setColour (juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TextEditor::outlineColourId, kRed);
    setColour (juce::TextEditor::focusedOutlineColourId, kRed);
    setColour (juce::CaretComponent::caretColourId, kRed);

    setColour (juce::ComboBox::backgroundColourId, juce::Colours::black);
    setColour (juce::ComboBox::textColourId, kRed);
    setColour (juce::ComboBox::outlineColourId, kRed);
    setColour (juce::ComboBox::arrowColourId, kRed);

    setColour (juce::PopupMenu::backgroundColourId, juce::Colours::black);
    setColour (juce::PopupMenu::textColourId, kRed);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, kDeep);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

juce::Label* MixKingLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = juce::LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (makeFont (13.0f));
    return l;
}

void MixKingLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                           float pos, float a0, float a1, juce::Slider&)
{
    const auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (7.0f);
    const float d = std::min (r.getWidth(), r.getHeight());
    const auto c = r.getCentre();
    const float rad = d * 0.5f;
    const auto knob = juce::Rectangle<float> (d, d).withCentre (c);

    g.setColour (juce::Colour (0xff160000));
    g.fillEllipse (knob);

    juce::Path track;
    track.addCentredArc (c.x, c.y, rad, rad, 0.0f, a0, a1, true);
    g.setColour (juce::Colour (0xff4d0000));
    g.strokePath (track, juce::PathStrokeType (3.0f));

    const float ang = a0 + pos * (a1 - a0);
    juce::Path val;
    val.addCentredArc (c.x, c.y, rad, rad, 0.0f, a0, ang, true);
    g.setColour (kRed);
    g.strokePath (val, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (kRed.withAlpha (0.35f));
    g.drawEllipse (knob.reduced (7.0f), 1.0f);

    juce::Path p;
    p.addRoundedRectangle (-1.6f, -rad + 6.0f, 3.2f, rad * 0.42f, 1.5f);
    g.setColour (kRed);
    g.fillPath (p, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
}

//==============================================================================
MixKingEditor::MixKingEditor (MixKingProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    const auto& defs = mk::paramDefs();
    for (size_t i = 0; i < defs.size(); ++i)
    {
        auto k = std::make_unique<Knob>();

        k->label.setText (defs[i].name, juce::dontSendNotification);
        k->label.setJustificationType (juce::Justification::centred);
        k->label.setFont (makeFont (12.0f, true));
        k->label.setColour (juce::Label::textColourId, kRed);
        k->label.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (k->label);

        k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, kCellW, 16);
        k->slider.setTextBoxIsEditable (true);
        k->slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                       juce::MathConstants<float>::pi * 2.8f, true);
        addAndMakeVisible (k->slider);

        k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            proc.apvts, defs[i].id, k->slider);

        knobs.push_back (std::move (k));
    }

    for (int i = 0; i < proc.getNumPresets(); ++i)
        presetBox.addItem (proc.getPresetName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("Vocal Presets...");
    presetBox.onChange = [this] { proc.applyPreset (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);

    addMouseListener (this, true);
    setSize (1180, 540);
    startTimerHz (30);
}

MixKingEditor::~MixKingEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

//==============================================================================
void MixKingEditor::resized()
{
    panels.clear();
    meterBounds = {};

    presetBox.setBounds (getWidth() - kMargin - 250, 24, 250, 30);

    const auto& defs = mk::paramDefs();

    juce::StringArray groups;
    for (const auto& d : defs)
        groups.addIfNotAlreadyThere (d.group);

    int x = kMargin, y = kTop;
    int lastRowY = y;

    for (const auto& gname : groups)
    {
        std::vector<size_t> idx;
        for (size_t i = 0; i < defs.size(); ++i)
            if (juce::String (defs[i].group) == gname)
                idx.push_back (i);

        const int w = (int) idx.size() * kCellW + 2 * kPad;

        if (x + w > getWidth() - kMargin && x > kMargin)
        {
            x = kMargin;
            y += kRowH + kGap;
        }

        panels.push_back ({ gname, juce::Rectangle<int> (x, y, w, kRowH) });

        for (size_t j = 0; j < idx.size(); ++j)
        {
            auto& k = *knobs[idx[j]];
            k.cell = juce::Rectangle<int> (x + kPad + (int) j * kCellW, y + kTitleH, kCellW, kCellH);
            auto c = k.cell;
            k.label.setBounds (c.removeFromTop (16));
            k.slider.setBounds (c);
        }

        x += w + kGap;
        lastRowY = y;
    }

    // meters panel fills the free space at the end of the last row
    const int mw = getWidth() - kMargin - x;
    if (mw > 180)
    {
        const juce::Rectangle<int> b (x, lastRowY, mw, kRowH);
        panels.push_back ({ "METERS", b });
        meterBounds = b.reduced (16, 0).withTrimmedTop (kTitleH + 6).withTrimmedBottom (10);
    }

    crownImage = juce::Image (juce::Image::ARGB, juce::jmax (1, getWidth()), juce::jmax (1, getHeight()), true);
    juce::Graphics ig (crownImage);
    drawCrown (ig, getLocalBounds().toFloat());
}

void MixKingEditor::drawCrown (juce::Graphics& g, juce::Rectangle<float> area)
{
    const float cw = 100.0f, ch = 74.0f;
    const float scale = std::min (area.getWidth() * 0.92f / cw, area.getHeight() * 0.98f / ch);
    const float ox = area.getCentreX() - cw * scale * 0.5f;
    const float oy = area.getCentreY() - ch * scale * 0.5f + 24.0f;
    const auto T = juce::AffineTransform::scale (scale).translated (ox, oy);

    juce::Path body;
    body.startNewSubPath (6.0f, 72.0f);
    body.lineTo (0.0f, 18.0f);
    body.lineTo (26.0f, 44.0f);
    body.lineTo (50.0f, 6.0f);
    body.lineTo (74.0f, 44.0f);
    body.lineTo (100.0f, 18.0f);
    body.lineTo (94.0f, 72.0f);
    body.closeSubPath();
    body.applyTransform (T);

    juce::Path band;
    band.addRoundedRectangle (4.0f, 58.0f, 92.0f, 14.0f, 3.0f);
    band.applyTransform (T);

    juce::Path tips;
    tips.addEllipse (-4.0f, 12.0f, 8.0f, 8.0f);
    tips.addEllipse (46.0f, 2.0f, 8.0f, 8.0f);
    tips.addEllipse (96.0f, 12.0f, 8.0f, 8.0f);
    tips.applyTransform (T);

    juce::Path jewels;
    for (float jx : { 18.0f, 34.0f, 50.0f, 66.0f, 82.0f })
        jewels.addEllipse (jx - 3.0f, 62.0f, 6.0f, 6.0f);
    jewels.applyTransform (T);

    g.setColour (juce::Colour (0xffd00000).withAlpha (0.36f));
    g.fillPath (body);
    g.setColour (juce::Colour (0xffe00000).withAlpha (0.50f));
    g.fillPath (band);
    g.setColour (juce::Colour (0xffff2b2b).withAlpha (0.60f));
    g.fillPath (tips);
    g.setColour (juce::Colour (0xffff4040).withAlpha (0.75f));
    g.fillPath (jewels);

    g.setColour (kRed.withAlpha (0.65f));
    g.strokePath (body, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved));
    g.strokePath (band, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved));
}

//==============================================================================
void MixKingEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
    g.drawImageAt (crownImage, 0, 0);

    g.setColour (kRed);
    g.setFont (makeFont (46.0f, true));
    g.drawText ("MIX KING", 20, 6, 400, 54, juce::Justification::centredLeft);

    g.setFont (makeFont (12.0f));
    g.drawText ("VOCAL MIXING + MASTERING SUITE", 24, 58, 360, 18, juce::Justification::centredLeft);

    g.setFont (makeFont (12.0f));
    g.setColour (kSoftRed);
    g.drawText ("Hover any control to see what it does  |  Double-click a knob to reset it",
                getWidth() - kMargin - 250 - 520, 28, 510, 20, juce::Justification::centredRight);

    for (const auto& p : panels)
    {
        const auto b = p.bounds.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.58f));
        g.fillRoundedRectangle (b, 10.0f);
        g.setColour (kRed.withAlpha (0.75f));
        g.drawRoundedRectangle (b, 10.0f, 1.5f);

        g.setColour (kRed);
        g.setFont (makeFont (13.0f, true));
        g.drawText (p.title, p.bounds.withHeight (kTitleH).reduced (12, 0), juce::Justification::centredLeft);
    }

    drawMeters (g);
}

void MixKingEditor::drawMeters (juce::Graphics& g)
{
    if (meterBounds.isEmpty())
        return;

    auto area = meterBounds;

    auto drawBar = [&] (juce::Rectangle<int> r, const juce::String& text, float norm)
    {
        norm = juce::jlimit (0.0f, 1.0f, norm);
        const auto rf = r.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.fillRoundedRectangle (rf, 4.0f);
        g.setColour (kRed);
        g.fillRoundedRectangle (rf.withWidth (rf.getWidth() * norm), 4.0f);
        g.setColour (kRed.withAlpha (0.8f));
        g.drawRoundedRectangle (rf, 4.0f, 1.2f);
        g.setFont (makeFont (12.0f, true));
        g.setColour (juce::Colours::white);
        g.drawText (text, r.reduced (8, 0), juce::Justification::centredLeft);
    };

    const auto grRow = area.removeFromTop (28);
    area.removeFromTop (8);
    const auto pkRow = area.removeFromTop (28);

    drawBar (grRow, "GAIN REDUCTION  " + juce::String (dispGr, 1) + " dB", -dispGr / 24.0f);

    const float pkDb = juce::Decibels::gainToDecibels (dispPeak, -60.0f);
    drawBar (pkRow, "OUTPUT PEAK  " + juce::String (pkDb, 1) + " dB", (pkDb + 48.0f) / 48.0f);
}

void MixKingEditor::timerCallback()
{
    dispGr = std::min (proc.grMeter.load(), dispGr * 0.9f);
    dispPeak = std::max (proc.outPeak.load(), dispPeak * 0.92f);

    if (! meterBounds.isEmpty())
        repaint (meterBounds.expanded (4));
}

//==============================================================================
void MixKingEditor::updateHover (juce::Point<int> p)
{
    int found = -1;
    for (size_t i = 0; i < knobs.size(); ++i)
        if (knobs[i]->cell.contains (p))
        {
            found = (int) i;
            break;
        }

    if (found != hover)
    {
        hover = found;
        repaint();
    }
}

void MixKingEditor::mouseMove (const juce::MouseEvent& e)
{
    updateHover (e.getEventRelativeTo (this).getPosition());
}

void MixKingEditor::mouseExit (const juce::MouseEvent& e)
{
    updateHover (e.getEventRelativeTo (this).getPosition());
}

void MixKingEditor::paintOverChildren (juce::Graphics& g)
{
    if (hover < 0 || hover >= (int) knobs.size())
        return;

    const auto& d = mk::paramDefs()[(size_t) hover];

    juce::AttributedString as;
    as.setJustification (juce::Justification::topLeft);
    as.append (juce::String (d.name).toUpperCase() + "   (" + d.group + ")\n", makeFont (14.0f, true), kRed);
    as.append (d.help, makeFont (13.0f), kSoftRed);

    juce::TextLayout tl;
    tl.createLayout (as, 300.0f);

    const float w = 320.0f;
    const float h = tl.getHeight() + 22.0f;
    const auto cell = knobs[(size_t) hover]->cell.toFloat();

    float bx = juce::jlimit (8.0f, (float) getWidth() - w - 8.0f, cell.getCentreX() - w * 0.5f);
    float by = cell.getBottom() + 6.0f;
    if (by + h > (float) getHeight() - 8.0f)
        by = cell.getY() - h - 6.0f;

    const juce::Rectangle<float> box (bx, by, w, h);

    g.setColour (juce::Colours::black.withAlpha (0.96f));
    g.fillRoundedRectangle (box, 8.0f);
    g.setColour (kRed);
    g.drawRoundedRectangle (box, 8.0f, 2.0f);
    tl.draw (g, box.reduced (10.0f, 10.0f));
}
