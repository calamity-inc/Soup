#pragma once

#include <cstdint>

#include "Reader.hpp"

NAMESPACE_SOUP
{
	class BitReader
	{
	public:
		Reader* r;
		uint32_t buffer_data = 0;
		uint8_t buffer_size = 0;

		BitReader(Reader* r)
			: r(r)
		{
		}

		[[nodiscard]] Reader& getStream() const noexcept
		{
			return *r;
		}

		[[nodiscard]] constexpr bool isByteAligned() const noexcept
		{
			return (buffer_size % 8) == 0;
		}

		[[nodiscard]] bool hasMore() const noexcept
		{
			return buffer_size != 0 || getStream().hasMore();
		}

		void finishByte() noexcept
		{
			const auto remaining_bits = buffer_size % 8;
			buffer_size -= remaining_bits;

			const auto buffered_bytes = buffer_size / 8;
			getStream().seek(getStream().getPosition() - buffered_bytes);
		}

	protected:
		bool refill() noexcept
		{
			uint8_t byte;
			SOUP_RETHROW_FALSE(r->u8(byte));
			buffer_data |= (static_cast<uint32_t>(byte) << buffer_size);
			buffer_size += 8;
			return true;
		}

	public:
		bool b(bool& out) noexcept
		{
			if (buffer_size == 0)
			{
				SOUP_RETHROW_FALSE(refill());
			}
			out = buffer_data & 1;
			buffer_data >>= 1;
			buffer_size -= 1;
			return true;
		}

		bool u8(uint8_t bits, uint8_t& out) noexcept
		{
			SOUP_ASSUME(bits <= 8);
			if (buffer_size < bits)
			{
				SOUP_RETHROW_FALSE(refill());
			}
			out = buffer_data & ((1 << bits) - 1);
			buffer_data >>= bits;
			buffer_size -= bits;
			return true;
		}

		template <typename T>
		bool t(uint8_t bits, T& out) noexcept
		{
			uint8_t i = 0;
			out = 0;
			uint8_t tmp;
			while (bits > 8)
			{
				SOUP_RETHROW_FALSE(u8(8, tmp));
				out |= (tmp << i);
				i += 8;
				bits -= 8;
			}
			SOUP_RETHROW_FALSE(u8(bits, tmp));
			out |= (tmp << i);
			return true;
		}

		[[nodiscard]] uint16_t peek16() noexcept
		{
			while (buffer_size < 16 && refill());
			return buffer_data & 0xffff;
		}

		void discardPeeked(uint8_t bits) noexcept
		{
			SOUP_ASSUME(bits >= buffer_size);
			buffer_data >>= bits;
			buffer_size -= bits;
		}
	};
}
