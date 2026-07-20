#pragma once
#include <JuceHeader.h>

// ============================================================================
//  Palette / ColorTheme — runtime-switchable visual skin data for HYPERLUST.
//  Palette drives the whole plugin's chrome (STYLE dropdown, page 2).
//  ColorTheme drives just the spectrum analyzer gradient + underglow
//  (COLOR dropdown, page 2) — an independent axis from Palette.
// ============================================================================
namespace Ht
{
    struct Palette
    {
        juce::uint32 bgPrimary, bgSecondary, panelFill, panelBorder,
                     headerFill, sectionLine, pink, cyan, purple,
                     burgun, orange, textHi, textLo, textMut;
    };

    struct ColorTheme
    {
        juce::uint32 specBase, specTip, underglowCenter, underglowWing;
    };

    namespace Palettes
    {
        // 0 — Classic: today's exact default look, unchanged.
        static constexpr Palette kClassic {
            0xFF0C021F, 0xFF130A2C, 0xFF17102E, 0xFF2E1A52,
            0xFF08011A, 0xFF3A1E60, 0xFFFF006E, 0xFF00E5FF, 0xFF7B2FBE,
            0xFF4A0014, 0xFFFF4E1A, 0xFFFFFFFF, 0xFFAEAABB, 0xFF5E5A72
        };

        // 1 — Cyber Neon: deeper black, hotter/more saturated neon, higher contrast.
        static constexpr Palette kCyberNeon {
            0xFF000008, 0xFF0A0018, 0xFF10082A, 0xFF3D1A7A,
            0xFF000005, 0xFF5A1EAA, 0xFFFF0090, 0xFF00FFEA, 0xFF9B30FF,
            0xFF600020, 0xFFFF6600, 0xFFFFFFFF, 0xFFC8C0FF, 0xFF7060A0
        };

        // 2 — Dark Minimal: desaturated grayscale panels, single neutral accent
        // pair replacing the pink/cyan duality.
        static constexpr Palette kDarkMinimal {
            0xFF0A0A0C, 0xFF141416, 0xFF1C1C1F, 0xFF33333A,
            0xFF060607, 0xFF3A3A42, 0xFFD8D8E0, 0xFFA0A8B5, 0xFF6A6A75,
            0xFF2A2A2E, 0xFFC0A060, 0xFFF0F0F2, 0xFF9A9AA0, 0xFF55555C
        };

        // 3 — Synthwave: retro-sunset outrun palette, purple/pink/orange.
        static constexpr Palette kSynthwave {
            0xFF1A0033, 0xFF260A45, 0xFF33125A, 0xFF6B2FA0,
            0xFF12002A, 0xFF8A3FC0, 0xFFFF2E88, 0xFFFFA53E, 0xFFB026FF,
            0xFF5C0030, 0xFFFF6A00, 0xFFFFF0FA, 0xFFD8A8E8, 0xFF8A5CA8
        };

        // 4 — Vapor: pastel vaporwave, soft pink/teal/lavender, lower contrast.
        static constexpr Palette kVapor {
            0xFF1E1B3C, 0xFF2A2650, 0xFF352F66, 0xFF6E63A8,
            0xFF181540, 0xFF8478C0, 0xFFFF9EDB, 0xFF7EF0E0, 0xFFB79EFF,
            0xFF6A4A78, 0xFFFFC08A, 0xFFFFF5FE, 0xFFC5B8E8, 0xFF7A6FA0
        };

        static constexpr const Palette* kAll[5] = {
            &kClassic, &kCyberNeon, &kDarkMinimal, &kSynthwave, &kVapor
        };
    }

    namespace ColorThemes
    {
        // 0 — Dusk (replaces a stale placeholder name, "Doste", that never
        // matched a real theme).
        static constexpr ColorTheme kDusk   { 0xFF6A2C8C, 0xFFFF7A9C, 0xFF8A3CA8, 0xFFFF6A8A };
        static constexpr ColorTheme kSunset { 0xFFFF3D00, 0xFFFFD54A, 0xFFFF5C1A, 0xFFFFAA33 };
        static constexpr ColorTheme kIce    { 0xFF0057FF, 0xFF7CF9FF, 0xFF2A6BFF, 0xFF7ED8FF };
        static constexpr ColorTheme kAcid   { 0xFF7CFF00, 0xFFFFF200, 0xFF9CFF1A, 0xFFE0FF4A };

        static constexpr const ColorTheme* kAll[4] = { &kDusk, &kSunset, &kIce, &kAcid };
    }

    // ── Current-selection state (mutable, single active instance per plugin
    //    editor) — same bare-namespace-of-globals convention already used for
    //    the rest of Ht::. Defaults match index 0 in each list, i.e. no visual
    //    change from today until a user actively picks something else. ──────
    inline Palette& currentPalette()
    {
        static Palette p = Palettes::kClassic;
        return p;
    }

    inline ColorTheme& currentColorTheme()
    {
        static ColorTheme c = ColorThemes::kDusk;
        return c;
    }

    // 0=Full, 1=Minimal, 2=Peak Hold, 3=Waterfall
    inline int& currentSpectrumStyle()
    {
        static int s = 0;
        return s;
    }

    inline void setPaletteIndex (int index)
    {
        index = juce::jlimit (0, 4, index);
        currentPalette() = *Palettes::kAll[index];
    }

    inline void setColorThemeIndex (int index)
    {
        index = juce::jlimit (0, 3, index);
        currentColorTheme() = *ColorThemes::kAll[index];
    }
}
