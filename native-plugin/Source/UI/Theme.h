#pragma once

#include <JuceHeader.h>

namespace nocturn::theme
{
// Exact Tailwind palette used by the Novation Nocturn Autocrap webapp
inline const juce::Colour kZinc950      { 0xFF09090B };
inline const juce::Colour kZinc900      { 0xFF18181B };
inline const juce::Colour kZinc800      { 0xFF27272A };
inline const juce::Colour kZinc700      { 0xFF3F3F46 };
inline const juce::Colour kZinc600      { 0xFF52525B };
inline const juce::Colour kZinc500      { 0xFF71717A };
inline const juce::Colour kZinc400      { 0xFFA1A1AA };
inline const juce::Colour kZinc300      { 0xFFD4D4D8 };
inline const juce::Colour kZinc200      { 0xFFE4E4E7 };
inline const juce::Colour kZinc100      { 0xFFF4F4F5 };

inline const juce::Colour kAmber500     { 0xFFF59E0B };
inline const juce::Colour kAmber400     { 0xFFFBBF24 };
inline const juce::Colour kAmber300     { 0xFFFCD34D };
inline const juce::Colour kAmber200     { 0xFFFDE68A };
inline const juce::Colour kAmber100     { 0xFFFEF3C7 };
inline const juce::Colour kAmber800     { 0xFF92400E };

inline const juce::Colour kCyan400      { 0xFF22D3EE };
inline const juce::Colour kCyan300      { 0xFF67E8F9 };
inline const juce::Colour kCyan200      { 0xFFA5F3FC };
inline const juce::Colour kCyan950      { 0xFF083344 };

inline const juce::Colour kEmerald400   { 0xFF34D399 };
inline const juce::Colour kEmerald300   { 0xFF6EE7B7 };
inline const juce::Colour kEmerald200   { 0xFFA7F3D0 };

inline const juce::Colour kRose500      { 0xFFF43F5E };
inline const juce::Colour kRose400      { 0xFFFB7185 };
inline const juce::Colour kRose300      { 0xFFFDA4AF };
inline const juce::Colour kRose200      { 0xFFFECDD3 };

inline juce::Font monoFont(float size, bool bold = false)
{
    return juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(),
                                        size,
                                        bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font uiFont(float size, bool bold = false)
{
    return juce::Font(juce::FontOptions(size, bold ? juce::Font::bold : juce::Font::plain));
}

inline void drawCard(juce::Graphics& g,
                     juce::Rectangle<float> bounds,
                     juce::Colour fill = kZinc900,
                     juce::Colour border = kZinc800,
                     float cornerRadius = 12.0f,
                     float borderWidth = 1.0f)
{
    g.setColour(fill);
    g.fillRoundedRectangle(bounds, cornerRadius);
    g.setColour(border);
    g.drawRoundedRectangle(bounds.reduced(borderWidth * 0.5f), cornerRadius, borderWidth);
}

inline void drawGlowRect(juce::Graphics& g,
                         juce::Rectangle<float> bounds,
                         juce::Colour glowColour,
                         float cornerRadius = 10.0f,
                         float spread = 6.0f,
                         float alpha = 0.28f)
{
    for (int i = 3; i >= 1; --i)
    {
        const float expand = (spread / 3.0f) * static_cast<float>(i);
        g.setColour(glowColour.withAlpha(alpha / static_cast<float>(i + 1)));
        g.drawRoundedRectangle(bounds.expanded(expand), cornerRadius + expand * 0.5f, 1.8f);
    }
}

inline void drawGlowCircle(juce::Graphics& g,
                           juce::Point<float> centre,
                           float radius,
                           juce::Colour glowColour,
                           float alpha = 0.35f)
{
    for (int i = 3; i >= 1; --i)
    {
        const float r = radius + static_cast<float>(i) * 2.2f;
        g.setColour(glowColour.withAlpha(alpha / static_cast<float>(i + 1)));
        g.fillEllipse(centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);
    }
}

} // namespace nocturn::theme
