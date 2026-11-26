/*
    VELVET-2 — CompressionCurveDisplay.h
    Static transfer-curve plot for the Advanced panel.
*/
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../DSP/CompressionCurve.h"
#include "Theme.h"

namespace velvet
{
    class CompressionCurveDisplay : public juce::Component
    {
    public:
        void setSettings (const CompressionCurve::Settings& s)
        {
            if (s.peakReduction01 == settings.peakReduction01
                && s.limitMode == settings.limitMode
                && s.kneeDb == settings.kneeDb)
                return;

            settings = s;
            repaint();
        }

        void paint (juce::Graphics& g) override
        {
            auto bounds = getLocalBounds().toFloat();

            g.setColour (theme::black.withAlpha (0.82f));
            g.fillRoundedRectangle (bounds, 4.0f);
            g.setColour (theme::silver.withAlpha (0.3f));
            g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);

            auto plot = bounds.reduced (10.0f, 12.0f);
            if (plot.getWidth() < 20.0f || plot.getHeight() < 20.0f)
                return;

            constexpr float minDb = -60.0f;
            constexpr float maxDb = 0.0f;

            auto xForDb = [&] (float db) { return juce::jmap (db, minDb, maxDb, plot.getX(), plot.getRight()); };
            auto yForDb = [&] (float db) { return juce::jmap (db, minDb, maxDb, plot.getBottom(), plot.getY()); };

            // Grid.
            g.setColour (theme::cream.withAlpha (0.09f));
            for (float db = minDb; db <= maxDb; db += 10.0f)
            {
                g.drawVerticalLine (juce::roundToInt (xForDb (db)), plot.getY(), plot.getBottom());
                g.drawHorizontalLine (juce::roundToInt (yForDb (db)), plot.getX(), plot.getRight());
            }

            // 1:1 reference.
            g.setColour (theme::cream.withAlpha (0.22f));
            g.drawLine (xForDb (minDb), yForDb (minDb), xForDb (maxDb), yForDb (maxDb), 1.0f);

            // Curve.
            juce::Path curve;
            const int steps = juce::jmax (2, juce::roundToInt (plot.getWidth()));
            for (int i = 0; i <= steps; ++i)
            {
                const float db = juce::jmap (static_cast<float> (i) / static_cast<float> (steps),
                                             minDb, maxDb);
                const float out = CompressionCurve::outputLevelDb (db, settings);
                const juce::Point<float> p (xForDb (db), yForDb (out));

                if (i == 0)
                    curve.startNewSubPath (p);
                else
                    curve.lineTo (p);
            }

            g.setColour (theme::amber);
            g.strokePath (curve, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));

            g.setColour (theme::cream.withAlpha (0.55f));
            g.setFont (theme::tracked (8.0f, 0.06f));
            g.drawFittedText (settings.limitMode ? "LIMIT CURVE" : "COMPRESS CURVE",
                              plot.toNearestInt().removeFromBottom (12),
                              juce::Justification::bottomLeft, 1);
            g.drawFittedText ("IN dBFS", plot.toNearestInt().removeFromBottom (12),
                              juce::Justification::bottomRight, 1);
        }

    private:
        CompressionCurve::Settings settings {};
    };
} // namespace velvet
