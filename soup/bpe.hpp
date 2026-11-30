#pragma once

#include "base.hpp"
#include "fwd.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

//#include "Regex.hpp"

NAMESPACE_SOUP
{
	struct bpe
	{
		struct Encoder;

		[[nodiscard]] static Encoder loadEncoding(Reader& r) SOUP_EXCAL;

		struct Encoder
		{
			//Regex r;
			std::unordered_map<uint64_t, uint32_t> map;

			/*Encoder(const std::string& rs)
				: r(rs, RE_UNICODE)
			{
			}*/

			std::vector<uint32_t> encodeText(const char* str, size_t len) const;
			std::vector<uint32_t> encodeText(const std::string& str) const { return encodeText(str.data(), str.size()); }

			void encodeToken(std::vector<uint32_t>& out, const char* str, size_t len) const;

			void bytePairMerge(std::vector<uint32_t>& out, const char* str, size_t len) const;
		};
	};
}
