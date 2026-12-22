// Mateo Audio – monogram „MO” (M + otwarta pętla O / nieskończoność), rysowany wektorowo.
// Geometria parametryczna: stała grubość kreski, belka pod 45° styczna do pętli, cięcia 45° równoległe do przekątnej.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace mateo::gui
{
struct MoLogo
{
    // Dwie ścieżki w układzie znaku (szerokość ≈ 1.77 × wysokość), ograniczone prostokątem bounds().
    static juce::Path leftPiece();
    static juce::Path rightPiece();
    static juce::Rectangle<float> bounds();

    // Szczotkowany metal (#F5E9D3 → #C9BFB0 → #7D766D), fazowanie krawędzi, ciepła poświata (#E5A94C ~30 %).
    static void draw (juce::Graphics&, juce::Rectangle<float> area, bool withGlow = true);
};
} // namespace mateo::gui
