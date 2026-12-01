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
		struct Decoder;

		[[nodiscard]] static std::pair<Encoder, Decoder> load(Reader& r) SOUP_EXCAL;
		[[nodiscard]] static Encoder loadEncoding(Reader& r) SOUP_EXCAL;
		[[nodiscard]] static Decoder loadDecoding(Reader& r) SOUP_EXCAL;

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

		struct Decoder
		{
			std::unordered_map<uint32_t, std::string> map;

			[[nodiscard]] std::string decodeText(const std::vector<uint32_t>& tokens) const;

			[[nodiscard]] const std::string& decodeToken(uint32_t t) const { return map.at(t); }
		};
	};
}
