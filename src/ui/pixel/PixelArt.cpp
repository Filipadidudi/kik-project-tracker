#include "ui/pixel/PixelArt.h"

#include <array>

namespace ks::pixel
{

namespace
{
    using Glyph = std::array<juce::uint8, 7>; // One byte per row, bit 4 is the left dot.

    constexpr std::array<Glyph, 26> letters { {
        { 0x0e, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11 }, // A
        { 0x1e, 0x11, 0x11, 0x1e, 0x11, 0x11, 0x1e },
        { 0x0e, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0e },
        { 0x1e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1e },
        { 0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x1f }, // E
        { 0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x10 },
        { 0x0f, 0x10, 0x10, 0x17, 0x11, 0x11, 0x0e },
        { 0x11, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11 },
        { 0x1f, 0x04, 0x04, 0x04, 0x04, 0x04, 0x1f }, // I
        { 0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0c },
        { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 },
        { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1f },
        { 0x11, 0x1b, 0x15, 0x15, 0x11, 0x11, 0x11 }, // M
        { 0x11, 0x19, 0x19, 0x15, 0x13, 0x13, 0x11 },
        { 0x0e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e },
        { 0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10, 0x10 },
        { 0x0e, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0d }, // Q
        { 0x1e, 0x11, 0x11, 0x1e, 0x14, 0x12, 0x11 },
        { 0x0f, 0x10, 0x10, 0x0e, 0x01, 0x01, 0x1e },
        { 0x1f, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 },
        { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e }, // U
        { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0a, 0x04 },
        { 0x11, 0x11, 0x11, 0x15, 0x15, 0x1b, 0x11 },
        { 0x11, 0x11, 0x0a, 0x04, 0x0a, 0x11, 0x11 },
        { 0x11, 0x11, 0x0a, 0x04, 0x04, 0x04, 0x04 }, // Y
        { 0x1f, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1f },
    } };

    constexpr std::array<Glyph, 10> digits { {
        { 0x0e, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0e },
        { 0x04, 0x0c, 0x04, 0x04, 0x04, 0x04, 0x1f },
        { 0x0e, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1f },
        { 0x0e, 0x11, 0x01, 0x06, 0x01, 0x11, 0x0e },
        { 0x02, 0x06, 0x0a, 0x12, 0x1f, 0x02, 0x02 },
        { 0x1f, 0x10, 0x1e, 0x01, 0x01, 0x11, 0x0e },
        { 0x06, 0x08, 0x10, 0x1e, 0x11, 0x11, 0x0e },
        { 0x1f, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 },
        { 0x0e, 0x11, 0x11, 0x0e, 0x11, 0x11, 0x0e },
        { 0x0e, 0x11, 0x11, 0x0f, 0x01, 0x02, 0x0c },
    } };

    Glyph getSymbol (juce::juce_wchar c)
    {
        switch (c)
        {
            case ' ':  return {};
            case '.':  return { 0, 0, 0, 0, 0, 0x0c, 0x0c };
            case ',':  return { 0, 0, 0, 0, 0x0c, 0x04, 0x08 };
            case ':':  return { 0, 0x0c, 0x0c, 0, 0x0c, 0x0c, 0 };
            case '-':  return { 0, 0, 0, 0x0e, 0, 0, 0 };
            case '+':  return { 0, 0x04, 0x04, 0x1f, 0x04, 0x04, 0 };
            case '/':  return { 0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10 };
            case '\'': return { 0x04, 0x04, 0x08, 0, 0, 0, 0 };
            case '!':  return { 0x04, 0x04, 0x04, 0x04, 0x04, 0, 0x04 };
            case '#':  return { 0x0a, 0x0a, 0x1f, 0x0a, 0x1f, 0x0a, 0x0a };
            case '(':  return { 0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02 };
            case ')':  return { 0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08 };
            case '_':  return { 0, 0, 0, 0, 0, 0, 0x1f };
            case '&':  return { 0x0c, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0d };
            default:   return { 0x0e, 0x11, 0x01, 0x06, 0x04, 0, 0x04 }; // '?'
        }
    }

    struct Character
    {
        Glyph glyph {};
        std::array<juce::uint8, 2> accent {}; // Two rows above the letter.
    };

    Character getCharacter (juce::juce_wchar c)
    {
        // Not CharacterFunctions::toUpperCase(): accents depend on the locale there.
        if ((c >= 'a' && c <= 'z') || (c >= 0xe0 && c <= 0xfe && c != 0xf7))
            c -= 0x20;

        constexpr std::array<juce::uint8, 2> acute { 0x02, 0x04 }, grave { 0x08, 0x04 }, circumflex { 0x04, 0x0a }, diaeresis { 0, 0x0a };
        const auto letter = [] (char l) { return letters[static_cast<std::size_t> (l - 'A')]; };

        switch (c)
        {
            case 0xc0: return { letter ('A'), grave };
            case 0xc2: return { letter ('A'), circumflex };
            case 0xc7: return { letter ('C'), {} };
            case 0xc8: return { letter ('E'), grave };
            case 0xc9: return { letter ('E'), acute };
            case 0xca: return { letter ('E'), circumflex };
            case 0xcb: return { letter ('E'), diaeresis };
            case 0xce: return { letter ('I'), circumflex };
            case 0xcf: return { letter ('I'), diaeresis };
            case 0xd4: return { letter ('O'), circumflex };
            case 0xd9: return { letter ('U'), grave };
            case 0xdb: return { letter ('U'), circumflex };
            default: break;
        }

        if (c >= 'A' && c <= 'Z') return { letters[static_cast<std::size_t> (c - 'A')], {} };
        if (c >= '0' && c <= '9') return { digits[static_cast<std::size_t> (c - '0')], {} };
        return { getSymbol (c), {} };
    }

    constexpr int getAdvance (int size) { return 5 * size + (size > 1 ? 2 : 1); }

    std::vector<const char*> getIconRows (Icon icon)
    {
        switch (icon)
        {
            case Icon::play:    return { "##........", "####......", "######....", "########..", "##########", "##########",
                                         "########..", "######....", "####......", "##........" };
            case Icon::stop:    return { "##########", "##########", "##########", "##########", "##########", "##########", "##########", "##########", "##########", "##########" };
            case Icon::left:    return { ".......##", ".....####", "...######", ".########", "#########", "#########",
                                         ".########", "...######", ".....####", ".......##" };
            case Icon::right:   return { "##.......", "####.....", "######...", "########.", "#########", "#########",
                                         "########.", "######...", "####.....", "##......." };
            case Icon::dice:    return { ".################.", "##################", "###............###", "##..............##",
                                         "##..####........##", "##..####........##", "##..####........##", "##........####..##",
                                         "##........####..##", "##........####..##", "##..####........##", "##..####........##",
                                         "##..####........##", "##..............##", "###............###", "##################", ".################." };
            case Icon::groove:  return { "####..##..########", "####..##..########", "####..##..########", "..................", "..................",
                                         "##..########..####", "##..########..####", "##..########..####", "..................", "..................",
                                         "####..##..####..##", "####..##..####..##", "####..##..####..##" };
            case Icon::search:  return { "....######......", "..##......##....", ".#..........#...", ".#..........#...", "#............#..", "#............#..",
                                         "#............#..", "#............#..", ".#..........#...", ".#..........#...", "..##......###...", "....######.###..",
                                         "............###.", ".............###", "..............##" };
            case Icon::mixer:   return { "..##......##......", "..##......##....##", "..##......##....##", "######....##....##", "######....##....##", "..##......##....##",
                                         "..##......##..####", "..##....######..##", "..##....######..##", "..##......##....##", "..##......##..####", "..##......##..####",
                                         "..##......##....##", "..##......##......" };
            case Icon::midi:    return { ".......####.......", "......######......", ".....########.....", "....##########....", "...############...", ".......####.......",
                                         ".......####.......", ".......####.......", ".......####.......", ".......####.......", "..................", "##################",
                                         "##################", "##################" };
            case Icon::gear:    return { "......#..##..#......", "...##.########.##...", "...##############...", "..###..........###..", ".###............###.", ".##..............##.",
                                         "###.....####.....###", ".##....##..##....##.", ".##....##..##....##.", "###.....####.....###", ".##..............##.", ".###............###.",
                                         "..###..........###..", "...##############...", "...##.########.##...", "......#..##..#......" };
            case Icon::speaker: return { ".......##........#", "......###.........", ".....####.....#..#", "...######......#.#", "#########..#...#.#", "#########..#...#.#",
                                         "#########..#...#.#", "#########..#...#.#", "...######......#.#", ".....####.....#..#", "......###.........", ".......##........#" };
            case Icon::close:   return { "###.........###", "####.......####", ".####.....####.", "..####...####..", "...####.####...", "....#######....", ".....#####.....",
                                         "....#######....", "...####.####...", "..####...####..", ".####.....####.", "####.......####", "###.........###" };
            case Icon::swap:    return { "............##....", "............####..", "################..", "################..", "............####..", "............##....", "..................",
                                         "..................", "....##............", "..####............", "..################", "..################", "..####............", "....##............" };
            case Icon::lock:    return { "...######...", "..##....##..", "..##....##..", "..##....##..", "############", "############", "#####..#####", "#####..#####",
                                         "#####..#####", "############", "############" };
            case Icon::plus:    return { ".....##.....", ".....##.....", ".....##.....", ".....##.....", "############", "############", ".....##.....", ".....##.....",
                                         ".....##.....", ".....##....." };
        }
        return {};
    }
}

int getTextWidth (const juce::String& text, int size)
{
    return text.isEmpty() ? 0 : text.length() * getAdvance (size) - 1;
}

void drawText (juce::Graphics& g, const juce::String& text, juce::Point<int> position, int size, juce::Colour colour)
{
    juce::RectangleList<int> dots;
    // Large sizes get heavier vertical strokes, as in the mock-ups.
    const auto dotWidth = size > 1 ? size + 1 : 1;
    auto x = position.x;

    for (auto p = text.getCharPointer(); ! p.isEmpty();)
    {
        const auto character = getCharacter (p.getAndAdvance());

        const auto addRow = [&] (juce::uint8 row, int y)
        {
            for (int column = 0; column < 5; ++column)
                if ((row >> (4 - column)) & 1)
                    dots.add (x + column * size, y, dotWidth, size);
        };

        for (int row = 0; row < 7; ++row)
            addRow (character.glyph[static_cast<std::size_t> (row)], position.y + row * size);

        addRow (character.accent[0], position.y - 3 * size);
        addRow (character.accent[1], position.y - 2 * size);
        x += getAdvance (size);
    }

    g.setColour (colour);
    g.fillRectList (dots);
}

void drawCentredText (juce::Graphics& g, const juce::String& text, juce::Rectangle<int> area, int size, juce::Colour colour)
{
    drawText (g, text, { area.getX() + (area.getWidth() - getTextWidth (text, size)) / 2,
                         area.getY() + (area.getHeight() - getTextHeight (size)) / 2 }, size, colour);
}

juce::String shortenToFit (const juce::String& text, int size, int maxWidth)
{
    if (getTextWidth (text, size) <= maxWidth)
        return text;

    auto shortened = text;
    while (shortened.isNotEmpty() && getTextWidth (shortened + "...", size) > maxWidth)
        shortened = shortened.dropLastCharacters (1).trimEnd();
    return shortened + "...";
}

juce::Point<int> getIconSize (Icon icon)
{
    const auto rows = getIconRows (icon);
    return { juce::String (rows.front()).length(), static_cast<int> (rows.size()) };
}

void drawIcon (juce::Graphics& g, Icon icon, juce::Point<int> position, juce::Colour colour)
{
    juce::RectangleList<int> dots;
    auto y = position.y;

    for (const auto* row : getIconRows (icon))
    {
        for (int x = 0; row[x] != 0; ++x)
            if (row[x] == '#')
                dots.add (position.x + x, y, 1, 1);
        ++y;
    }

    g.setColour (colour);
    g.fillRectList (dots);
}

void fillNotched (juce::Graphics& g, juce::Rectangle<int> area, juce::Colour colour)
{
    juce::RectangleList<int> shape (area.reduced (1, 0));
    shape.add (area.reduced (0, 1));
    g.setColour (colour);
    g.fillRectList (shape);
}

} // namespace ks::pixel
