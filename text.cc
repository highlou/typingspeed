#include "text.hh"

#include <stdio.h>

unsigned char font_data[] = {
#include "font.hh"
};

namespace text
{

const Glyph* glyphs = (Glyph*)&font_data;
std::size_t glyphs_len = sizeof(font_data)/sizeof(Glyph);

std::uint8_t width(std::size_t codepoint)
{
	if (codepoint >= glyphs_len)
	{
		return 8;
	}
	else
	{
		return glyphs[codepoint].width;
	}
}

std::uint8_t height(std::size_t)
{
	return 16;
}

bool verifyFont()
{
	for (std::size_t i = 0; i < glyphs_len; ++i)
	{
		if (glyphs[i].width != 8 && glyphs[i].width != 16)
		{
			return false;
		}
	}
	return true;
}

bool testPixel(const Glyph& g, int x, int y)
{
	if (g.width == 8)
	{
		return ((g.data[y] >> (7-x)) & 1) == 1;
	}
	else if (g.width == 16)
	{
		return (( ( (std::uint16_t*)&g.data )[y] >> (15-x) ) & 1) == 1;
	}
	else
	{
		return false;
	}
}

void drawText(SDL_Renderer* renderer, int x, int y, const std::string& string, int sizex, int sizey, std::uint32_t colour, unsigned char force_width)
{
	int cursx = 0;
	int cursy = 0;
	
	for (char ch : string)
	{
		if ((unsigned char)ch >= glyphs_len)
		{
			continue;
		}
		
		const Glyph& glyph = glyphs[(unsigned char)ch];

		drawGlyph(renderer, x + cursx * 8 * sizex, y + cursy * sizey, glyph, sizex, sizey, colour, force_width);
		
		++cursx;
		if (glyph.width != 8) { ++cursx; }
	}
}

void drawGlyph(SDL_Renderer* renderer, int x, int y, const Glyph& glyph, int sizex, int sizey, std::uint32_t colour, unsigned char force_width)
{
	std::uint8_t oldr, oldg, oldb, olda;
	
	SDL_GetRenderDrawColor(renderer, &oldr, &oldg, &oldb, &olda);
	SDL_SetRenderDrawColor(renderer, colour >> 24, (colour >> 16) & 0xff, (colour >> 8) & 0xff, colour & 0xff);
	
	for (int i = 0; i < 16; ++i) // y-coord
		for (int j = 0; j < (force_width ? (force_width == 8 ? 8 : 16) : glyph.width); ++j) // x-coord
			if ( testPixel(glyph, j, i) )
			{
				SDL_Rect rect = { x + j * sizex, y + i * sizey, sizex, sizey };
				SDL_RenderFillRect( renderer, &rect );
			}

	SDL_SetRenderDrawColor(renderer, oldr, oldg, oldb, olda);
}

}
