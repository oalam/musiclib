#include "ui/WaveformView.h"

#include <cmath>

namespace mrsoundz
{

namespace
{
    const juce::Colour waveColour (0xff6fb3ff);
}

void WaveformView::setSample (SampleData::Ptr newSample)
{
    if (sample == newSample)
        return;

    sample = std::move (newSample);
    playhead = -1.0;
    peakScale = 1.0f;
    if (sample != nullptr)
    {
        const float magnitude = sample->buffer.getMagnitude (0, sample->buffer.getNumSamples());
        if (magnitude > 0.0f)
            peakScale = 1.0f / magnitude;   // affichage normalise : un sample faible reste lisible
    }

    viewStart = 0.0;
    viewSpan = sample != nullptr ? sample->lengthSeconds() : 0.0;
    rebuildPeaks();
    repaint();
}

void WaveformView::setPlayhead (double seconds)
{
    if (juce::approximatelyEqual (seconds, playhead))
        return;

    playhead = seconds;
    repaint();
}

void WaveformView::setLoopRegion (double startSeconds, double lengthSeconds)
{
    if (juce::approximatelyEqual (startSeconds, loopStart) && juce::approximatelyEqual (lengthSeconds, loopLength))
        return;

    loopStart = startSeconds;
    loopLength = lengthSeconds;
    repaint();
}

double WaveformView::tickStepMs (double visibleSeconds, int widthPixels)
{
    if (visibleSeconds <= 0.0 || widthPixels <= 0)
        return 0.0;

    const double minimumMs = visibleSeconds * 1000.0 * 70.0 / widthPixels;
    const double decade = std::pow (10.0, std::floor (std::log10 (minimumMs)));
    for (const double factor : { 1.0, 2.0, 5.0 })
        if (decade * factor >= minimumMs)
            return decade * factor;
    return decade * 10.0;
}

double WaveformView::timeAt (int x) const
{
    const int width = juce::jmax (1, getWidth());
    return viewStart + viewSpan * juce::jlimit (0.0, 1.0, (double) x / width);
}

float WaveformView::xAt (double seconds) const
{
    return viewSpan > 0.0 ? (float) ((seconds - viewStart) / viewSpan * getWidth()) : 0.0f;
}

void WaveformView::setView (double start, double span)
{
    if (sample == nullptr)
        return;

    const double length = sample->lengthSeconds();
    const double minimum = juce::jmin (length, 32.0 / sample->sampleRate);   // 32 echantillons au plus pres
    viewSpan = juce::jlimit (minimum, length, span);
    viewStart = juce::jlimit (0.0, length - viewSpan, start);
    rebuildPeaks();
    repaint();
}

void WaveformView::zoomAround (int x, double factor)
{
    const double anchor = timeAt (x);
    const double ratio = juce::jlimit (0.0, 1.0, (double) x / juce::jmax (1, getWidth()));
    const double span = viewSpan * factor;
    setView (anchor - ratio * span, span);
}

void WaveformView::resized()
{
    rebuildPeaks();
}

void WaveformView::rebuildPeaks()
{
    peaks.clear();
    const int columns = getWidth();
    if (sample == nullptr || columns <= 0 || viewSpan <= 0.0)
        return;

    const auto& buffer = sample->buffer;
    const int frames = buffer.getNumSamples();
    const double first = viewStart * sample->sampleRate;
    const double perColumn = viewSpan * sample->sampleRate / columns;
    if (perColumn <= 2.0)
        return;   // zoom fort : la courbe est tracee directement depuis le buffer

    const int lanes = juce::jmin (2, buffer.getNumChannels());
    peaks.resize ((size_t) lanes);
    for (int lane = 0; lane < lanes; ++lane)
    {
        auto& column = peaks[(size_t) lane];
        column.reserve ((size_t) columns);
        for (int x = 0; x < columns; ++x)
        {
            const int start = juce::jlimit (0, frames - 1, (int) (first + x * perColumn));
            const int end = juce::jlimit (start + 1, frames, (int) (first + (x + 1) * perColumn) + 1);
            column.push_back (buffer.findMinMax (lane, start, end - start));
        }
    }
}

void WaveformView::paintRuler (juce::Graphics& g) const
{
    const auto ruler = getLocalBounds().removeFromTop (rulerHeight);
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillRect (ruler);

    const double step = tickStepMs (viewSpan, getWidth());
    if (step <= 0.0)
        return;

    g.setFont (juce::FontOptions (11.0f));
    const double firstMs = std::ceil (viewStart * 1000.0 / step) * step;
    for (double ms = firstMs; ms <= (viewStart + viewSpan) * 1000.0; ms += step)
    {
        const float x = xAt (ms / 1000.0);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawVerticalLine ((int) x, (float) rulerHeight, (float) getHeight());
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.drawVerticalLine ((int) x, (float) rulerHeight - 5.0f, (float) rulerHeight);
        g.drawText (juce::String (ms, step < 1.0 ? 2 : 0) + " ms", (int) x + 3, 0, 90, rulerHeight - 2,
                    juce::Justification::centredLeft);
    }
}

void WaveformView::paintLane (juce::Graphics& g, juce::Rectangle<float> lane, int channel) const
{
    const float mid = lane.getCentreY();
    const float half = lane.getHeight() * 0.46f * peakScale;

    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawHorizontalLine ((int) mid, lane.getX(), lane.getRight());

    juce::Path path;
    if ((size_t) channel < peaks.size())
    {
        // Enveloppe : le haut de gauche a droite, puis le bas en revenant.
        const auto& column = peaks[(size_t) channel];
        for (size_t x = 0; x < column.size(); ++x)
        {
            const float y = mid - column[x].getEnd() * half - 0.5f;
            if (x == 0) path.startNewSubPath (0.0f, y); else path.lineTo ((float) x, y);
        }
        for (size_t x = column.size(); x-- > 0;)
            path.lineTo ((float) x, mid - column[x].getStart() * half + 0.5f);
        path.closeSubPath();

        g.setColour (waveColour.withAlpha (0.85f));
        g.fillPath (path);
        return;
    }

    // Zoom fort : la courbe du signal, echantillon par echantillon.
    const auto& buffer = sample->buffer;
    const float* data = buffer.getReadPointer (channel);
    const double rate = sample->sampleRate;
    const int first = juce::jmax (0, (int) (viewStart * rate) - 1);
    const int last = juce::jmin (buffer.getNumSamples() - 1, (int) ((viewStart + viewSpan) * rate) + 1);
    const bool showPoints = viewSpan * rate / juce::jmax (1, getWidth()) < 0.2;

    for (int i = first; i <= last; ++i)
    {
        const float x = xAt (i / rate);
        const float y = mid - data[i] * half;
        if (i == first) path.startNewSubPath (x, y); else path.lineTo (x, y);
        if (showPoints)
        {
            g.setColour (waveColour);
            g.fillEllipse (x - 2.0f, y - 2.0f, 4.0f, 4.0f);
        }
    }

    g.setColour (waveColour);
    g.strokePath (path, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void WaveformView::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ListBox::backgroundColourId).darker (0.3f));
    if (sample == nullptr)
        return;

    paintRuler (g);

    const auto area = waveArea().toFloat();
    const int lanes = juce::jmin (2, sample->buffer.getNumChannels());
    {
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (waveArea());
        for (int lane = 0; lane < lanes; ++lane)
            paintLane (g, area.withHeight (area.getHeight() / (float) lanes)
                              .translated (0.0f, area.getHeight() / (float) lanes * (float) lane), lane);
    }

    if (lanes == 2)
    {
        g.setColour (juce::Colours::white.withAlpha (0.2f));
        g.drawHorizontalLine ((int) area.getCentreY(), 0.0f, area.getWidth());
        g.setFont (juce::FontOptions (10.0f));
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.drawText ("L", 4, (int) area.getY() + 2, 12, 12, juce::Justification::centredLeft);
        g.drawText ("R", 4, (int) area.getCentreY() + 2, 12, 12, juce::Justification::centredLeft);
    }

    if (loopLength > 0.0)
    {
        // Hors de la zone rejouee : assombri.
        const float left = juce::jlimit (0.0f, area.getWidth(), xAt (loopStart));
        const float right = juce::jlimit (0.0f, area.getWidth(), xAt (loopStart + loopLength));
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRect (0.0f, area.getY(), left, area.getHeight());
        g.fillRect (right, area.getY(), area.getWidth() - right, area.getHeight());
        g.setColour (juce::Colour (0xff5fc77a));
        g.fillRect (right - 1.0f, area.getY(), 1.5f, area.getHeight());
    }

    if (playhead >= viewStart && playhead <= viewStart + viewSpan)
    {
        g.setColour (juce::Colours::orange);
        g.fillRect (xAt (playhead), area.getY(), 1.5f, area.getHeight());
    }
}

void WaveformView::mouseDown (const juce::MouseEvent& event)
{
    if (sample != nullptr && onSeek != nullptr && event.getNumberOfClicks() == 1)
        onSeek (timeAt (event.x));
}

void WaveformView::mouseDoubleClick (const juce::MouseEvent&)
{
    if (sample != nullptr)
        setView (0.0, sample->lengthSeconds());
}

void WaveformView::mouseWheelMove (const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    if (sample == nullptr)
        return;

    if (std::abs (wheel.deltaX) > std::abs (wheel.deltaY))
        setView (viewStart - wheel.deltaX * viewSpan, viewSpan);
    else if (! juce::approximatelyEqual (wheel.deltaY, 0.0f))
        zoomAround (event.x, std::exp (-3.0 * wheel.deltaY));
}

void WaveformView::mouseMagnify (const juce::MouseEvent& event, float scaleFactor)
{
    if (sample != nullptr && scaleFactor > 0.0f)
        zoomAround (event.x, 1.0 / scaleFactor);
}

} // namespace mrsoundz
