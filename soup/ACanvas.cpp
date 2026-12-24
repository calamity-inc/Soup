#include "ACanvas.hpp"

#include "alloc.hpp"
#include "Endian.hpp"
#include "png.hpp"
#include "StringWriter.hpp"

NAMESPACE_SOUP
{
	ACanvas ACanvas::fromPng(Reader& r) SOUP_EXCAL
	{
		uint_fast8_t channels;
		uint32_t width, height;
		SOUP_RETHROW_FALSE(png_read_header(r, channels, width, height));
		SOUP_IF_LIKELY (channels == 4)
		{
			ACanvas c(width, height);
			SOUP_RETHROW_FALSE(png_read_pixels(r, channels, width, height, reinterpret_cast<uint8_t*>(c.pixels.data())));
			return c;
		}
		SOUP_RETHROW_FALSE(channels == 3);
		auto data = (uint8_t*)soup::malloc(width * height * channels);
		SOUP_IF_UNLIKELY (!png_read_pixels(r, channels, width, height, data))
		{
			soup::free(data);
			return {};
		}
		ACanvas c(width, height);
		for (uint64_t i = 0; i != static_cast<uint64_t>(width) * height; ++i)
		{
			c.pixels[i].r = data[i * channels + 0];
			c.pixels[i].g = data[i * channels + 1];
			c.pixels[i].b = data[i * channels + 2];
			c.pixels[i].a = 255;
		}
		soup::free(data);
		return c;
	}

	std::string ACanvas::toPng(uint_fast8_t compression_level) const
	{
		StringWriter sw;
		toPng(sw, compression_level);
		return sw.data;
	}

	void ACanvas::toPng(Writer& w, uint_fast8_t compression_level) const
	{
		png_write(w, 4, width, height, reinterpret_cast<const uint8_t*>(pixels.data()), compression_level);
	}

	std::string ACanvas::toPam() const
	{
		std::string str = "P7\nWIDTH ";
		str.append(std::to_string(width));
		str.append("\nHEIGHT ").append(std::to_string(height));
		str.append("\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n");
		str.reserve(str.size() + (width * height * 4));
		for (const auto& p : pixels)
		{
			const uint32_t val = Endianness::toBig(p.toInt());
			str.append((const char*)&val, 4);
		}
		return str;
	}
}
