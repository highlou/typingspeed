#include <SDL2/SDL_render.h>

#include <string>
#include <cstdint>

#ifndef __TERM_EMU__TEXT_HH_
#define __TERM_EMU__TEXT_HH_

namespace text
{

// Glyph structure.
struct Glyph
{
	std::uint8_t width;     // Width in pixels.
	std::uint8_t data[32];  // Glyph data.
};

// Get glyph width. If the argument passed is a char, explicitly cast it into
// an unsigned char. Go to toupper(3) manpage for more information.
std::uint8_t width(std::size_t codepoint = (unsigned char)'0');

// Get glyph height. If the argument passed is a char, explicitly cast it into
// an unsigned char. Go to toupper(3) manpage for more information.
std::uint8_t height(std::size_t codepoint = (unsigned char)'0');

// Verify font.
bool verifyFont();

// Test if a pixel is on in a glyph.
bool testPixel(const Glyph& g, int x, int y);

// Draw text.
// void drawText(SDL_Renderer* renderer, const Glyph* glyphs, std::size_t glyphs_len, int x, int y, const std::string& string, int sizex, int sizey, std::uint32_t colour = 0xffffffff, unsigned char force_width = 0);
void drawText(SDL_Renderer* renderer, int x, int y, const std::string& string, int sizex, int sizey, std::uint32_t colour = 0xffffffff, unsigned char force_width = 0);

// Draw glyph.
void drawGlyph(SDL_Renderer* renderer, int x, int y, const Glyph& glyph, int sizex, int sizey, std::uint32_t colour = 0xffffffff, unsigned char force_width = 0);

}

#endif // __TERM_EMU__TEXT_HH_
