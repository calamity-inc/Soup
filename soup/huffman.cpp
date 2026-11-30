#include "huffman.hpp"

#include "bitutil.hpp"

NAMESPACE_SOUP
{
	void huffman::codes(uint16_t codes[], const uint8_t lengths[], uint_fast16_t num_symbols) noexcept
	{
		constexpr uint_fast16_t MAX_LENGTH = 15;

		uint_fast16_t bl_count[MAX_LENGTH + 1] = {};
		uint16_t next_code[MAX_LENGTH + 2] = {};

		// Step 1: count the number of codes for each code length.
		for (uint_fast16_t i = 0; i != num_symbols; ++i)
		{
			const uint8_t len = lengths[i];
			if (len <= MAX_LENGTH)
			{
				bl_count[len]++;
			}
		}
		bl_count[0] = 0;

		// Step 2: find the numerical value of the smallest code for each length.
		{
			uint16_t code = 0;
			for (uint_fast16_t length = 1; length <= MAX_LENGTH; length++)
			{
				code = (code + bl_count[length - 1]) << 1;
				next_code[length] = code;
			}
		}

		// Step 3: assign consecutive values to all symbols of the same length, in symbol order.
		for (uint_fast16_t i = 0; i != num_symbols; ++i)
		{
			const uint8_t len = lengths[i];
			if (len != 0 && len <= MAX_LENGTH)
			{
				codes[i] = bitutil::reverse(next_code[len]++, len);
			}
			else
			{
				codes[i] = 0;
			}
		}
	}
}
