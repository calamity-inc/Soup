#include "bpe.hpp"

//#include <iostream>

#include "fnv.hpp"
#include "Reader.hpp"
#include "string.hpp"

NAMESPACE_SOUP
{
	std::pair<bpe::Encoder, bpe::Decoder> bpe::load(Reader& r) SOUP_EXCAL
	{
		uint32_t regex_len;
		r.u32_le(regex_len);
		r.skip(regex_len);
		std::pair<bpe::Encoder, bpe::Decoder> p;
		while (r.hasMore())
		{
			uint32_t rank;
			r.u32_le(rank);
			std::string& str = p.second.map.emplace(rank, std::string{}).first->second;
			r.str_lp<u8_t>(str);
			p.first.map.emplace(fnv1a_64(str), rank);
		}
		return p;
	}

	bpe::Encoder bpe::loadEncoding(Reader& r) SOUP_EXCAL
	{
		// Soup doesn't understand \p{...}
		uint32_t regex_len;
		r.u32_le(regex_len);
		r.skip(regex_len);
		/*std::string rs;
		r.str_lp<u32_le_t>(rs);*/
		//std::cout << "regex = /" << rs << "/ug\n";
		bpe::Encoder e/*(rs)*/;
		while (r.hasMore())
		{
			uint32_t rank;
			r.u32_le(rank);
			std::string str;
			r.str_lp<u8_t>(str);
			e.map.emplace(fnv1a_64(str), rank);
		}
		return e;
	}

	bpe::Decoder bpe::loadDecoding(Reader& r) SOUP_EXCAL
	{
		uint32_t regex_len;
		r.u32_le(regex_len);
		r.skip(regex_len);
		bpe::Decoder d;
		while (r.hasMore())
		{
			uint32_t rank;
			r.u32_le(rank);
			r.str_lp<u8_t>(d.map.emplace(rank, std::string{}).first->second);
		}
		return d;
	}

	std::vector<uint32_t> bpe::Encoder::encodeText(const char* str, size_t len) const SOUP_EXCAL
	{
		/*size_t off = 0;
		for (RegexMatchResult res; (res = this->r.match(str + off, str + len)).isSuccess(); )
		{
			const size_t match_begin_offset = (res.groups.at(0).value().begin - str);
			const size_t match_end_offset = (res.groups.at(0).value().end - str);
			std::cout << "match " << std::string(str + off, match_begin_offset - off) << "\n";
			off = match_end_offset;
		}*/
		std::vector<uint32_t> vec;
		size_t i = 0;
		size_t j = 0;
		for (; i != len; ++i)
		{
			if (i != j && string::isSpace(str[i]))
			{
				encodeToken(vec, str + j, i - j);
				j = i;
			}
		}
		if (j != i)
		{
			encodeToken(vec, str + j, i - j);
		}
		return vec;
	}

	void bpe::Encoder::encodeToken(std::vector<uint32_t>& out, const char* str, size_t len) const
	{
		//std::cout << "match " << std::string(str, len) << "\n";
		bytePairMerge(out, str, len);
	}

	void bpe::Encoder::bytePairMerge(std::vector<uint32_t>& out, const char* str, size_t len) const
	{
		/*if (len == 1)
		{
			return map.at(fnv1a_64(str, len));
		}*/
		std::vector<std::pair<const char*, size_t>> parts;
		parts.reserve(len);
		for (size_t i = 0; i != len; ++i)
		{
			parts.emplace_back(str + i, 1);
		}
		while (parts.size() > 1)
		{
			uint32_t best_rank = -1;
			uint32_t best_i;
			for (size_t i = 0; i != parts.size() - 1; ++i)
			{
				const auto slice_k = fnv1a_64(parts[i].first, parts[i].second + parts[i + 1].second);
				if (auto e = map.find(slice_k); e != map.end())
				{
					if (e->second < best_rank)
					{
						best_rank = e->second;
						best_i = i;
					}
				}
			}
			if (best_rank == -1)
			{
				break;
			}
			parts[best_i].second += parts[best_i + 1].second;
			parts.erase(parts.begin() + best_i + 1);
		}
		for (const auto& part : parts)
		{
			out.emplace_back(map.at(fnv1a_64(part.first, part.second)));
		}
	}

	std::string bpe::Decoder::decodeText(const std::vector<uint32_t>& tokens) const
	{
		std::string out;
		for (const auto& t : tokens)
		{
			out.append(decodeToken(t));
		}
		return out;
	}
}
