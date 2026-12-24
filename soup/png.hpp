#pragma once

#include "crc32.hpp"
#include "deflate.hpp"
#include "Writer.hpp"

NAMESPACE_SOUP
{
	// h/t https://www.nayuki.io/page/tiny-png-output
	inline void png_write(Writer& w, uint_fast8_t channels, uint32_t width, uint32_t height, const uint8_t pixels[/*channels * width * height*/], uint_fast8_t compression_level/*0..9*/ = 6)
	{
		SOUP_ASSUME(channels == 3 || channels == 4);

		// Write PNG signature and IHDR chunk (33 bytes long)
		uint8_t header[] = {
			// PNG header
			0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A,
			// IHDR chunk
			0x00, 0x00, 0x00, 0x0D, // data length
			'I', 'H', 'D', 'R',
			0, 0, 0, 0,  // 'width' placeholder
			0, 0, 0, 0,  // 'height' placeholder
			8, // bit depth (8 bits per palette index)
			(uint8_t)(channels == 4 ? 6 : 2), // color type (https://en.wikipedia.org/wiki/PNG#Pixel_format)
			0, // compression method (must be 0 for zlib)
			0, // filter method(?)
			0, // interlace method (0 = no interlace, 1 = Adam7)
			0, 0, 0, 0,  // IHDR CRC-32 placeholder
		};
		*reinterpret_cast<uint32_t*>(&header[16]) = Endianness::toBig(width);
		*reinterpret_cast<uint32_t*>(&header[20]) = Endianness::toBig(height);
		*reinterpret_cast<uint32_t*>(&header[29]) = Endianness::toBig(crc32::hash(&header[12], 17)); // CRC32 of the chunk's type + data (but not length)
		w.raw(header, sizeof(header));

		const uint64_t lineSize = static_cast<uint64_t>(width) * channels + 1;
		const uint64_t uncompSz = lineSize * height;
		SOUP_ASSERT(uncompSz <= static_cast<uint32_t>(INT32_MAX)); // Image too large?

		const size_t lineBytes = static_cast<size_t>(width) * channels;
		std::string compressed;
		{
			std::string raw;
			raw.reserve(static_cast<size_t>(uncompSz));
			for (uint32_t y = 0; y != height; ++y)
			{
				raw.push_back(0); // Filter type 0 (None)
				raw.append(reinterpret_cast<const char*>(pixels) + (y * lineBytes), lineBytes);
			}
			compressed = deflate::compress(raw.data(), raw.size(), compression_level, deflate::WT_ZLIB);
		}

		SOUP_ASSERT(compressed.size() <= static_cast<size_t>(INT32_MAX)); // Compressed image too large for a PNG chunk?

		// IDAT chunk: length, type, data, CRC-32 (over type + data)
		uint8_t idatLen[4];
		*reinterpret_cast<uint32_t*>(&idatLen[0]) = Endianness::toBig(static_cast<uint32_t>(compressed.size()));
		w.raw(idatLen, 4);

		uint8_t idatType[4] = { 'I', 'D', 'A', 'T' };
		w.raw(idatType, 4);

		w.raw(compressed.data(), compressed.size());

		uint32_t crc = crc32::hash(idatType, sizeof(idatType));
		crc = crc32::hash(reinterpret_cast<const uint8_t*>(compressed.data()), compressed.size(), crc);
		uint8_t idatCrc[4];
		*reinterpret_cast<uint32_t*>(&idatCrc[0]) = Endianness::toBig(crc);
		w.raw(idatCrc, 4);

		// IEND chunk
		uint8_t iend[] = {
			0x00, 0x00, 0x00, 0x00, // data length
			'I', 'E', 'N', 'D', // type
			0xAE, 0x42, 0x60, 0x82, // crc
		};
		w.raw(iend, sizeof(iend));
	}
}
