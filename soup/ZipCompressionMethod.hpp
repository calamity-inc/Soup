#pragma once

#include "base.hpp"

#include <cstdint>

NAMESPACE_SOUP
{
	enum ZipCompressionMethod : uint16_t
	{
		ZCM_STORE = 0,
		ZCM_DEFLATE = 8,
		ZCM_DEFLATE64 = 9,
		ZCM_BZIP2 = 12,
		ZCM_LZMA = 14,
		ZCM_ZSTD = 93,
		ZCM_MP3 = 94,
		ZCM_XZ = 94,
		ZCM_JPEG = 96,
		ZCM_WAVPACK = 97,
		ZCM_PPMD = 98,
		ZCM_WINZIP_AES = 99,
	};
}
