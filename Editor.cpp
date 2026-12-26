#include "Processor.h"
#include <BinaryData.h>
using namespace juce;

// glow colour: warm amber at low Amount, deep red at 100 %
static Colour heat (float a) { return Colour (0xffffc46b).interpolatedWith (Colour (0xffff3b24), a); }

struct Face { Typeface::Ptr t = Typeface::createSystemTypefaceFor (BinaryData::RajdhaniBold_ttf, BinaryData::RajdhaniBold_ttfSize); };
static Font font (float h) { SharedResourcePointer<Face> f; return Font (FontOptions (f->t).withHeight (h)); }

struct Look : LookAndFeel_V4 {
    SharedResourcePointer<Face> face;   // keeps the embedded typeface alive
    Typeface::Ptr getTypefaceForFont (const Font&) override { return face->t; }
    float a = 0.5f; bool dark = false;
    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&) override {
        auto b = Rectangle<int> (x, y, w, h).toFloat().reduced (w > 100 ? 16.f : 11.f);
        const float d = jmin (b.getWidth(), b.getHeight()); b = b.withSizeKeepingCentre (d, d);
        const auto c = b.getCentre(); const float an = a0 + pos * (a1 - a0);
        g.setGradientFill ({ Colours::black.withAlpha (0.55f), c.x, c.y + d * 0.2f, Colours::transparentBlack, c.x, b.getBottom() + 14, true });
        g.fillEllipse (b.expanded (8).translated (0, 5));
        g.setGradientFill ({ Colour (0xff77797d), b.getX(), b.getY(), Colour (0xff08080a), b.getRight(), b.getBottom(), false });
        g.fillEllipse (b);
        g.setGradientFill ({ Colour (0xff18181a), b.getX(), b.getY(), Colour (0xff4a4b4f), b.getRight(), b.getBottom(), false });
        g.fillEllipse (b.reduced (d * 0.1f));
        const bool big = w > 100;
        const int leds = big ? 31 : 17;
        const float ringR = d / 2 + (big ? 9.f : 6.f), len = big ? 9.f : 5.f;
        for (int i = 0; i < leds; ++i) {
            const float f = i / (leds - 1.f), t = a0 + (a1 - a0) * f;
            const bool lit = pos > 0.001f && f <= pos + 0.001f;
            const Line<float> seg (c.getPointOnCircumference (ringR - len / 2, t), c.getPointOnCircumference (ringR + len / 2, t));
            const float th = big ? 3.6f : 2.4f;
            g.setColour (Colour (0xff050506)); g.drawLine (seg, th + 2.f);
            const Colour col = Colour (0xffffe2a8).interpolatedWith (Colour (0xffff2d55), f);   // ivory to crimson
            if (lit) { g.setColour (col.withAlpha (0.28f)); g.drawLine (seg, th + 5.f); }
            g.setColour (lit ? col : Colours::white.withAlpha (0.14f)); g.drawLine (seg, th);
            if (lit) { g.setColour (Colours::white.withAlpha (0.55f)); g.drawLine (seg, th * 0.3f); }
        }
        g.setColour (Colour (0xffd7d9de).withAlpha (0.7f)); g.drawEllipse (b.reduced (1.f), 1.3f);   // chrome rim
        g.setColour (Colours::white);
        g.drawLine ({ c.getPointOnCircumference (d * 0.2f, an), c.getPointOnCircumference (d * 0.38f, an) }, 3.5f);
    }
    void drawLabel (Graphics& g, Label& l) override {
        const auto bg = l.findColour (Label::backgroundColourId);
        if (! bg.isTransparent()) {
            auto r = l.getLocalBounds().toFloat().reduced (1);
            g.setColour (bg); g.fillRoundedRectangle (r, 4);
            g.setColour (Colours::white.withAlpha (0.18f)); g.drawRoundedRectangle (r, 4, 1);
        }
        if (! l.isBeingEdited()) {
            g.setColour (l.findColour (Label::textColourId)); g.setFont (font (l.getHeight() > 19 ? 17.f : 16.f));
            g.drawText (l.getText(), l.getLocalBounds(), Justification::centred);
        }
    }
    void drawButtonBackground (Graphics& g, Button& btn, const Colour&, bool over, bool down) override {
        const bool on = btn.getToggleState();
        auto b = btn.getLocalBounds().toFloat().reduced (3, 2).withTrimmedBottom (3);
        g.setColour (Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (b.expanded (2).translated (0, 3), 8);
        g.setColour (on ? Colour (0xff8a775a) : Colour (0xff08080a)); g.fillRoundedRectangle (b.translated (0, 3), 6);   // side wall
        if (down) b = b.translated (0, 2);
        if (on) { g.setColour (heat (a).withAlpha (0.45f)); g.drawRoundedRectangle (b.expanded (2), 8, 2.5f); }
        g.setGradientFill ({ on ? Colour (0xffffffff) : Colour (over ? 0xff95989f : 0xff7b7e85), 0, b.getY(),
                             on ? Colour (0xffcbb893) : Colour (0xff1b1c20), 0, b.getBottom(), false });
        g.fillRoundedRectangle (b, 6);
        g.setGradientFill ({ Colours::white.withAlpha (on ? 0.85f : 0.38f), 0, b.getY(),
                             Colours::white.withAlpha (0.04f), 0, b.getCentreY(), false });
        g.fillRoundedRectangle (b.reduced (2).withHeight (b.getHeight() * 0.45f), 4);   // gloss
        g.setColour (Colours::white.withAlpha (0.45f)); g.drawRoundedRectangle (b.reduced (0.8f), 6, 1);
    }
    void drawButtonText (Graphics& g, TextButton& b, bool, bool) override {
        g.setColour (b.getToggleState() ? Colour (0xff17130d) : Colours::white.withAlpha (0.9f));
        g.setFont (font (12.5f * 1.18f)); g.drawText (b.getButtonText(), b.getLocalBounds().withTrimmedBottom (3).translated (0, b.isDown() ? 2 : 0), Justification::centred);
    }
};

struct Control : Component {
    Slider s; Label name; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att;
    Control() {
        s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (Slider::TextBoxBelow, false, 66, 20);
        s.setColour (Slider::textBoxBackgroundColourId, Colour (0xff101012));
        s.setColour (Slider::textBoxTextColourId, Colours::white);
        s.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
        addAndMakeVisible (s); addAndMakeVisible (name); name.setJustificationType (Justification::centred);
        name.setFont (font (13.f * 1.18f)); name.setColour (Label::textColourId, Colours::white);
    }
    void attach (AbovProcessor& p, const String& id, const String& text) {
        name.setText (text, dontSendNotification);
        att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (p.apvts, id, s);
        const bool pc = id == "amount";
        s.textFromValueFunction = [pc] (double v) { return pc ? String (v, 0) + " %" : (v > 0.05 ? "+" : "") + String (v, 1) + " dB"; };
        s.valueFromTextFunction = [] (const String& t) { return t.getDoubleValue(); }; s.updateText();
        s.setDoubleClickReturnValue (true, p.apvts.getParameterRange (id).convertFrom0to1 (p.apvts.getParameter (id)->getDefaultValue()));
    }
    void resized() override { auto r = getLocalBounds(); name.setBounds (r.removeFromTop (18)); s.setBounds (r); }
};

struct Editor : AudioProcessorEditor, Timer {
    AbovProcessor& proc; Look look;
    Image sheet = ImageCache::getFromMemory (BinaryData::sprites_png, BinaryData::sprites_pngSize);
    Control amount, lim, low, mid, high, extra[3];
    TextButton natural { "NATURAL" }, aggressive { "AGGRESSIVE" }, power { "BYPASS" },
               settings { "SETTINGS" }, sc { "SC: INT" };
    std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment> bypassAtt, scAtt;
    float meter[7]{}, shown = 0, time = 0;

    float raw (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    Editor (AbovProcessor& p) : AudioProcessorEditor (p), proc (p) {
        setLookAndFeel (&look);
        for (Component* c : std::initializer_list<Component*> { &amount, &lim, &low, &mid, &high, &natural, &aggressive, &power, &settings, &sc })
            addAndMakeVisible (c);
        low.attach (proc, "lowGain", "LOW"); mid.attach (proc, "midGain", "MID"); high.attach (proc, "highGain", "HIGH");
        amount.attach (proc, "amount", "AMOUNT"); lim.attach (proc, "limiterDrive", "LIMITER");
        const char* ids[] = { "inputGain", "outputGain", "ceiling" }; const char* names[] = { "INPUT", "OUTPUT", "CEILING" };
        for (int i = 0; i < 3; ++i) { addChildComponent (extra[i]); extra[i].attach (proc, ids[i], names[i]); }
        power.setClickingTogglesState (true); sc.setClickingTogglesState (true); settings.setClickingTogglesState (true);
        bypassAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "bypass", power);
        scAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "scExt", sc);
        natural.onClick = [this] { setMode (0); }; aggressive.onClick = [this] { setMode (1); };
        settings.onClick = [this] { for (auto& k : extra) k.setVisible (settings.getToggleState()); };
        shown = raw ("amount") / 100.f; sync(); setSize (1000, 620); startTimerHz (30);
    }
    ~Editor() override { setLookAndFeel (nullptr); }
    void setMode (float v) { auto* q = proc.apvts.getParameter ("mode"); q->beginChangeGesture(); q->setValueNotifyingHost (v); q->endChangeGesture(); }
    void sync() {
        look.a = shown; look.dark = raw ("mode") > 0.5f;
        natural.setToggleState (! look.dark, dontSendNotification); aggressive.setToggleState (look.dark, dontSendNotification);
        sc.setButtonText (sc.getToggleState() ? "SC: EXT" : "SC: INT");
    }
    void timerCallback() override {
        const float v[7] = { proc.inPk, proc.inRms, proc.outPk, proc.outRms, proc.gr[0], proc.gr[1], proc.gr[2] };
        for (int i = 0; i < 7; ++i) meter[i] = jmax (v[i], meter[i] * 0.85f);
        shown += 0.18f * (raw ("amount") / 100.f - shown); time += 1.f / 30.f; sync(); repaint();
    }
    static void glow (Graphics& g, Point<float> p, float r, Colour c) {
        g.setGradientFill ({ c, p.x, p.y, c.withAlpha (0.f), p.x + r, p.y, true }); g.fillEllipse (p.x - r, p.y - r, 2 * r, 2 * r);
    }
    void character (Graphics& g) {
        static const float at[] = { 0, .14f, .29f, .43f, .57f, .71f, .86f, 1 };
        // eyes (x,y,x,y), then joint base and tip, in sprite-cell pixels
        static const float eye[8][4] = { {189,211,243,211}, {187,192,233,187}, {175,171,231,163}, {163,189,214,174},
                                         {166,168,212,155}, {148,139,197,116}, {147,139,195,116}, {149,137,196,114} };
        static const float jt[8][4] = { {0,0,0,0}, {0,0,292,180}, {295,218,296,192}, {285,226,312,203},
                                        {285,222,327,197}, {253,188,305,156}, {292,194,338,164}, {330,228,352,188} };
        int i = 0; while (i < 6 && shown >= at[i + 1]) ++i;
        const float t = jlimit (0.f, 1.f, (shown - at[i]) / (at[i + 1] - at[i]));
        const float blend = jlimit (0.f, 1.f, (t - 0.7f) / 0.3f);   // short cross-fade, no long double image
        const int top = blend > 0.5f ? i + 1 : i;
        const float sc_ = 0.89f + 0.04f * shown, ox = 500 - 200 * sc_, oy = 372 - 320 * sc_;
        auto pt = [&] (float x, float y) { return Point<float> (ox + x * sc_, oy + y * sc_); };

        glow (g, { 500, 230 }, 330, heat (shown).withAlpha (0.05f + 0.25f * shown));
        auto frame = [&] (int f, float alpha) {
            g.setOpacity (alpha);
            g.drawImage (sheet, roundToInt (ox), roundToInt (oy), roundToInt (400 * sc_), roundToInt (320 * sc_), f * 800, 0, 800, 640);
        };
        frame (i, 1.f - jmax (0.f, blend * 2 - 1));
        if (blend > 0) frame (i + 1, jmin (1.f, blend * 2));
        g.setOpacity (1.f);
        for (int e = 0; e < 2; ++e) {
            auto p = pt (eye[top][e * 2], eye[top][e * 2 + 1]);
            glow (g, p, 17 + 12 * shown, Colour (0xffff1200).withAlpha (0.55f * shown * shown));
        }
        if (top < 1) return;
        const auto base = pt (jt[top][0], jt[top][1]), tip = pt (jt[top][2], jt[top][3]);
        if (top >= 3 && top != 4) {   // these cut-outs lost the paper, so draw it
            g.setColour (Colour (0xff1b1410)); g.drawLine ({ base, tip }, 11);
            g.setColour (Colour (0xfff1e7d6)); g.drawLine ({ base, tip }, 7);
        }
        for (int s = 0; s < 14; ++s) {   // rising smoke, denser with Amount
            const float u = std::fmod (time * 0.22f + s / 14.f, 1.f);
            const Point<float> p (tip.x + std::sin (u * 7 + s) * 26 * u + 35 * u * shown, tip.y - u * 190);
            glow (g, p, 7 + 42 * u * (0.5f + shown), Colours::white.withAlpha ((1 - u) * (0.07f + 0.22f * shown)));
        }
        if (top < 2) return;
        const float flick = 0.9f + 0.1f * std::sin (time * 13);
        glow (g, tip, (12 + 70 * shown) * flick, Colour (0xffff5a0a).withAlpha (0.25f + 0.65f * shown));
        glow (g, tip, 6 + 7 * shown, Colour (0xffffe08a));
    }
    void plate (Graphics& g, Rectangle<float> r, bool recessed) {
        const bool d = look.dark;
        Colour top (d ? 0xff34363c : 0xffc3c7cd), bot (d ? 0xff0e0e11 : 0xff5f636a);
        if (recessed) { top = Colour (d ? 0xff050507 : 0xff2b2d32); bot = Colour (d ? 0xff1e1f24 : 0xff858990); }
        else for (int i = 6; i > 0; --i) {   // drop shadow
            g.setColour (Colours::black.withAlpha (0.11f)); g.fillRoundedRectangle (r.expanded (i * 0.7f).translated (0, 3), 10.f + i);
        }
        g.setGradientFill ({ top, 0, r.getY(), bot, 0, r.getBottom(), false }); g.fillRoundedRectangle (r, 9);
        Random rnd (7);
        for (int i = 4; i < (int) r.getHeight() - 4; ++i) {
            g.setColour (Colours::white.withAlpha (rnd.nextFloat() * (d ? 0.022f : 0.05f)));
            g.fillRect (r.getX() + 3, r.getY() + i, r.getWidth() - 6, 1.f);
        }
        // bevel: lit top-left edge and shaded bottom-right (inverted when recessed)
        const Colour light = Colours::white.withAlpha (d ? 0.34f : 0.75f), shade = Colours::black.withAlpha (0.75f);
        g.setGradientFill ({ recessed ? shade : light, r.getX(), r.getY(), recessed ? light : shade, r.getX() + 60, r.getBottom(), false });
        g.drawRoundedRectangle (r.reduced (1.5f), 8, 3);
        g.setColour (Colours::black.withAlpha (0.8f)); g.drawRoundedRectangle (r, 9, 1);
    }
    void screw (Graphics& g, float x, float y) {
        g.setGradientFill ({ Colour (0xffd5d7da), x - 4, y - 4, Colour (0xff36373b), x + 4, y + 4, false });
        g.fillEllipse (x - 5, y - 5, 10, 10);
        g.setColour (Colour (0xff1a1a1c)); g.drawLine (x - 3, y + 2, x + 3, y - 2, 1.5f);
    }
    void text (Graphics& g, const String& s, int x, int y, int w, float size = 11.f, float alpha = 0.92f) {
        g.setFont (font (size * 1.18f));
        g.setColour (Colours::black.withAlpha (0.6f)); g.drawText (s, x, y + 1, w, (int) size + 6, Justification::centred);
        g.setColour (Colours::white.withAlpha (alpha)); g.drawText (s, x, y, w, (int) size + 6, Justification::centred);
    }
    void bar (Graphics& g, float x, float y, float h, float n) {
        g.setColour (Colour (0xff060607)); g.fillRoundedRectangle (x - 1, y - 1, 12, h + 2, 2);
        const int count = 40, lit = roundToInt (jlimit (0.f, 1.f, n) * count);
        for (int i = 0; i < count; ++i) {
            const Colour c (i > 35 ? 0xffff5a3c : i > 29 ? 0xffffc94d : 0xff55d68a);
            g.setColour (i < lit ? c : c.withAlpha (0.09f));
            g.fillRect (x + 1, y + h - (i + 1) * h / count, 8.f, h / count - 1.f);
        }
    }
    void readout (Graphics& g, int x, int y, int w, const String& s) {
        g.setColour (Colour (0xff08080a)); g.fillRoundedRectangle ((float) x, (float) y, (float) w, 18, 4);
        text (g, s, x, y + 1, w, 10);
    }
    void ioMeter (Graphics& g, int x, int first, const String& title) {
        text (g, title, x, 390, 116, 12);
        auto db = [&] (int i) { return Decibels::gainToDecibels (meter[i], -60.f); };
        for (int c = 0; c < 2; ++c) {
            const int bx = x + 24 + c * 56;
            text (g, c == 0 ? "PEAK" : "RMS", bx - 18, 410, 46, 10, 0.7f);
            bar (g, (float) bx, 430, 130, (db (first + c) + 60) / 60);
            readout (g, bx - 19, 570, 48, db (first + c) <= -59.9f ? String ("-inf") : String (db (first + c), 1));
        }
        for (int v : { 0, -12, -24, -36, -48 })
            text (g, String (v), x + 40, roundToInt (430 - 7 - v / 60.f * 130), 34, 9, 0.6f);
    }
    void paint (Graphics& g) override {
        g.fillAll (Colour (0xff050506));
        plate (g, { 4, 4, 992, 612 }, false);
        plate (g, { 14, 68, 972, 304 }, true);       // character window
        for (auto r : { Rectangle<float> (14, 380, 128, 226), { 148, 380, 222, 226 }, { 376, 380, 248, 226 },
                        { 630, 380, 148, 226 }, { 784, 380, 74, 226 }, { 864, 380, 122, 226 } })
            plate (g, r, false);
        {
            Graphics::ScopedSaveState ss (g); g.reduceClipRegion (16, 70, 968, 301);
            character (g);
        }
        glow (g, { 500, 372 }, 260, heat (shown).withAlpha (0.16f * shown));
        g.setColour (heat (shown).withAlpha (0.15f + 0.55f * shown)); g.drawRoundedRectangle (14, 68, 972, 304, 8, 1.5f);
        for (float x : { 16.f, 984.f }) for (float y : { 16.f, 604.f }) screw (g, x, y);
        text (g, String (CharPointer_UTF8 ("\xce\x9b   B   O   V")), 350, 10, 300, 30);
        g.setColour (Colour (0xffd6d8dd)); g.fillRoundedRectangle (461, 44, 78, 19, 4);
        g.setColour (Colours::black); g.setFont (font (15)); g.drawText ("by gebe", 461, 44, 78, 19, Justification::centred);
        ioMeter (g, 20, 0, "INPUT"); ioMeter (g, 867, 2, "OUTPUT");
        text (g, "EQUALIZER", 148, 387, 222, 12);
        text (g, "GAIN REDUCTION", 630, 390, 148, 12);
        const char* n[] = { "LOW", "MID", "HIGH" };
        for (int b = 0; b < 3; ++b) {
            const int x = 653 + b * 46;
            text (g, n[b], x - 18, 410, 46, 10, 0.7f);
            g.setColour (Colour (0xff060607)); g.fillRoundedRectangle ((float) x, 430, 10, 130, 2);
            const int lit = roundToInt (jlimit (0.f, 1.f, meter[4 + b] / 12) * 40);
            g.setColour (heat (shown));
            for (int i = 0; i < lit; ++i) g.fillRect ((float) x + 1, 430 + i * 3.25f, 8.f, 2.25f);   // falls from the top
            readout (g, x - 16, 570, 42, String (meter[4 + b] > 0.05f ? -meter[4 + b] : 0.0f, 1));
        }
    }
    void resized() override {
        power.setBounds (34, 20, 124, 38); settings.setBounds (864, 20, 104, 38);
        low.setBounds (152, 434, 72, 124); mid.setBounds (223, 434, 72, 124); high.setBounds (294, 434, 72, 124);
        natural.setBounds (386, 387, 114, 28); aggressive.setBounds (500, 387, 114, 28);
        amount.setBounds (415, 418, 170, 186); amount.name.setVisible (true);
        lim.setBounds (785, 392, 72, 140); sc.setBounds (788, 552, 66, 28);
        for (int i = 0; i < 3; ++i) extra[i].setBounds (30 + i * 90, 84, 85, 115);
    }
};
AudioProcessorEditor* AbovProcessor::createEditor() { return new Editor (*this); }
