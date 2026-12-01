#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "base.hpp"
#include "BitWriter.hpp"
#include "huffman.hpp"
#include "MemoryBitReader.hpp"
#include "StringWriter.hpp"
#include "utility.hpp"

NAMESPACE_SOUP
{
	// "trip" is the result of lots of experimentation on making a prediction-based compression algorithm.
	// While I ended up scrapping the original trip algorithm, the basic idea of 2 contexts remains,
	// just instead of trigram -> next byte and byte -> next byte predictors, it's now a token -> next token predictor, plus a token predictor.
	// The problem I had with the original trip algorithm was that it would never beat deflate,
	// and I think at least part of the problem is that it produced outputs with relatively low entropy,
	// e.g. even if you predict alg->o->r->i->t->h->m at 1 bit per hit, that's still 6 identical bits in a row.
	// The instruction bitstream could be RLE-coded, but it wouldn't improve it to the point of beating deflate. Ultimately, it needed a better predictor.
	// Now, I am kinda cheating a little by outsourcing to BPE tokenisation but it does have very nice properties like:
	// - more frequent tokens being smaller integers 
	// - providing far more useful points to predict from and to (for English text, at least)
	// There's still a few problems with this (which is why it's only a header file):
	// - Slow processing that makes big inputs undesirable (I was too lazy to optimise it)
	// - Output is still marginally smaller when RLE-coded (I was too lazy to implement an RLE decoder)

	/* ttp (token trip) encoder & decoder */

	// Example usage:
	//	 FileReader r(R"(...\o200k_base.bin)");
	//	 auto [e, d] = bpe::load(r);
	//	 std::string in = "Replace me :)";
	//	 std::cout << "#in = " << in.size() << "\n";
	//	 std::cout << "#deflated = " << deflate::compress(in, 9).size() << "\n";
	//	 const auto tokens = e.encodeText(in);
	//	 /*for (const auto& t : tokens)
	//	 {
	//	 	std::cout << t << ",";
	//	 }
	//	 std::cout << "\n";*/
	//	 auto out = tp_encode_tokens(tokens);
	//	 //out = run_length_encode_bits(out);
	//	 std::cout << "#out = " << out.size() << "\n";
	//	 std::cout << "out = " << string::bin2hex(out) << "\n";
	//	 const auto decoded_tokens = tp_decode_tokens(out);
	//	 /*for (const auto& t : decoded_tokens)
	//	 {
	//	 	std::cout << t << ",";
	//	 }
	//	 std::cout << "\n";*/
	//	 std::cout << d.decodeText(decoded_tokens);

	struct ttpContext
	{
		std::vector<uint32_t> tokens;
		std::vector<size_t> frequencies;

		ttpContext(uint32_t t) SOUP_EXCAL
		{
			tokens.emplace_back(-1); frequencies.emplace_back(1);
			tokens.emplace_back(t); frequencies.emplace_back(1);
		}

		[[nodiscard]] uint32_t getSymbol(uint32_t tok) const noexcept
		{
			if (auto e = std::find(tokens.begin(), tokens.end(), tok); e != tokens.end())
			{
				return static_cast<uint32_t>(std::distance(tokens.begin(), e));
			}
			return 0;
		}

		void seenTokenSym(uint32_t sym) noexcept
		{
			++frequencies[sym];
		}

		void miss(uint32_t tok) SOUP_EXCAL
		{
			++frequencies[0];
			tokens.emplace_back(tok); frequencies.emplace_back(1);
		}

		[[nodiscard]] std::pair<uint8_t, uint32_t> getCode(uint32_t sym) const
		{
			const auto size = tokens.size();
			std::vector<uint8_t> lengths(size);
			huffman::lengths(lengths.data(), frequencies.data(), size, 15);
			std::vector<uint16_t> codes(size);
			huffman::codes(codes.data(), lengths.data(), size);
			//std::cout << "huffman: " << sym << " -> " << codes[sym] << ", " << (int)lengths[sym] << "\n";
			return { lengths[sym], codes[sym] };
		}

		[[nodiscard]] uint32_t decode(MemoryBitReader& br) const
		{
			const auto size = tokens.size();
			std::vector<uint8_t> lengths(size);
			huffman::lengths(lengths.data(), frequencies.data(), size, 15);
			std::vector<unsigned int> rev_sym_table(size * 2);
			huffman::Decoder dec;
			SOUP_ASSERT(dec.prepareTable(rev_sym_table.data(), size, size, lengths.data()));
			SOUP_ASSERT(dec.finaliseTable(rev_sym_table.data()));
			/*const auto word = br.peek16();
			const auto prev = br.getBitPosition();*/
			const uint32_t sym = dec.readValue(rev_sym_table.data(), br);
			/*const auto length = br.getBitPosition() - prev;
			const auto code = (word & ((1 << length) - 1));
			std::cout << "huffman: " << code << ", " << length << " -> " << sym << "\n";*/
			return sym;
		}

		[[nodiscard]] uint32_t getToken(uint32_t sym) const
		{
			return tokens[sym];
		}
	};

	inline void encode_token(BitWriter& bw, uint32_t t)
	{
		do
		{
			bw.t(8, t);
			t >>= 8;
			if (t == 0)
			{
				bw.b(false);
				break;
			}
			t -= 1;
			bw.b(true);
		} while (true);
	}

	[[nodiscard]] inline uint32_t decode_token(MemoryBitReader& br)
	{
		uint32_t v;
		br.t(8, v);
		uint32_t shift = 8;
		for (bool has_more; has_more = false, br.b(has_more), has_more; )
		{
			uint8_t byte = 0;
			br.u8(8, byte);
			v += ((static_cast<uint32_t>(byte) + 1) << shift);
			shift += 8;
		}
		return v;
	}

	[[nodiscard]] inline std::string tp_encode_tokens(const std::vector<uint32_t>& tokens)
	{
		StringWriter sw;
		BitWriter bw(&sw);

		encode_token(bw, tokens.size());
		if (!tokens.empty())
		{
			encode_token(bw, tokens[0]);

			ttpContext ctx0(tokens[0]);
			std::unordered_map<uint32_t, ttpContext> ctxmap;

			for (size_t i = 1; i != tokens.size(); ++i)
			{
				if (auto e = ctxmap.find(tokens[i - 1]); e != ctxmap.end())
				{
					ttpContext* ctx1 = &e->second;
					const auto sym = ctx1->getSymbol(tokens[i]);
					const auto [length, code] = ctx1->getCode(sym);
					bw.t(length, code);
					if (sym != 0)
					{
						ctx1->seenTokenSym(sym);
						//std::cout << tokens[i - 1] << " -> " << tokens[i] << ": predicted; " << (int)length << " bit(s)\n";
						continue;
					}
					ctx1->miss(tokens[i]);
					//std::cout << tokens[i - 1] << " -> " << tokens[i] << ": miss; " << (int)length << " bit(s)\n";
				}
				else
				{
					//std::cout << tokens[i - 1] << " -> " << tokens[i] << ": init context\n";
					ctxmap.emplace(tokens[i - 1], tokens[i]);
				}

				const auto sym = ctx0.getSymbol(tokens[i]);
				const auto [length, code] = ctx0.getCode(sym);
				bw.t(length, code);
				if (sym != 0)
				{
					ctx0.seenTokenSym(sym);
					//std::cout << tokens[i] << ": predicted; " << (int)length << " bit(s)\n";
					continue;
				}
				ctx0.miss(tokens[i]);
				//std::cout << tokens[i] << ": miss; " << (int)length << " bit(s)\n";

				//std::cout << "emit " << tokens[i] << "\n";
				encode_token(bw, tokens[i]);
			}
			bw.finishByte();
		}
		SOUP_MOVE_RETURN(sw.data);
	}

	[[nodiscard]] inline std::vector<uint32_t> tp_decode_tokens(const std::string& data)
	{
		MemoryBitReader br(data);
		const auto num_tokens = decode_token(br);
		std::vector<uint32_t> tokens;
		if (num_tokens != 0)
		{
			tokens.reserve(num_tokens);
			tokens.emplace_back(decode_token(br));

			ttpContext ctx0(tokens[0]);
			std::unordered_map<uint32_t, ttpContext> ctxmap;
			ttpContext* ctx1;

			for (size_t i = 1; i != num_tokens; ++i)
			{
				if (auto e = ctxmap.find(tokens[i - 1]); e != ctxmap.end())
				{
					ctx1 = &e->second;
					if (const uint32_t sym = ctx1->decode(br); sym != 0)
					{
						ctx1->seenTokenSym(sym);
						tokens.emplace_back(ctx1->getToken(sym));
						//std::cout << tokens[i - 1] << " -> " << tokens[i] << ": predicted\n";
						continue;
					}
				}
				else
				{
					ctx1 = nullptr;
				}

				if (const uint32_t sym = ctx0.decode(br); sym != 0)
				{
					ctx0.seenTokenSym(sym);
					tokens.emplace_back(ctx0.getToken(sym));
					//std::cout << tokens[i] << ": predicted\n";
				}
				else
				{
					tokens.emplace_back(decode_token(br));
					ctx0.miss(tokens[i]);
					//std::cout << tokens[i] << ": miss\n";
				}

				if (ctx1)
				{
					ctx1->miss(tokens[i]);
					//std::cout << tokens[i - 1] << " -> " << tokens[i] << ": miss\n";
				}
				else
				{
					ctxmap.emplace(tokens[i - 1], tokens[i]);
					//std::cout << tokens[i - 1] << " -> " << tokens[i] << ": init context\n";
				}
			}
		}
		return tokens;
	}

	/* Run-length encoder */

	struct RleWriter
	{
		static constexpr uint8_t MAX_RUN = 0xff;

		std::vector<uint8_t> data;
		bool prev = false;
		uint64_t run = 0;

		void b(bool val) SOUP_EXCAL
		{
			if (val == prev)
			{
				SOUP_IF_LIKELY(run != MAX_RUN)
				{
					++run;
				}
			else
			{
				data.emplace_back(MAX_RUN);
				data.emplace_back(0);
				run = 1;
			}
			}
			else
			{
				flush();
				prev = val;
				run = 1;
			}
		}

		void u8(uint8_t bits, uint8_t val) SOUP_EXCAL
		{
			return t<uint8_t>(bits, val);
		}

		template <typename T>
		void t(uint8_t bits, T val) SOUP_EXCAL
		{
			for (uint8_t i = 0; i != bits; ++i)
			{
				b((val >> i) & 1);
			}
		}

		void flush() SOUP_EXCAL
		{
			data.emplace_back(run);
		}

		void finalise() SOUP_EXCAL
		{
			if (run)
			{
				flush();
			}
		}
	};

	[[nodiscard]] std::string run_length_encode_bits(const std::string& in) SOUP_EXCAL
	{
		RleWriter rw;
		for (const auto& c : in)
		{
			rw.u8(8, static_cast<uint8_t>(c));
		}
		StringWriter sw;
	#if false
		sw.raw(rw.data.data(), rw.data.size());
	#else
		size_t rle_freqs[RleWriter::MAX_RUN + 1];
		memset(rle_freqs, 0, sizeof(rle_freqs));
		for (const uint8_t& rl : rw.data)
		{
			++rle_freqs[rl];
		}
		uint8_t rle_lengths[RleWriter::MAX_RUN + 1];
		huffman::lengths(rle_lengths, rle_freqs, RleWriter::MAX_RUN + 1, 15);
		uint16_t rle_codes[RleWriter::MAX_RUN + 1];
		huffman::codes(rle_codes, rle_lengths, RleWriter::MAX_RUN + 1);
		BitWriter bw(&sw);
		for (const uint8_t& rl : rw.data)
		{
			bw.t(rle_lengths[rl], rle_codes[rl]);
		}
		bw.finishByte();
	#endif
		SOUP_MOVE_RETURN(sw.data);
	}
}
