#include "png.hpp"

#include <cstdlib> // abs

#include "crc32.hpp"
#include "deflate.hpp"
#include "MemoryRefReader.hpp"
#include "Writer.hpp"

NAMESPACE_SOUP
{
	// h/t https://www.nayuki.io/page/tiny-png-output
	void png_write(Writer& w, uint_fast8_t channels, uint32_t width, uint32_t height, const uint8_t pixels[], uint_fast8_t compression_level)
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

	// To print such a value: std::cout << (char)(val >> 24) << (char)(val >> 16) << (char)(val >> 8) << (char)val;
	#define TEXT2DWORD(str) (((uint32_t)str[0] << 24) | ((uint32_t)str[1] << 16) | ((uint32_t)str[2] << 8) | str[3])

	[[nodiscard]] static uint32_t png_read_chunk(Reader& r, std::string& data) noexcept
	{
		uint32_t length, type_be, crc;
		r.u32_be(length);
		r.raw(&type_be, 4);
		r.str(length, data);
		r.u32_be(crc);
		uint32_t chk = crc32::hash((const uint8_t*)&type_be, 4);
		chk = crc32::hash((const uint8_t*)data.data(), data.size(), chk);
		SOUP_RETHROW_FALSE(chk == crc);
		return Endianness::toBig(type_be); // big endian to native endian
	}

	// Paeth predictor from the PNG spec
	[[nodiscard]] static uint8_t png_paeth(uint8_t a, uint8_t b, uint8_t c) noexcept
	{
		const int p = (int)a + (int)b - (int)c;
		const int pa = std::abs(p - (int)a);
		const int pb = std::abs(p - (int)b);
		const int pc = std::abs(p - (int)c);
		if (pa <= pb && pa <= pc) return a;
		if (pb <= pc) return b;
		return c;
	}

	// Reverses PNG scanline filtering in place. Each line is: [filter byte][line_bytes of data].
	[[nodiscard]] static bool png_unfilter(uint8_t* data, uint32_t height, size_t line_bytes, size_t bpp) SOUP_EXCAL
	{
		const size_t stride = line_bytes + 1;
		const std::vector<uint8_t> zero_row(line_bytes, 0); // "previous row" for y == 0

		for (uint32_t y = 0; y != height; ++y)
		{
			uint8_t* const line = data + static_cast<size_t>(y) * stride;
			const uint8_t type = line[0];
			uint8_t* const cur = line + 1;
			const uint8_t* const prev = (y == 0) ? zero_row.data() : (line - stride + 1);

			switch (type)
			{
			case 0: // None
				break;

			case 1: // Sub
				for (size_t i = bpp; i != line_bytes; ++i)
				{
					cur[i] = static_cast<uint8_t>(cur[i] + cur[i - bpp]);
				}
				break;

			case 2: // Up
				for (size_t i = 0; i != line_bytes; ++i)
				{
					cur[i] = static_cast<uint8_t>(cur[i] + prev[i]);
				}
				break;

			case 3: // Average
				for (size_t i = 0; i != line_bytes; ++i)
				{
					const unsigned a = (i >= bpp) ? cur[i - bpp] : 0;
					const unsigned b = prev[i];
					cur[i] = static_cast<uint8_t>(cur[i] + ((a + b) >> 1));
				}
				break;

			case 4: // Paeth
				for (size_t i = 0; i != line_bytes; ++i)
				{
					const uint8_t a = (i >= bpp) ? cur[i - bpp] : 0;
					const uint8_t b = prev[i];
					const uint8_t c = (i >= bpp) ? prev[i - bpp] : 0;
					cur[i] = static_cast<uint8_t>(cur[i] + png_paeth(a, b, c));
				}
				break;

			default:
				return false;
			}
		}
		return true;
	}

	bool png_read_header(Reader& r, uint_fast8_t& channels, uint32_t& width, uint32_t& height) SOUP_EXCAL
	{
		const uint8_t expected_header[] = { 0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A };
		uint8_t header[sizeof(expected_header)];
		SOUP_RETHROW_FALSE(r.raw(header, sizeof(header)));
		SOUP_RETHROW_FALSE(memcmp(header, expected_header, sizeof(header)) == 0);
		std::string ihdr;
		SOUP_RETHROW_FALSE(png_read_chunk(r, ihdr) == TEXT2DWORD("IHDR"));
		uint8_t color_type;
		{
			MemoryRefReader r(ihdr);
			r.u32_be(width);
			r.u32_be(height);
			uint8_t tmp;
			SOUP_RETHROW_FALSE(r.u8(tmp) && tmp == 8); // bits per pixel
			r.u8(color_type);
			SOUP_RETHROW_FALSE(r.u8(tmp) && tmp == 0);
			SOUP_RETHROW_FALSE(r.u8(tmp) && tmp == 0);
			SOUP_RETHROW_FALSE(r.u8(tmp) && tmp == 0);
		}
		SOUP_RETHROW_FALSE(color_type == 2 || color_type == 3 || color_type == 6);
		channels = (color_type == 6 ? 4 : 3);
		return true;
	}

	bool png_read_pixels(Reader& r, uint_fast8_t channels, uint32_t width, uint32_t height, uint8_t pixels[]) SOUP_EXCAL
	{
		std::string palette;
		std::string idat;
		while (r.hasMore())
		{
			std::string data;
			switch (png_read_chunk(r, data))
			{
			case TEXT2DWORD("PLTE"):
				palette = std::move(data);
				break;

			case TEXT2DWORD("IDAT"):
				if (idat.empty())
				{
					idat = std::move(data);
				}
				else
				{
					idat.append(data);
				}
				break;

			case TEXT2DWORD("IEND"): {
				const size_t bytes_per_pixel = palette.empty() ? channels : 1;
				const uint64_t line_size = width * bytes_per_pixel + 1;
				const uint64_t uncompressed_size = line_size * height;
				SOUP_RETHROW_FALSE(uncompressed_size <= static_cast<uint32_t>(INT32_MAX)); // Image too large?
				{
					auto res = deflate::decompress(idat, uncompressed_size);
					SOUP_RETHROW_FALSE(res.checksum_state == deflate::CHKSUM_PASS); // checksum must be present with zlib wrapping
					data = std::move(res.decompressed);
				}
				SOUP_RETHROW_FALSE(data.size() == uncompressed_size);
				const size_t line_bytes = static_cast<size_t>(width) * bytes_per_pixel;
				SOUP_RETHROW_FALSE(png_unfilter((uint8_t*)data.data(), height, line_bytes, bytes_per_pixel));
				if (palette.empty())
				{
					for (uint32_t y = 0; y != height; ++y)
					{
						memcpy(&pixels[y * line_bytes], data.data() + 1 + (y * line_size), line_bytes);
					}
				}
				else
				{
					for (uint32_t y = 0; y != height; ++y)
					{
						for (uint32_t x = 0; x != width; ++x)
						{
							const uint_fast16_t idx = static_cast<uint_fast16_t>(static_cast<uint8_t>(data[1 + x + (y * line_size)])) * channels;
							SOUP_RETHROW_FALSE(idx < palette.size());
							memcpy(&pixels[((size_t)y * width + x) * channels], palette.data() + idx, channels);
						}
					}
				}
				return true;
			}

			case 0: // Checksum mismatch?
				[[fallthrough]];
			case TEXT2DWORD("IHDR"): // Header again???
				return false;
			}
		}
		return false;
	}
}