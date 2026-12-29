#include "PluginEditor.h"
#include <cmath>

void FuturisticKnobLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                                  float sliderPos, float startAngle, float endAngle,
                                                  juce::Slider&)
{
    const float radius = (float) juce::jmin (w, h) * 0.42f;
    const float cx = (float) x + (float) w * 0.5f;
    const float cy = (float) y + (float) h * 0.5f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    // Aro exterior metalico oscuro
    g.setColour (juce::Colour::fromRGB (18, 24, 34));
    g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (juce::Colour::fromRGB (46, 58, 76));
    g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.5f);

    // Arco de progreso iluminado en cian
    juce::Path bgArc, valArc;
    bgArc.addCentredArc (cx, cy, radius + 4.5f, radius + 4.5f, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour::fromRGB (34, 44, 58));
    g.strokePath (bgArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    valArc.addCentredArc (cx, cy, radius + 4.5f, radius + 4.5f, 0.0f, startAngle, angle, true);
    g.setColour (juce::Colour::fromRGB (56, 189, 248));
    g.strokePath (valArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Indicador radial
    juce::Path pointer;
    pointer.addRoundedRectangle (-1.6f, -radius + 4.0f, 3.2f, radius * 0.55f, 1.2f);
    g.setColour (juce::Colours::white);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (cx, cy));
}

AfinadorLittleAudioProcessorEditor::AfinadorLittleAudioProcessorEditor (AfinadorLittleAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (980, 560);

    static const char* noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int i = 0; i < 12; ++i) rootBox.addItem (noteNames[i], i + 1);
    const auto& scales = AfinadorLittleAudioProcessor::getScales();
    for (int i = 0; i < (int) scales.size(); ++i) scaleBox.addItem (scales[(size_t) i].name, i + 1);
    colorBox.addItem ("Azul", 1);
    colorBox.addItem ("Blanco", 2);

    for (auto* box : { &rootBox, &scaleBox, &colorBox })
    {
        box->setColour (juce::ComboBox::backgroundColourId, juce::Colour::fromRGB (16, 22, 32));
        box->setColour (juce::ComboBox::textColourId, juce::Colours::white);
        box->setColour (juce::ComboBox::outlineColourId, juce::Colour::fromRGB (56, 189, 248).withAlpha (0.4f));
        addAndMakeVisible (*box);
    }

    rootAtt  = std::make_unique<ChoiceAtt> (p.apvts, "root", rootBox);
    scaleAtt = std::make_unique<ChoiceAtt> (p.apvts, "scale", scaleBox);
    colorAtt = std::make_unique<ChoiceAtt> (p.apvts, "gridColor", colorBox);

    auto styleBtn = [] (juce::TextButton& b, bool accent)
    {
        b.setColour (juce::TextButton::buttonColourId, accent ? juce::Colour::fromRGB (14, 116, 144) : juce::Colour::fromRGB (22, 30, 42));
        b.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    };
    styleBtn (detectScaleBtn, true);
    styleBtn (cutModeBtn, false);
    styleBtn (snapAllBtn, false);

    detectScaleBtn.onClick = [this]
    {
        audioProcessor.detectScaleFromHistory();
        repaint();
    };
    cutModeBtn.onClick = [this]
    {
        cutModeActive = !cutModeActive;
        cutModeBtn.setColour (juce::TextButton::buttonColourId,
                              cutModeActive ? juce::Colour::fromRGB (2, 132, 199) : juce::Colour::fromRGB (22, 30, 42));
        repaint();
    };
    snapAllBtn.onClick = [this]
    {
        const int r = (int) audioProcessor.apvts.getRawParameterValue ("root")->load();
        const int s = (int) audioProcessor.apvts.getRawParameterValue ("scale")->load();
        auto notes = audioProcessor.getManualNotes();
        for (auto& n : notes) n.midiNote = AfinadorLittleAudioProcessor::snapMidiToScale (n.midiNote, r, s);
        audioProcessor.setManualNotes (notes);
        repaint();
    };

    addAndMakeVisible (detectScaleBtn);
    addAndMakeVisible (cutModeBtn);
    addAndMakeVisible (snapAllBtn);

    auto setupKnob = [this] (juce::Slider& sl, juce::Label& lbl, const juce::String& text)
    {
        sl.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        sl.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 58, 16);
        sl.setColour (juce::Slider::textBoxTextColourId, juce::Colour::fromRGB (203, 213, 225));
        sl.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        sl.setLookAndFeel (&knobLAF);
        addAndMakeVisible (sl);

        lbl.setText (text, juce::dontSendNotification);
        lbl.setJustificationType (juce::Justification::centred);
        lbl.setFont (juce::FontOptions (11.5f, juce::Font::bold));
        lbl.setColour (juce::Label::textColourId, juce::Colour::fromRGB (148, 163, 184));
        addAndMakeVisible (lbl);
    };

    setupKnob (centerSlider,    centerLbl,    "CENTER");
    setupKnob (speedSlider,     speedLbl,     "SPEED");
    setupKnob (variationSlider, variationLbl, "VARIATION");
    setupKnob (vibratoSlider,   vibratoLbl,   "VIBRATO");
    setupKnob (vibRateSlider,   vibRateLbl,   "VIB RATE");
    setupKnob (mixSlider,       mixLbl,       "MIX");

    centerAtt    = std::make_unique<SliderAtt> (p.apvts, "center", centerSlider);
    speedAtt     = std::make_unique<SliderAtt> (p.apvts, "speed", speedSlider);
    variationAtt = std::make_unique<SliderAtt> (p.apvts, "variation", variationSlider);
    vibratoAtt   = std::make_unique<SliderAtt> (p.apvts, "vibrato", vibratoSlider);
    vibRateAtt   = std::make_unique<SliderAtt> (p.apvts, "vibRate", vibRateSlider);
    mixAtt       = std::make_unique<SliderAtt> (p.apvts, "mix", mixSlider);

    startTimerHz (30);
}

AfinadorLittleAudioProcessorEditor::~AfinadorLittleAudioProcessorEditor()
{
    for (auto* sl : { &centerSlider, &speedSlider, &variationSlider, &vibratoSlider, &vibRateSlider, &mixSlider })
        sl->setLookAndFeel (nullptr);
}

juce::Rectangle<int> AfinadorLittleAudioProcessorEditor::getPianoArea() const
{
    return { 16, 66, 66, getHeight() - 186 };
}

juce::Rectangle<int> AfinadorLittleAudioProcessorEditor::getGridArea() const
{
    return { 82, 66, getWidth() - 98, getHeight() - 186 };
}

int AfinadorLittleAudioProcessorEditor::yToMidi (float y) const
{
    const auto g = getGridArea();
    const float norm = 1.0f - (y - (float) g.getY()) / (float) g.getHeight();
    return juce::jlimit (kMinMidi, kMaxMidi, kMinMidi + juce::roundToInt (norm * (float) (kMaxMidi - kMinMidi)));
}

float AfinadorLittleAudioProcessorEditor::midiToY (float midi) const
{
    const auto g = getGridArea();
    const float norm = (midi - (float) kMinMidi) / (float) (kMaxMidi - kMinMidi);
    return (float) g.getBottom() - norm * (float) g.getHeight();
}

void AfinadorLittleAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour::fromRGB (9, 13, 20));

    // Cabecera metalica futurista
    g.setColour (juce::Colour::fromRGB (14, 19, 29));
    g.fillRect (0, 0, getWidth(), 54);
    g.setColour (juce::Colour::fromRGB (34, 46, 64));
    g.drawHorizontalLine (54, 0.0f, (float) getWidth());

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
    g.drawText ("Afinador Little", 18, 12, 210, 28, juce::Justification::centredLeft);

    const int rootNote   = (int) audioProcessor.apvts.getRawParameterValue ("root")->load();
    const int scaleIndex = (int) audioProcessor.apvts.getRawParameterValue ("scale")->load();
    const int colorMode  = (int) audioProcessor.apvts.getRawParameterValue ("gridColor")->load();
    const float vibAmt   = audioProcessor.apvts.getRawParameterValue ("vibrato")->load();
    const float vibRate  = audioProcessor.apvts.getRawParameterValue ("vibRate")->load();

    const juce::Colour activeLaneCol = (colorMode == 0)
        ? juce::Colour::fromRGB (56, 189, 248).withAlpha (0.16f)
        : juce::Colours::white.withAlpha (0.14f);
    const juce::Colour activeKeyCol = (colorMode == 0)
        ? juce::Colour::fromRGB (56, 189, 248)
        : juce::Colour::fromRGB (241, 245, 249);

    const auto piano = getPianoArea();
    const auto grid  = getGridArea();
    const int numRows = kMaxMidi - kMinMidi + 1;
    const float rowH = (float) grid.getHeight() / (float) numRows;
    static const char* nNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

    // 1. Grilla y piano coloreados segun la escala activa
    for (int m = kMinMidi; m <= kMaxMidi; ++m)
    {
        const float y = (float) grid.getBottom() - (float) (m - kMinMidi + 1) * rowH;
        const bool inScale = AfinadorLittleAudioProcessor::isMidiNoteInScale (m, rootNote, scaleIndex);
        const int pc = ((m % 12) + 12) % 12;
        const bool isBlack = (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10);

        // Fila en la grilla
        g.setColour (inScale ? activeLaneCol : juce::Colour::fromRGB (11, 16, 24));
        g.fillRect ((float) grid.getX(), y, (float) grid.getWidth(), rowH);
        g.setColour (juce::Colour::fromRGB (28, 38, 52));
        g.drawHorizontalLine ((int) y, (float) grid.getX(), (float) grid.getRight());

        // Tecla del piano a la izquierda
        g.setColour (inScale ? activeKeyCol : (isBlack ? juce::Colour::fromRGB (22, 28, 38) : juce::Colour::fromRGB (52, 62, 78)));
        g.fillRect ((float) piano.getX(), y + 0.5f, (float) piano.getWidth() - 2.0f, rowH - 1.0f);

        g.setColour (inScale ? juce::Colour::fromRGB (8, 12, 18) : juce::Colour::fromRGB (203, 213, 225));
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        const juce::String keyLabel = juce::String (nNames[pc]) + juce::String ((m / 12) - 1);
        g.drawText (keyLabel, piano.getX() + 6, (int) y, piano.getWidth() - 10, (int) rowH, juce::Justification::centredLeft);
    }

    // Divisiones verticales de compas
    for (int col = 1; col < 16; ++col)
    {
        const float vx = (float) grid.getX() + (float) grid.getWidth() * ((float) col / 16.0f);
        g.setColour (col % 4 == 0 ? juce::Colour::fromRGB (56, 74, 98) : juce::Colour::fromRGB (24, 34, 48));
        g.drawVerticalLine ((int) vx, (float) grid.getY(), (float) grid.getBottom());
    }

    // 2. Bloques de vocal manuales estilo NewTone + curva de vibrato
    const auto notes = audioProcessor.getManualNotes();
    for (const auto& note : notes)
    {
        const float x1 = (float) grid.getX() + note.startNorm * (float) grid.getWidth();
        const float x2 = (float) grid.getX() + note.endNorm   * (float) grid.getWidth();
        const float yc = midiToY (note.midiNote);
        const juce::Rectangle<float> r (x1, yc - rowH * 0.45f, std::max (8.0f, x2 - x1), rowH * 0.90f);

        g.setColour (juce::Colour::fromRGB (14, 165, 233).withAlpha (0.80f));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (juce::Colour::fromRGB (186, 230, 253));
        g.drawRoundedRectangle (r, 4.0f, 1.2f);

        // Curva continua de pitch con vibrato
        juce::Path curve;
        const int steps = std::max (12, (int) (r.getWidth() / 4.0f));
        for (int s = 0; s <= steps; ++s)
        {
            const float t = (float) s / (float) steps;
            const float px = r.getX() + t * r.getWidth();
            const float vibOff = std::sin (t * vibRate * 3.1f) * (vibAmt / 100.0f) * rowH * 0.85f;
            const float py = yc + vibOff;
            if (s == 0) curve.startNewSubPath (px, py);
            else curve.lineTo (px, py);
        }
        g.setColour (juce::Colour::fromRGB (253, 224, 71));
        g.strokePath (curve, juce::PathStrokeType (1.8f));
    }

    // Playhead en vivo
    const float phX = (float) grid.getX() + audioProcessor.lastPlayNorm.load() * (float) grid.getWidth();
    g.setColour (juce::Colour::fromRGB (56, 189, 248).withAlpha (0.8f));
    g.drawVerticalLine ((int) phX, (float) grid.getY(), (float) grid.getBottom());

    // Borde de la grilla
    g.setColour (juce::Colour::fromRGB (46, 62, 82));
    g.drawRect (piano.getUnion (grid), 1);

    // Panel inferior de perillas estilo Clipper futurista
    const juce::Rectangle<int> bottomBar (0, getHeight() - 108, getWidth(), 108);
    g.setColour (juce::Colour::fromRGB (13, 18, 28));
    g.fillRect (bottomBar);
    g.setColour (juce::Colour::fromRGB (34, 46, 64));
    g.drawHorizontalLine (bottomBar.getY(), 0.0f, (float) getWidth());
}

void AfinadorLittleAudioProcessorEditor::resized()
{
    int tx = 200;
    rootBox.setBounds (tx, 14, 64, 26);         tx += 72;
    scaleBox.setBounds (tx, 14, 138, 26);       tx += 146;
    colorBox.setBounds (tx, 14, 80, 26);        tx += 90;
    detectScaleBtn.setBounds (tx, 14, 128, 26); tx += 136;
    cutModeBtn.setBounds (tx, 14, 122, 26);     tx += 130;
    snapAllBtn.setBounds (tx, 14, 126, 26);

    const int knobY = getHeight() - 96;
    const int knobW = 86;
    const int spacing = (getWidth() - 60) / 6;
    auto place = [&] (int idx, juce::Slider& s, juce::Label& l)
    {
        const int kx = 30 + idx * spacing + (spacing - knobW) / 2;
        l.setBounds (kx, knobY, knobW, 14);
        s.setBounds (kx, knobY + 14, knobW, 74);
    };

    place (0, centerSlider,    centerLbl);
    place (1, speedSlider,     speedLbl);
    place (2, variationSlider, variationLbl);
    place (3, vibratoSlider,   vibratoLbl);
    place (4, vibRateSlider,   vibRateLbl);
    place (5, mixSlider,       mixLbl);
}

void AfinadorLittleAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    const auto grid = getGridArea();
    if (!grid.contains (e.getPosition())) return;

    const float normX = ((float) e.x - (float) grid.getX()) / (float) grid.getWidth();
    auto notes = audioProcessor.getManualNotes();
    const int numRows = kMaxMidi - kMinMidi + 1;
    const float rowH = (float) grid.getHeight() / (float) numRows;

    for (int i = 0; i < (int) notes.size(); ++i)
    {
        const auto& n = notes[(size_t) i];
        const float yc = midiToY (n.midiNote);
        if (normX >= n.startNorm && normX <= n.endNorm && std::abs ((float) e.y - yc) <= rowH * 0.7f)
        {
            if (cutModeActive)
            {
                audioProcessor.sliceNoteAt (i, normX);
                repaint();
                return;
            }
            draggingNoteIdx = i;
            dragStartMidi = n.midiNote;
            dragStartY = (float) e.y;
            return;
        }
    }
}

void AfinadorLittleAudioProcessorEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (draggingNoteIdx < 0) return;
    auto notes = audioProcessor.getManualNotes();
    if (draggingNoteIdx >= (int) notes.size()) return;

    const auto grid = getGridArea();
    const float rowH = (float) grid.getHeight() / (float) (kMaxMidi - kMinMidi + 1);
    const float deltaRows = (dragStartY - (float) e.y) / rowH;
    const int rootNote   = (int) audioProcessor.apvts.getRawParameterValue ("root")->load();
    const int scaleIndex = (int) audioProcessor.apvts.getRawParameterValue ("scale")->load();

    const float rawMidi = juce::jlimit ((float) kMinMidi, (float) kMaxMidi, dragStartMidi + deltaRows);
    notes[(size_t) draggingNoteIdx].midiNote = AfinadorLittleAudioProcessor::snapMidiToScale (rawMidi, rootNote, scaleIndex);
    audioProcessor.setManualNotes (notes);
    repaint();
}

void AfinadorLittleAudioProcessorEditor::mouseUp (const juce::MouseEvent&)
{
    draggingNoteIdx = -1;
}

void AfinadorLittleAudioProcessorEditor::timerCallback()
{
    repaint();
}
