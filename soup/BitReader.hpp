#pragma once

#include "BitReaderBase.hpp"
#include "Reader.hpp"

NAMESPACE_SOUP
{
	class BitReader : public BitReaderBase<BitReader>
	{
	public:
		Reader* r;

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

		[[nodiscard]] size_t getBitPosition() const noexcept
		{
			return r->getPosition() * 8 - buffer_size;
		}

		void finishByte() noexcept
		{
			const auto buffered_bytes = buffer_size / 8;
			buffer_data = 0;
			buffer_size = 0;
			getStream().seek(getStream().getPosition() - buffered_bytes);
		}

		bool _refill() noexcept
		{
			uint8_t byte;
			SOUP_RETHROW_FALSE(r->u8(byte));
			buffer_data |= (static_cast<uint32_t>(byte) << buffer_size);
			buffer_size += 8;
			return true;
		}
	};
}
