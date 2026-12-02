#pragma once

#include "MemoryRefReader.hpp"

#include "filesystem.hpp"

NAMESPACE_SOUP
{
	struct MemoryMappedFileReader final : public MemoryRefReader
	{
		MemoryMappedFileReader(const std::filesystem::path& path)
		{
			this->data = (const uint8_t*)filesystem::createFileMapping(path, this->size);
		}

		~MemoryMappedFileReader() final
		{
			filesystem::destroyFileMapping(this->data, this->size);
		}
	};
}
