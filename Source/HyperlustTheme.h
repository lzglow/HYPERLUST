#pragma once
#include <JuceHeader.h>

// ============================================================================
//  Ht  —  HYPERLUST design-token namespace
//  Include this header anywhere you need colours, spacing, or card helpers.
//  All free functions are inline to avoid multiple-definition errors.
// ============================================================================
namespace Ht
{
    // ── Colour tokens ──────────────────────────────────────────────────────
    static constexpr juce::uint32 kBgPrimary    = 0xFF0C021F;  // deep near-black violet
    static constexpr juce::uint32 kBgSecondary  = 0xFF130A2C;  // dark purple panel bg
    static constexpr juce::uint32 kPanelFill    = 0xFF17102E;  // module card fill
    static constexpr juce::uint32 kPanelBorder  = 0xFF2E1A52;  // card border (inactive)
    static constexpr juce::uint32 kHeaderFill   = 0xFF08011A;  // header strip
    static constexpr juce::uint32 kSectionLine  = 0xFF3A1E60;  // divider accent

    static constexpr juce::uint32 kPink    = 0xFFFF006E;  // primary: active / selected
    static constexpr juce::uint32 kCyan    = 0xFF00E5FF;  // secondary: tone / spectrum
    static constexpr juce::uint32 kPurple  = 0xFF7B2FBE;  // tertiary: depth / hover
    static constexpr juce::uint32 kBurgun  = 0xFF4A0014;  // inactive fill tint
    static constexpr juce::uint32 kOrange  = 0xFFFF4E1A;  // warm accent (rare)

    static constexpr juce::uint32 kTextHi  = 0xFFFFFFFF;
    static constexpr juce::uint32 kTextLo  = 0xFFAEAABB;
    static constexpr juce::uint32 kTextMut = 0xFF5E5A72;

    // ── Spacing tokens ─────────────────────────────────────────────────────
    static constexpr int kCardR   = 10;  // card corner radius
    static constexpr int kBtnR    = 6;   // button corner radius
    static constexpr int kPad     = 10;  // standard inner padding
    static constexpr int kCardTH  = 22;  // card title-bar height

    // ── Glow strengths ──────────────────────────────────────────────────────
    static constexpr float kGlowWeak   = 0.08f;
    static constexpr float kGlowMid    = 0.26f;
    static constexpr float kGlowStrong = 0.55f;

    // ── Inline colour helpers ───────────────────────────────────────────────
    inline juce::Colour pink()        { return juce::Colour(kPink);    }
    inline juce::Colour cyan()        { return juce::Colour(kCyan);    }
    inline juce::Colour purple()      { return juce::Colour(kPurple);  }
    inline juce::Colour panelFill()   { return juce::Colour(kPanelFill);  }
    inline juce::Colour panelBorder() { return juce::Colour(kPanelBorder); }
    inline juce::Colour bgPrimary()   { return juce::Colour(kBgPrimary);  }

    // ── Font manager ───────────────────────────────────────────────────────
    //  Typefaces are lazy-loaded on first use (static locals are thread-safe
    //  from C++11 onwards; all calls happen on the message thread anyway).
    //  Every public function falls back to a bold/plain system font if the
    //  BinaryData load fails, so the UI is never blank.

    namespace Fonts
    {
        inline juce::Typeface::Ptr _orbitronBold()
        {
            static auto face = juce::Typeface::createSystemTypefaceFor (
                BinaryData::OrbitronBold_ttf, (size_t) BinaryData::OrbitronBold_ttfSize);
            return face;
        }
        inline juce::Typeface::Ptr _orbitronXBold()
        {
            static auto face = juce::Typeface::createSystemTypefaceFor (
                BinaryData::OrbitronExtraBold_ttf, (size_t) BinaryData::OrbitronExtraBold_ttfSize);
            return face;
        }
        inline juce::Typeface::Ptr _zenDots()
        {
            static auto face = juce::Typeface::createSystemTypefaceFor (
                BinaryData::ZenDotsRegular_ttf, (size_t) BinaryData::ZenDotsRegular_ttfSize);
            return face;
        }
        inline juce::Typeface::Ptr _kavoon()
        {
            static auto face = juce::Typeface::createSystemTypefaceFor (
                BinaryData::KavoonRegular_ttf, (size_t) BinaryData::KavoonRegular_ttfSize);
            return face;
        }

        // ── Public font constructors ─────────────────────────────────────

        // Orbitron ExtraBold — HYPERLUST logo only
        inline juce::Font logo (float size = 23.0f)
        {
            if (auto tp = _orbitronXBold())
                return juce::Font (juce::FontOptions (tp).withHeight (size));
            return juce::Font (juce::FontOptions (size, juce::Font::bold));
        }
        // Orbitron Bold — card headers, section labels
        inline juce::Font header (float size = 9.5f)
        {
            if (auto tp = _orbitronBold())
                return juce::Font (juce::FontOptions (tp).withHeight (size));
            return juce::Font (juce::FontOptions (size, juce::Font::bold));
        }
        // Zen Dots Regular — all general UI: labels, buttons, combos, sub-labels, tooltips
        // NOTE: Zen Dots is a display font — avoid sizes below 12px; letterforms
        //       compress poorly at small scale. Use 12px as the hard minimum.
        inline juce::Font ui (float size = 12.0f)
        {
            size = juce::jmax (size, 9.5f);    // enforce readability floor
            if (auto tp = _zenDots())
                return juce::Font (juce::FontOptions (tp).withHeight (size));
            return juce::Font (juce::FontOptions (size));
        }
        // Kavoon Regular — static value display (DualKnob legend, non-live readouts)
        // WARNING: Kavoon has non-monospaced digits — live-updating text boxes will
        //          shift horizontally as values change. Acceptable for static display;
        //          flag if used on fast-animating numeric labels.
        inline juce::Font value (float size = 11.0f)
        {
            if (auto tp = _kavoon())
                return juce::Font (juce::FontOptions (tp).withHeight (size));
            return juce::Font (juce::FontOptions (size));
        }
    } // namespace Fonts

    // ── drawCard — framed module card with title strip ──────────────────────
    inline void drawCard (juce::Graphics& g,
                          juce::Rectangle<int> bounds,
                          const juce::String&  title   = {},
                          bool                 accented = false)
    {
        auto rf = bounds.toFloat().reduced (0.5f);

        // Body — subtle vertical gradient
        juce::ColourGradient fill (
            juce::Colour (kPanelFill).brighter (0.04f), rf.getX(), rf.getY(),
            juce::Colour (kBgSecondary),                rf.getX(), rf.getBottom(), false);
        g.setGradientFill (fill);
        g.fillRoundedRectangle (rf, (float) kCardR);

        // Outer glow when accented
        if (accented)
        {
            g.setColour (juce::Colour (kPink).withAlpha (0.10f));
            g.drawRoundedRectangle (rf.expanded (2.5f), (float) kCardR + 2.0f, 5.0f);
        }

        // Border
        g.setColour (accented ? juce::Colour (kPink).withAlpha (0.45f)
                              : juce::Colour (kPanelBorder));
        g.drawRoundedRectangle (rf, (float) kCardR, 1.0f);

        // Title strip
        if (title.isNotEmpty())
        {
            auto tsR = rf.withHeight ((float) kCardTH);
            g.setColour (juce::Colour (0x1AFF006E));   // very faint magenta wash
            g.fillRoundedRectangle (tsR, (float) kCardR);

            // Bottom edge of title strip
            g.setColour (juce::Colour (kPink).withAlpha (0.18f));
            g.drawLine (tsR.getX() + kCardR, tsR.getBottom(),
                        tsR.getRight() - kCardR, tsR.getBottom(), 1.0f);

            g.setFont (Fonts::header (9.5f));
            g.setColour (juce::Colour (kPink).withAlpha (0.90f));
            g.drawText (title,
                        bounds.withTrimmedLeft (kPad).withHeight (kCardTH),
                        juce::Justification::centredLeft, true);
        }
    }

    // ── drawTitle — "HYPERLUST" brand mark with neon glow ──────────────────
    //
    //  To use a custom blackletter typeface:
    //    1. Add the .ttf/.otf to Assets/ and register it in Projucer BinaryData.
    //    2. Replace the FontOptions below with:
    //         auto face = juce::Typeface::createSystemTypefaceFor(
    //                         BinaryData::YourFont_ttf,
    //                         BinaryData::YourFont_ttfSize);
    //         juce::Font titleFont(face);
    //         titleFont.setHeight(24.0f);
    //    3. Remove the bold flag (blackletter fonts have their own weight).
    //
    inline void drawTitle (juce::Graphics& g, juce::Rectangle<int> area)
    {
        const juce::String text = "HYPERLUST";
        g.setFont (Fonts::logo (23.0f));

        // Outer diffuse glow passes
        for (int i = 5; i >= 1; --i)
        {
            float a = 0.04f + (6 - i) * 0.035f;
            g.setColour (juce::Colour (kPink).withAlpha (a));
            g.drawText (text, area.expanded (i * 2, 0),
                        juce::Justification::centred, false);
        }

        // Crisp core
        g.setColour (juce::Colour (kPink));
        g.drawText (text, area, juce::Justification::centred, false);

        // Fine inner highlight (makes it feel embossed / printed)
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawText (text, area.translated (0, -1),
                    juce::Justification::centred, false);
    }

    // ── drawSectionLabel — inline label for page-1 section dividers ─────────
    inline void drawSectionLabel (juce::Graphics& g, int yPos, int totalWidth,
                                   const juce::String& text)
    {
        const float cy = static_cast<float> (yPos) + 10.0f;
        const float lx = 20.0f;
        const float rx = static_cast<float> (totalWidth) - 20.0f;

        auto f = Fonts::header (10.0f);
        g.setFont (f);
        juce::GlyphArrangement ga;
        ga.addLineOfText (f, text, 0.0f, 0.0f);
        const float tw = ga.getBoundingBox (0, -1, true).getWidth() + 20.0f;
        const float cx = static_cast<float> (totalWidth) * 0.5f;

        // Left rule
        g.setColour (juce::Colour (kPink).withAlpha (0.18f));
        g.drawLine (lx, cy, cx - tw * 0.5f - 4.0f, cy, 1.0f);
        // Right rule
        g.drawLine (cx + tw * 0.5f + 4.0f, cy, rx, cy, 1.0f);

        // Label
        g.setColour (juce::Colour (kPink).withAlpha (0.70f));
        g.drawText (text,
                    static_cast<int> (cx - tw * 0.5f), yPos,
                    static_cast<int> (tw), 20,
                    juce::Justification::centred, true);
    }
}
