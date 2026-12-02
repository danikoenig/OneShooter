#pragma once

#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>

// Waveform mit Start/End-Markern, Beat-Raster, Envelope-Overlay und Playhead
class WaveformView : public juce::Component
{
public:
    explicit WaveformView (OneShooterProcessor& p);

    void setPeaks (WaveformPeaks newPeaks);
    void setTimeline (HitTimeline t);
    void refresh();
    void setDragHover (bool b) { dragHover = b; repaint(); }

    void paint (juce::Graphics&) override;
    void resized() override { waveCache = {}; }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMagnify (const juce::MouseEvent&, float scaleFactor) override;

private:
    enum class Drag { none, start, end };

    float startFrac() const;
    float endFrac() const;
    juce::Rectangle<float> waveArea() const;
    float xForFrac (float f) const;
    float fracForX (float x) const;
    Drag hitTestMarker (float x) const;
    void setParam (const char* id, float value);
    void beginGesture();
    void endGesture();
    void zoomAround (float x, double factor);
    void clampView();
    bool isZoomed() const { return viewSpan < 0.999; }
    float snapToZeroCrossing (float frac) const;      // naechster Nulldurchgang (max. 10 ms entfernt)

    OneShooterProcessor& processor;
    WaveformPeaks peaks;
    HitTimeline timeline;
    juce::Path waveCache;
    Drag dragging = Drag::none;
    bool dragHover = false;
    float lastPlayPos = -1.0f, lastStart = -1.0f, lastEnd = -1.0f;
    // Sichtbereich in Bruchteilen des Samples (Zoom mit Option + Mausrad)
    double viewStart = 0.0, viewSpan = 1.0;
    double cacheStart = -1.0, cacheSpan = -1.0;
    juce::String peaksId;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveformView)
};
