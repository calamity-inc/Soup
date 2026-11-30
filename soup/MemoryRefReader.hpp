#pragma once

#include "Reader.hpp"

#include <cstring> // memcpy

#include "type_traits.hpp"

NAMESPACE_SOUP
{
	class MemoryRefReader final : public Reader
	{
	public:
		const uint8_t* data;
		size_t size;
		size_t offset = 0;

		explicit MemoryRefReader() noexcept
			: MemoryRefReader(nullptr, 0)
		{
		}

		MemoryRefReader(const void* data, size_t size) noexcept
			: Reader(), data(reinterpret_cast<const uint8_t*>(data)), size(size)
		{
		}

		template <typename T, SOUP_RESTRICT(!std::is_pointer_v<T>)>
		MemoryRefReader(const T& t) noexcept
			: MemoryRefReader(t.data(), t.size())
		{
		}

		~MemoryRefReader() final = default;

		void setData(const void* data, size_t size) noexcept
		{
			this->data = reinterpret_cast<const uint8_t*>(data);
			this->size = size;
			this->offset = 0;
		}

		template <typename T, SOUP_RESTRICT(!std::is_pointer_v<T>)>
		void operator =(const T& t) noexcept
		{
			setData(t.data(), t.size());
		}

		bool hasMore() noexcept final
		{
			return offset != size;
		}

		bool raw(void* data, size_t size) noexcept final
		{
			SOUP_RETHROW_FALSE(this->offset + size <= this->size);
			memcpy(reinterpret_cast<char*>(data), this->data + this->offset, size);
			this->offset += size;
			return true;
		}

		[[nodiscard]] std::streamoff getPosition() noexcept final
		{
			return offset;
		}

		void seek(std::streamoff pos) noexcept final
		{
			offset = pos;
		}

		void seekEnd() noexcept final
		{
			offset = size;
		}

		[[nodiscard]] const void* getMemoryView(size_t size) const noexcept final
		{
			SOUP_IF_LIKELY (this->offset + size <= this->size)
			{
				return this->data + this->offset;
			}
			return nullptr;
		}

		// Forcefully devirtualize and inline some primitives

		bool u8(uint8_t& v) noexcept
		{
			return primitive<uint8_t, true>(v);
		}

		bool u16_be(uint16_t& v) noexcept
		{
			return primitive<uint16_t, ENDIAN_NATIVE == ENDIAN_BIG>(v);
		}

		bool u16_le(uint16_t& v) noexcept
		{
			return primitive<uint16_t, ENDIAN_NATIVE == ENDIAN_LITTLE>(v);
		}

		bool u32_be(uint32_t& v) noexcept
		{
			return primitive<uint32_t, ENDIAN_NATIVE == ENDIAN_BIG>(v);
		}

		bool u32_le(uint32_t& v) noexcept
		{
			return primitive<uint32_t, ENDIAN_NATIVE == ENDIAN_LITTLE>(v);
		}

		bool u64_be(uint64_t& v) noexcept
		{
			return primitive<uint64_t, ENDIAN_NATIVE == ENDIAN_BIG>(v);
		}

		bool u64_le(uint64_t& v) noexcept
		{
			return primitive<uint64_t, ENDIAN_NATIVE == ENDIAN_LITTLE>(v);
		}

	private:
		template <typename T, bool native_endianness>
		[[nodiscard]] bool primitive(T& v) noexcept
		{
			SOUP_RETHROW_FALSE(this->offset + sizeof(T) <= this->size);
			v = *reinterpret_cast<const T*>(this->data + this->offset);
			this->offset += sizeof(T);
			if constexpr (!native_endianness)
			{
				v = Endianness::invert(v);
			}
			return true;
		}
	};
}
