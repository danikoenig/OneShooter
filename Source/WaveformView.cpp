#include "WaveformView.h"
#include "Colours.h"
#include "NoteValues.h"
#include <cmath>

using namespace ShooterColours;

WaveformView::WaveformView (OneShooterProcessor& p) : processor (p)
{
    setPeaks (processor.getPeaks());
}

void WaveformView::setPeaks (WaveformPeaks newPeaks)
{
    // Neues Sample: Zoom zuruecksetzen
    const auto id = newPeaks.name + ":" + juce::String (newPeaks.numSourceSamples);
    if (id != peaksId)
    {
        peaksId = id;
        viewStart = 0.0;
        viewSpan = 1.0;
    }
    peaks = std::move (newPeaks);
    waveCache = {};
    repaint();
}

void WaveformView::setTimeline (HitTimeline t)
{
    timeline = std::move (t);
    repaint();
}

float WaveformView::startFrac() const
{
    return processor.apvts.getRawParameterValue (ParamIDs::start)->load();
}

float WaveformView::endFrac() const
{
    const float s = startFrac();
    const float l = processor.apvts.getRawParameterValue (ParamIDs::length)->load();
    return s + (1.0f - s) * l;
}

juce::Rectangle<float> WaveformView::waveArea() const
{
    return getLocalBounds().toFloat().reduced (10.0f, 0.0f).withTrimmedTop (26.0f).withTrimmedBottom (8.0f);
}

float WaveformView::xForFrac (float f) const
{
    auto a = waveArea();
    return a.getX() + a.getWidth() * (float) ((juce::jlimit (0.0f, 1.0f, f) - viewStart) / viewSpan);
}

float WaveformView::fracForX (float x) const
{
    auto a = waveArea();
    return juce::jlimit (0.0f, 1.0f, (float) (viewStart + (double) (x - a.getX()) / juce::jmax (1.0f, a.getWidth()) * viewSpan));
}

void WaveformView::clampView()
{
    const double minSpan = peaks.numSourceSamples > 0 ? juce::jmin (1.0, 48.0 / (double) peaks.numSourceSamples) : 1.0;
    viewSpan = juce::jlimit (minSpan, 1.0, viewSpan);
    viewStart = juce::jlimit (0.0, 1.0 - viewSpan, viewStart);
}

void WaveformView::zoomAround (float x, double factor)
{
    auto a = waveArea();
    const double rel = juce::jlimit (0.0, 1.0, (double) (x - a.getX()) / juce::jmax (1.0f, a.getWidth()));
    const double anchor = viewStart + rel * viewSpan;
    viewSpan *= factor;
    clampView();
    viewStart = anchor - rel * viewSpan;
    clampView();
    repaint();
}

void WaveformView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& d)
{
    if (peaks.isEmpty())
        return;
    if (e.mods.isAltDown())
    {
        // Option + Mausrad: zoomen um die Mausposition (macOS liefert Shift-Scroll teils als deltaX)
        const float dy = std::abs (d.deltaY) >= std::abs (d.deltaX) ? d.deltaY : d.deltaX;
        zoomAround ((float) e.x, std::exp (-(double) dy * 2.2));
        return;
    }
    if (isZoomed() && (e.mods.isShiftDown() || std::abs (d.deltaX) > std::abs (d.deltaY)))
    {
        // Gezoomt: seitlich scrollen
        const float dx = std::abs (d.deltaX) > std::abs (d.deltaY) ? d.deltaX : d.deltaY;
        viewStart -= (double) dx * viewSpan * 0.6;
        clampView();
        repaint();
        return;
    }
    Component::mouseWheelMove (e, d);
}

void WaveformView::mouseMagnify (const juce::MouseEvent& e, float scaleFactor)
{
    if (! peaks.isEmpty() && scaleFactor > 0.0f)
        zoomAround ((float) e.x, 1.0 / (double) scaleFactor);
}

float WaveformView::snapToZeroCrossing (float frac) const
{
    if (peaks.mono == nullptr || peaks.mono->empty())
        return frac;
    const auto& m = *peaks.mono;
    const int n = (int) m.size();
    const int pos = juce::jlimit (0, n - 1, (int) std::llround ((double) frac * n));
    const int range = juce::jmax (8, (int) (peaks.sampleRate * 0.010));

    auto crossingAt = [&] (int i) -> int    // Index des Samples naeher an Null, oder -1
    {
        if (i <= 0 || i >= n) return -1;
        const float p = m[(size_t) i - 1], c = m[(size_t) i];
        if (c == 0.0f) return i;
        if ((p < 0.0f) == (c < 0.0f)) return -1;
        return std::abs (p) < std::abs (c) ? i - 1 : i;
    };
    if (pos == 0) return 0.0f;
    for (int d = 0; d <= range; ++d)
    {
        if (int k = crossingAt (pos - d); k >= 0) return (float) ((double) k / n);
        if (int k = crossingAt (pos + d + 1); k >= 0) return (float) ((double) k / n);
    }
    return frac;
}

WaveformView::Drag WaveformView::hitTestMarker (float x) const
{
    if (peaks.isEmpty())
        return Drag::none;
    const float ds = std::abs (x - xForFrac (startFrac()));
    const float de = std::abs (x - xForFrac (endFrac()));
    constexpr float tol = 9.0f;
    if (ds <= tol && ds <= de) return Drag::start;
    if (de <= tol)             return Drag::end;
    return Drag::none;
}

void WaveformView::setParam (const char* id, float value)
{
    if (auto* prm = processor.apvts.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (value));
}

void WaveformView::refresh()
{
    const float pp = processor.getPlayPosition();
    const float s = startFrac(), e = endFrac();
    if (pp != lastPlayPos || s != lastStart || e != lastEnd)
    {
        lastPlayPos = pp; lastStart = s; lastEnd = e;
        repaint();
    }
}

void WaveformView::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Hintergrund
    g.setColour (inset);
    g.fillRoundedRectangle (bounds, 8.0f);
    g.setColour (dragHover ? accent : cardBorder);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 8.0f, dragHover ? 2.0f : 1.0f);

    if (peaks.isEmpty())
    {
        g.setColour (textDim);
        g.setFont (juce::FontOptions (16.0f));
        g.drawFittedText ("Drop a sample here", getLocalBounds().translated (0, -10), juce::Justification::centred, 1);
        g.setFont (juce::FontOptions (12.0f));
        g.drawFittedText ("WAV  AIFF  FLAC  MP3   or a folder for the library", getLocalBounds().translated (0, 14), juce::Justification::centred, 1);
        return;
    }

    auto a = waveArea();
    const float mid = a.getCentreY();
    const float xs = xForFrac (startFrac());
    const float xe = xForFrac (endFrac());

    // Alles ausserhalb des Sichtbereichs abschneiden (beim Zoomen)
    juce::Graphics::ScopedSaveState viewClip (g);
    g.reduceClipRegion (juce::Rectangle<float> (a.getX() - 1.0f, 0.0f, a.getWidth() + 2.0f, bounds.getHeight()).toNearestInt());

    // ---- Raster in Notenwerten ab Start (inkl. Pitch-Envelope)
    const double bpm = juce::jmax (20.0, processor.getHostBpm());
    const double sixteenthSec = 60.0 / bpm / 4.0;
    const int num = processor.getTimeSigNumerator();
    const int den = processor.getTimeSigDenominator();
    const int perBar = juce::jmax (1, (int) std::round (num * 16.0 / den));

    if (! timeline.sourcePos.empty())
    {
        // Positionen aller 16tel bestimmen
        std::vector<float> xs16;
        for (int k = 1; ; ++k)
        {
            const double idx = k * sixteenthSec / timeline.dt;
            if (idx >= (double) timeline.sourcePos.size() - 1)
                break;
            const float sp = (float) timeline.sourcePos[(size_t) idx];
            xs16.push_back (sp > 1.0f ? 1.0e6f : xForFrac (sp));
        }
        while (! xs16.empty() && xs16.back() > 1.0e5f)
            xs16.pop_back();

        // Beschriftungs-Abstand: so fein wie Platz ist
        const float avg = xs16.size() >= 2 ? (xs16.back() - xForFrac (startFrac())) / (float) xs16.size() : 100.0f;
        int step = 1;
        while (step < perBar * 4 && avg * (float) step < 34.0f)
            step *= 2;

        // Lineal oben
        auto ruler = juce::Rectangle<float> (a.getX(), 0.0f, a.getWidth(), a.getY() - 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.03f));
        g.fillRect (ruler.withTrimmedLeft (xs - a.getX()));

        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        float lastLabelRight = -1000.0f, lastLineX = -100.0f;
        for (int k = 1; k <= (int) xs16.size(); ++k)
        {
            const float x = xs16[(size_t) k - 1];
            const bool isBar = k % perBar == 0;
            const bool isQuarter = k % 4 == 0;
            const bool isEighth = k % 2 == 0;

            if (x - lastLineX < 2.5f && ! isQuarter)
                continue;
            lastLineX = x;

            const float alpha = isBar ? 0.42f : isQuarter ? 0.22f : isEighth ? 0.12f : 0.06f;
            g.setColour (juce::Colours::white.withAlpha (alpha));
            g.drawVerticalLine ((int) x, a.getY() - (isQuarter ? 8.0f : 4.0f), a.getBottom());

            if (k % step == 0)
            {
                const auto lbl = NoteValues::sixteenthsLabel (k, perBar);
                const float tw = (float) juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), lbl);
                const float lx = x - tw * 0.5f;
                if (lx > lastLabelRight + 6.0f && lx + tw < (float) getWidth() - 4.0f)
                {
                    g.setColour (isBar ? accent2 : isQuarter ? text : textDim);
                    g.drawText (lbl, juce::Rectangle<float> (lx, 3.0f, tw + 2.0f, 14.0f), juce::Justification::centred);
                    lastLabelRight = lx + tw;
                }
            }
        }
    }

    // ---- Waveform (gefuellt, gespiegelt)
    const int bins = (int) peaks.mins.size();
    float maxAbs = 0.001f;
    for (int i = 0; i < bins; ++i)
        maxAbs = juce::jmax (maxAbs, std::abs (peaks.mins[(size_t) i]), std::abs (peaks.maxs[(size_t) i]));
    // Gezoomt: Hoehe an den sichtbaren Ausschnitt anpassen (mind. 1/20 des Maximums, damit Rauschen nicht riesig wird)
    if (isZoomed() && peaks.mono != nullptr && ! peaks.mono->empty())
    {
        const auto& m = *peaks.mono;
        const int n = (int) m.size();
        const int i0 = juce::jlimit (0, n - 1, (int) (viewStart * n));
        const int i1 = juce::jlimit (i0 + 1, n, (int) ((viewStart + viewSpan) * n) + 1);
        float vis = 0.0f;
        for (int i = i0; i < i1; ++i)
            vis = juce::jmax (vis, std::abs (m[(size_t) i]));
        maxAbs = juce::jmax (maxAbs * 0.05f, vis * 1.1f);
    }
    const float scale = (a.getHeight() * 0.5f - 4.0f) / maxAbs;

    if (cacheStart != viewStart || cacheSpan != viewSpan)
    {
        waveCache = {};
        cacheStart = viewStart;
        cacheSpan = viewSpan;
    }
    if (waveCache.isEmpty())
    {
        juce::Path top;
        const int w = (int) a.getWidth();
        const bool raw = isZoomed() && peaks.mono != nullptr && ! peaks.mono->empty();
        const int n = raw ? (int) peaks.mono->size() : 0;
        const double s0 = viewStart * n, perPx = viewSpan * n / juce::jmax (1, w);

        if (raw && perPx < 1.5)
        {
            // Sehr nah: einzelne Samples als Linie (dicker Strich), damit man Nulldurchgaenge sieht
            const auto& m = *peaks.mono;
            const int i0 = juce::jmax (0, (int) std::floor (s0) - 1);
            const int i1 = juce::jmin (n - 1, (int) std::ceil (s0 + viewSpan * n) + 1);
            juce::Path line;
            for (int i = i0; i <= i1; ++i)
            {
                const float x = a.getX() + (float) (((double) i - s0) / perPx);
                const float y = mid - m[(size_t) i] * scale;
                if (i == i0) line.startNewSubPath (x, y); else line.lineTo (x, y);
            }
            juce::PathStrokeType (2.0f).createStrokedPath (top, line);
        }
        else
        {
            top.startNewSubPath (a.getX(), mid);
            std::vector<float> mins ((size_t) w);
            for (int px = 0; px < w; ++px)
            {
                float mn = 0.0f, mx = 0.0f;
                if (raw)
                {
                    const auto& m = *peaks.mono;
                    const int a0 = juce::jlimit (0, n - 1, (int) (s0 + px * perPx));
                    const int a1 = juce::jlimit (a0 + 1, n, (int) (s0 + (px + 1) * perPx) + 1);
                    for (int i = a0; i < a1; ++i) { mn = juce::jmin (mn, m[(size_t) i]); mx = juce::jmax (mx, m[(size_t) i]); }
                }
                else
                {
                    const int b0 = px * bins / w;
                    const int b1 = juce::jmax (b0 + 1, (px + 1) * bins / w);
                    for (int b = b0; b < juce::jmin (b1, bins); ++b)
                    {
                        mn = juce::jmin (mn, peaks.mins[(size_t) b]);
                        mx = juce::jmax (mx, peaks.maxs[(size_t) b]);
                    }
                }
                top.lineTo (a.getX() + (float) px, mid - mx * scale);
                mins[(size_t) px] = mn;
            }
            for (int px = w - 1; px >= 0; --px)
                top.lineTo (a.getX() + (float) px, mid - mins[(size_t) px] * scale);
            top.closeSubPath();
        }
        waveCache = top;
    }

    // Aktiver Bereich: Verlauf
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (juce::Rectangle<float> (xs, a.getY(), xe - xs, a.getHeight()).toNearestInt());
        juce::ColourGradient grad (accent2, 0.0f, a.getY(), accent, 0.0f, mid, false);
        grad.addColour (1.0, accent2);
        grad.point2 = { 0.0f, a.getBottom() };
        grad.clearColours();
        grad.addColour (0.0, accent2);
        grad.addColour (0.5, accent);
        grad.addColour (1.0, accent2);
        g.setGradientFill (grad);
        g.fillPath (waveCache);
    }
    // Inaktiver Bereich
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.excludeClipRegion (juce::Rectangle<float> (xs, a.getY() - 30.0f, xe - xs, a.getHeight() + 60.0f).toNearestInt());
        g.setColour (waveDim);
        g.fillPath (waveCache);
    }

    // Mittellinie
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawHorizontalLine ((int) mid, a.getX(), a.getRight());

    // ---- Amp-Envelope-Overlay
    if (! timeline.ampEnv.empty())
    {
        juce::Path envPath;
        const size_t steps = juce::jmin (timeline.ampEnv.size(),
                                         (size_t) (timeline.sampleSeconds / timeline.dt) + 1);
        const float top = a.getY() + 2.0f, bot = a.getBottom() - 2.0f;
        for (size_t i = 0; i < steps; i += 2)
        {
            const float x = xForFrac ((float) timeline.sourcePos[i]);
            const float y = bot - (bot - top) * timeline.ampEnv[i];
            if (i == 0) envPath.startNewSubPath (x, bot);
            envPath.lineTo (x, y);
        }
        if (! envPath.isEmpty())
        {
            g.setColour (env.withAlpha (0.9f));
            g.strokePath (envPath, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved));
        }
    }

    // ---- Marker
    auto drawMarker = [&] (float x, bool isStart)
    {
        g.setColour (text);
        g.fillRect (x - 1.0f, a.getY() - 6.0f, 2.0f, a.getHeight() + 6.0f);
        juce::Path flag;
        const float fy = a.getBottom() - 16.0f;
        if (isStart) flag.addRoundedRectangle (x, fy, 12.0f, 16.0f, 3.0f, 3.0f, false, true, false, true);
        else         flag.addRoundedRectangle (x - 12.0f, fy, 12.0f, 16.0f, 3.0f, 3.0f, true, false, true, false);
        g.fillPath (flag);
        g.setColour (inset);
        g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
        g.drawText (isStart ? "S" : "E", juce::Rectangle<float> (isStart ? x : x - 12.0f, fy, 12.0f, 16.0f),
                    juce::Justification::centred);
    };
    drawMarker (xs, true);
    drawMarker (xe, false);

    // ---- Zoom-Anzeige
    if (isZoomed())
    {
        const double ms = viewSpan * peaks.numSourceSamples / juce::jmax (1.0, peaks.sampleRate) * 1000.0;
        const auto lbl = juce::String ("ZOOM  ") + (ms < 10.0 ? juce::String (ms, 2) : juce::String ((int) std::round (ms)))
                       + " ms  " + juce::String::fromUTF8 ("\xc2\xb7") + "  Option + double-click = fit";
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        auto box = juce::Rectangle<float> (a.getRight() - 250.0f, a.getY() + 6.0f, 244.0f, 18.0f);
        g.setColour (inset.withAlpha (0.85f));
        g.fillRoundedRectangle (box, 5.0f);
        g.setColour (accent2);
        g.drawText (lbl, box, juce::Justification::centred);
        // Uebersichtsbalken unten
        auto ov = juce::Rectangle<float> (a.getX(), a.getBottom() + 2.0f, a.getWidth(), 3.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.fillRect (ov);
        g.setColour (accent.withAlpha (0.8f));
        g.fillRect (ov.getX() + ov.getWidth() * (float) viewStart, ov.getY(), juce::jmax (3.0f, ov.getWidth() * (float) viewSpan), ov.getHeight());
    }

    // ---- Playhead
    const float pp = processor.getPlayPosition();
    if (pp >= 0.0f)
    {
        const float x = xForFrac (pp);
        g.setColour (juce::Colours::white.withAlpha (0.15f));
        g.fillRect (x - 3.0f, a.getY(), 6.0f, a.getHeight());
        g.setColour (juce::Colours::white);
        g.fillRect (x - 0.75f, a.getY(), 1.5f, a.getHeight());
    }
}

void WaveformView::mouseMove (const juce::MouseEvent& e)
{
    setMouseCursor (hitTestMarker ((float) e.x) != Drag::none ? juce::MouseCursor::LeftRightResizeCursor
                                                               : juce::MouseCursor::NormalCursor);
}

void WaveformView::beginGesture()
{
    if (dragging == Drag::start)
        processor.apvts.getParameter (ParamIDs::start)->beginChangeGesture();
    if (dragging != Drag::none)
        processor.apvts.getParameter (ParamIDs::length)->beginChangeGesture();
}

void WaveformView::endGesture()
{
    if (dragging == Drag::start)
        processor.apvts.getParameter (ParamIDs::start)->endChangeGesture();
    if (dragging != Drag::none)
        processor.apvts.getParameter (ParamIDs::length)->endChangeGesture();
}

void WaveformView::mouseDown (const juce::MouseEvent& e)
{
    if (peaks.isEmpty() || e.mods.isAltDown())   // Option-Klick ist fuer Zoom reserviert
        return;

    dragging = hitTestMarker ((float) e.x);
    if (dragging == Drag::none)
    {
        const float x = (float) e.x;
        dragging = std::abs (x - xForFrac (startFrac())) < std::abs (x - xForFrac (endFrac())) ? Drag::start : Drag::end;
    }
    beginGesture();
    mouseDrag (e);
}

void WaveformView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging == Drag::none)
        return;

    const float f = fracForX ((float) e.x);
    const float end = endFrac();

    if (dragging == Drag::start)
    {
        // Startpunkt rastet auf dem naechsten Nulldurchgang ein (Cmd gedrueckt = frei)
        const float snapped = e.mods.isCommandDown() ? f : snapToZeroCrossing (f);
        const float newStart = juce::jlimit (0.0f, end - 0.0000001f, snapped);
        setParam (ParamIDs::start, newStart);
        setParam (ParamIDs::length, juce::jlimit (0.001f, 1.0f, (end - newStart) / juce::jmax (0.0001f, 1.0f - newStart)));
    }
    else
    {
        const float s = startFrac();
        const float newEnd = juce::jmax (f, s + 0.0000001f);
        setParam (ParamIDs::length, juce::jlimit (0.001f, 1.0f, (newEnd - s) / juce::jmax (0.0001f, 1.0f - s)));
    }
    repaint();
}

void WaveformView::mouseUp (const juce::MouseEvent&)
{
    endGesture();
    dragging = Drag::none;
}

void WaveformView::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isAltDown())
    {
        // Option + Doppelklick: ganzes Sample zeigen
        viewStart = 0.0;
        viewSpan = 1.0;
        repaint();
        return;
    }
    setParam (ParamIDs::start, 0.0f);
    setParam (ParamIDs::length, 1.0f);
    repaint();
}
