#pragma once

#include "base.hpp"
#include "fwd.hpp"

#include <cstddef>
#include <cstdint>
#include <string>

NAMESPACE_SOUP
{
	struct lzma
	{
		[[nodiscard]] static std::string decodeFile(Reader& r);

		using prob_t = uint16_t;

		static constexpr auto PROB_BITS = 11;
		static constexpr auto PROB_INIT = 1u << (PROB_BITS - 1); // 0.5
		static constexpr auto MOVE_BITS = 5;
		static constexpr auto TOP_VALUE = 1u << 24;

		static constexpr auto NUM_STATES = 12;
		static constexpr auto MAX_POS_STATES = 16;
		static constexpr auto NUM_LEN_TO_POS = 4;
		static constexpr auto END_POS_MODEL_INDEX = 14;
		static constexpr auto NUM_FULL_DISTANCES = 1 << (END_POS_MODEL_INDEX >> 1); // 128
		static constexpr auto NUM_ALIGN_BITS = 4;
		static constexpr auto MATCH_MIN_LEN = 2;
		static constexpr auto LIT_STATES = 7; // states >= 7 mean "previous packet was a match"

		struct LenProbs
		{
			prob_t choice;
			prob_t choice2;
			prob_t low[MAX_POS_STATES][1 << 3];
			prob_t mid[MAX_POS_STATES][1 << 3];
			prob_t high[1 << 8];

			constexpr LenProbs() noexcept
			{
				choice = PROB_INIT;
				choice2 = PROB_INIT;
				for (auto& a : low) { for (auto& v : a) { v = PROB_INIT; } }
				for (auto& a : mid) { for (auto& v : a) { v = PROB_INIT; } }
				for (auto& v : high) { v = PROB_INIT; }
			}
		};

		struct Probs
		{
			prob_t is_match[NUM_STATES][MAX_POS_STATES];
			prob_t is_rep[NUM_STATES];
			prob_t is_rep_g0[NUM_STATES];
			prob_t is_rep_g1[NUM_STATES];
			prob_t is_rep_g2[NUM_STATES];
			prob_t is_rep0_long[NUM_STATES][MAX_POS_STATES];
			prob_t pos_slot[NUM_LEN_TO_POS][1 << 6];
			prob_t pos_special[1 + NUM_FULL_DISTANCES - END_POS_MODEL_INDEX];
			prob_t align[1 << NUM_ALIGN_BITS];
			LenProbs len;
			LenProbs rep_len;

			constexpr Probs() noexcept
			{
				for (auto& a : is_match) { for (auto& v : a) { v = PROB_INIT; }}
				for (auto& v : is_rep) { v = PROB_INIT; }
				for (auto& v : is_rep_g0) { v = PROB_INIT; }
				for (auto& v : is_rep_g1) { v = PROB_INIT; }
				for (auto& v : is_rep_g2) { v = PROB_INIT; }
				for (auto& a : is_rep0_long) { for (auto& v : a) { v = PROB_INIT; } }
				for (auto& a : pos_slot) { for (auto& v : a) { v = PROB_INIT; } }
				for (auto& v : pos_special) { v = PROB_INIT; }
				for (auto& v : align) { v = PROB_INIT; }
			}
		};

		struct Decoder
		{
			/* range decoder */
			Reader& r;
			uint32_t range = 0xFFFFFFFFu;
			uint32_t code;

			/* sliding window / output */
			uint8_t* win;
			uint32_t wsize;
			uint32_t wpos = 0;
			uint64_t total = 0; // total bytes produced
			Writer& w;

			/* model */
			uint8_t lc;
			uint8_t lp;
			uint8_t pb;
			Probs p;
			prob_t* lit;

			Decoder(Reader& r, Writer& w, uint8_t lc, uint8_t lp, uint8_t pb, uint32_t dict_size);
			~Decoder() noexcept;

			void decompressStream(size_t remaining);

			[[nodiscard]] uint8_t next();
			void normalise();
			[[nodiscard]] bool bit(prob_t& p);
			[[nodiscard]] uint32_t direct(unsigned n); // n equiprobable bits, MSB first, with no probability model
			[[nodiscard]] unsigned tree(prob_t* probs, unsigned nbits); // Binary tree, MSB first
			[[nodiscard]] unsigned treeRev(prob_t* probs, unsigned nbits); // Binary tree, LSB first

			void decodeLiteral(uint_fast8_t state, uint32_t rep0);
			[[nodiscard]] uint_fast16_t decodeLength(LenProbs& lp, uint32_t pos_state);
			[[nodiscard]] uint32_t decodeDistance(uint_fast16_t len_m2);

			void win_put(uint8_t b);
			[[nodiscard]] uint8_t win_get(uint32_t dist);
		};

		struct Encoder
		{
			static constexpr auto LC = 3;
			static constexpr auto LP = 0;
			static constexpr auto PB = 2;

			/* range encoder */
			Writer& w;
			uint64_t low = 0;
			uint32_t range = 0xFFFFFFFFu;
			uint8_t  cache = 0;
			uint64_t cache_size = 1;

			Encoder(Writer& w)
				: w(w)
			{
			}

			// Only emits LIT packets, so the only "compression" is from LZMA's probability coding.
			bool encodeNoLZ(const uint8_t* data, size_t size) noexcept;

			[[nodiscard]] bool encodeBit(prob_t& p, bool bit) noexcept;
			[[nodiscard]] bool shiftLow() noexcept;
			[[nodiscard]] bool flush() noexcept;
		};
	};
}
