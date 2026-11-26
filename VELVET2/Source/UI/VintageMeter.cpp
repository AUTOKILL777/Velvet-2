#include "VintageMeter.h"
#include <iterator>

namespace velvet
{
    namespace
    {
        constexpr float minAngleDegrees = -52.0f;
        constexpr float maxAngleDegrees = 52.0f;
    }

    VintageMeter::VintageMeter()
    {
        setInterceptsMouseClicks (false, false);
    }

    void VintageMeter::setMode (int newMode)
    {
        mode = juce::jlimit (0, 2, newMode);
        repaint();
    }

    float VintageMeter::gainReductionNorm (float grDb) noexcept
    {
        // 0 dB is at the right-hand end of the scale; reduction swings left.
        const float amount = juce::jlimit (0.0f, 20.0f, grDb) / 20.0f;
        return 1.0f - std::pow (amount, 0.55f);
    }

    float VintageMeter::levelNorm (float db) noexcept
    {
        return juce::jlimit (0.0f, 1.0f, (db + 20.0f) / 23.0f);
    }

    float VintageMeter::valueForMode (int modeIndex, float gr, float in, float out) noexcept
    {
        if (modeIndex == 0)
            return gr;

        if (modeIndex == 1)
            return out;

        return in;
    }

    void VintageMeter::update (float grDb, float inputDb, float outputDb, bool compressing)
    {
        active = compressing;

        // Meter ballistics already come from the engine; this second stage is
        // mechanical damping so the needle never twitches between frames.
        displayGr  += (grDb - displayGr) * 0.28f;
        displayIn  += (inputDb - displayIn) * 0.28f;
        displayOut += (outputDb - displayOut) * 0.28f;

        const float targetNorm = mode == 0 ? gainReductionNorm (displayGr)
                                           : levelNorm (valueForMode (mode, displayGr, displayIn, displayOut));
        const float targetAngle = juce::degreesToRadians (juce::jmap (targetNorm, 0.0f, 1.0f,
                                                                      minAngleDegrees, maxAngleDegrees));
        needleAngle += (targetAngle - needleAngle) * 0.35f;

        repaint();
    }

    void VintageMeter::paint (juce::Graphics& g)
    {
        auto bounds = getLocalBounds().toFloat();

        // Metal bezel around the dial.
        theme::drawBrushedMetal (g, bounds, theme::faceplate);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.5f);
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.drawHorizontalLine (1, 8.0f, bounds.getWidth() - 8.0f);

        auto face = bounds.reduced (8.0f);
        if (face.getWidth() < 20.0f || face.getHeight() < 20.0f)
            return;

        // Warm dial face with amber illumination from above.
        juce::ColourGradient faceGradient (theme::cream.brighter (0.14f), face.getX(), face.getY(),
                                           theme::creamDark, face.getX(), face.getBottom(), false);
        g.setGradientFill (faceGradient);
        g.fillRoundedRectangle (face, 4.0f);

        juce::ColourGradient glow (theme::amber.withAlpha (0.22f),
                                   face.getCentreX(), face.getY() + face.getHeight() * 0.18f,
                                   juce::Colours::transparentBlack,
                                   face.getCentreX(), face.getY() + face.getHeight() * 0.85f,
                                   true);
        g.setGradientFill (glow);
        g.fillRoundedRectangle (face, 4.0f);

        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.drawRoundedRectangle (face.reduced (0.5f), 4.0f, 1.0f);

        // Pivot and scale geometry.
        const juce::Point<float> pivot (face.getCentreX(),
                                        face.getBottom() - face.getHeight() * 0.13f);
        const float radius = juce::jmin (face.getHeight() * 0.74f, face.getWidth() * 0.40f);

        // Scale arc.
        juce::Path arc;
        arc.addCentredArc (pivot.x, pivot.y, radius, radius, 0.0f,
                           juce::degreesToRadians (minAngleDegrees),
                           juce::degreesToRadians (maxAngleDegrees), true);
        g.setColour (theme::charcoal.withAlpha (0.85f));
        g.strokePath (arc, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));

        // Ticks and numbering.
        struct Mark { float value; const char* text; };
        static const Mark grMarks[]  { { 0, "0" }, { 1, "1" }, { 2, "2" }, { 3, "3" },
                                       { 5, "5" }, { 7, "7" }, { 10, "10" }, { 20, "20" } };
        static const Mark lvlMarks[] { { -20, "-20" }, { -10, "-10" }, { -7, "-7" },
                                       { -5, "-5" }, { -3, "-3" }, { 0, "0" }, { 3, "+3" } };

        auto drawMarks = [&] (const Mark* marks, int count, bool reduction)
        {
            for (int i = 0; i < count; ++i)
            {
                const float norm = reduction ? gainReductionNorm (marks[i].value)
                                             : levelNorm (marks[i].value);
                const float angle = juce::degreesToRadians (juce::jmap (norm, 0.0f, 1.0f,
                                                                        minAngleDegrees, maxAngleDegrees));
                const float dirX = std::sin (angle);
                const float dirY = -std::cos (angle);

                g.setColour (theme::charcoal.withAlpha (0.85f));
                g.drawLine (pivot.x + dirX * radius, pivot.y + dirY * radius,
                            pivot.x + dirX * (radius - 7.0f), pivot.y + dirY * (radius - 7.0f),
                            1.5f);

                const float labelRadius = radius - 18.0f;
                const juce::Rectangle<float> labelArea (pivot.x + dirX * labelRadius - 13.0f,
                                                        pivot.y + dirY * labelRadius - 6.0f,
                                                        26.0f, 12.0f);
                g.setFont (theme::tracked (9.0f, 0.02f, juce::Font::bold));
                g.setColour (theme::charcoal.withAlpha (0.9f));
                g.drawFittedText (marks[i].text, labelArea.toNearestInt(),
                                  juce::Justification::centred, 1);
            }
        };

        if (mode == 0)
            drawMarks (grMarks, static_cast<int> (sizeof (grMarks) / sizeof (grMarks[0])), true);
        else
            drawMarks (lvlMarks, static_cast<int> (sizeof (lvlMarks) / sizeof (lvlMarks[0])), false);

        // Scale titles.
        g.setColour (theme::charcoal.withAlpha (0.85f));
        g.setFont (theme::tracked (9.0f, 0.20f, juce::Font::bold));
        const juce::String title = mode == 0 ? "GAIN REDUCTION"
                                : (mode == 1 ? "OUTPUT LEVEL" : "INPUT LEVEL");
        g.drawFittedText (title, face.toNearestInt().removeFromTop (20).reduced (0, 4),
                          juce::Justification::centred, 1);

        g.setFont (theme::tracked (8.0f, 0.30f));
        g.setColour (theme::charcoal.withAlpha (0.45f));
        g.drawFittedText ("VELVET-2", face.toNearestInt().removeFromBottom (14),
                          juce::Justification::centred, 1);

        // Compression lamp.
        const float lampSize = 8.0f;
        const juce::Rectangle<float> lamp (face.getRight() - 20.0f, face.getY() + 10.0f,
                                           lampSize, lampSize);
        if (active)
        {
            g.setColour (theme::amber.withAlpha (0.28f));
            g.fillEllipse (lamp.expanded (4.5f));
            g.setColour (theme::amber);
        }
        else
        {
            g.setColour (theme::lampOff);
        }
        g.fillEllipse (lamp);

        // Needle.
        const float needleLength = radius - 8.0f;
        const float dirX = std::sin (needleAngle);
        const float dirY = -std::cos (needleAngle);
        const juce::Point<float> tip (pivot.x + dirX * needleLength,
                                      pivot.y + dirY * needleLength);
        const juce::Point<float> baseLeft (pivot.x - dirY * 3.0f - dirX * 4.0f,
                                           pivot.y + dirX * 3.0f - dirY * 4.0f);
        const juce::Point<float> baseRight (pivot.x + dirY * 3.0f - dirX * 4.0f,
                                            pivot.y - dirX * 3.0f - dirY * 4.0f);

        // Needle shadow.
        juce::Path shadowPath;
        shadowPath.addTriangle (baseLeft.translated (1.5f, 2.0f),
                                baseRight.translated (1.5f, 2.0f),
                                tip.translated (1.5f, 2.0f));
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.fillPath (shadowPath);

        juce::Path needle;
        needle.addTriangle (baseLeft, baseRight, tip);
        g.setColour (theme::black);
        g.fillPath (needle);

        // Pivot cap.
        g.setColour (theme::charcoal.brighter (0.12f));
        g.fillEllipse (pivot.x - 7.0f, pivot.y - 7.0f, 14.0f, 14.0f);
        g.setColour (theme::silver.withAlpha (0.65f));
        g.drawEllipse (pivot.x - 7.0f, pivot.y - 7.0f, 14.0f, 14.0f, 1.2f);
        g.setColour (theme::black);
        g.fillEllipse (pivot.x - 2.5f, pivot.y - 2.5f, 5.0f, 5.0f);

        // Glass reflection.
        juce::ColourGradient glass (juce::Colours::white.withAlpha (0.10f),
                                    face.getX(), face.getY(),
                                    juce::Colours::transparentWhite,
                                    face.getX(), face.getBottom(), false);
        g.setGradientFill (glass);
        g.fillRoundedRectangle (face, 4.0f);
    }
} // namespace velvet
