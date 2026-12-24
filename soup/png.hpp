#pragma once

#include <cstdint>

#include "base.hpp"
#include "fwd.hpp"

NAMESPACE_SOUP
{
	void png_write(Writer& w, uint_fast8_t channels/*3..4*/, uint32_t width, uint32_t height, const uint8_t pixels[/*channels * width * height*/], uint_fast8_t compression_level/*0..9*/ = 6);
	[[nodiscard]] bool png_read_header(Reader& r, uint_fast8_t& channels, uint32_t& width, uint32_t& height) SOUP_EXCAL;
	[[nodiscard]] bool png_read_pixels(Reader& r, uint_fast8_t channels, uint32_t width, uint32_t height, uint8_t pixels[/*channels * width * height*/]) SOUP_EXCAL;
}
