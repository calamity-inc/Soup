#include "ACanvas.hpp"

#include "Endian.hpp"
#include "png.hpp"
#include "StringWriter.hpp"

NAMESPACE_SOUP
{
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
}
