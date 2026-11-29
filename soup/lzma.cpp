#include "lzma.hpp"

#include <cstring>
//#include <iostream>

#include "alloc.hpp"
#include "Reader.hpp"
#include "StringWriter.hpp"
#include "utility.hpp"

NAMESPACE_SOUP
{
	std::string lzma::decodeFile(Reader& r)
	{
		uint8_t lc, lp, pb;
		{
			uint8_t props;
			SOUP_ASSERT(r.u8(props), "incomplete data");
			lc = props % 9;
			props /= 9;
			lp = props % 5;
			pb = props / 5;
		}

		uint32_t dict_size;
		SOUP_ASSERT(r.u32_le(dict_size), "incomplete data");
		if (dict_size < 4096)
		{
			dict_size = 4096;
		}

		uint64_t decompressed_size;
		SOUP_ASSERT(r.u64_le(decompressed_size), "incomplete data");
		SOUP_ASSERT(decompressed_size != -1);

		if (dict_size > decompressed_size)
		{
			// A window bigger than the output is a waste; cap it.
			dict_size = static_cast<uint32_t>(decompressed_size);
		}

		StringWriter sw(decompressed_size);
		Decoder d(r, sw, lc, lp, pb, dict_size);
		d.decompressStream(decompressed_size);
		SOUP_MOVE_RETURN(sw.data);
	}

	lzma::Decoder::Decoder(Reader& r, Writer& w, uint8_t lc, uint8_t lp, uint8_t pb, uint32_t dict_size)
		: r(r),
		  win((uint8_t*)soup::malloc(dict_size)), wsize(dict_size), w(w),
		  lc(lc), lp(lp), pb(pb)
	{
		memset(win, 0, dict_size);

		size_t lit_count = (size_t)0x300 << (lc + lp);
		this->lit = (prob_t*)soup::malloc(lit_count * sizeof(prob_t));
		for (size_t i = 0; i != lit_count; ++i)
		{
			this->lit[i] = PROB_INIT;
		}

		SOUP_ASSERT(this->next() == 0);
		SOUP_ASSERT(this->r.u32_be(this->code), "incomplete data");
	}

	lzma::Decoder::~Decoder() noexcept
	{
		soup::free(this->win);
		soup::free(this->lit);
	}

	void lzma::Decoder::decompressStream(size_t remaining)
	{
		uint_fast8_t state = 0;
		uint32_t rep0 = 0, rep1 = 0, rep2 = 0, rep3 = 0;
		const uint32_t pb_mask = (1u << this->pb) - 1;
		while (remaining != 0)
		{
			uint32_t pos_state = static_cast<uint32_t>(this->total) & pb_mask;

			if (!this->bit(this->p.is_match[state][pos_state])) // LIT?
			{
				this->decodeLiteral(state, rep0);
				state = state < 4 ? 0 : state < 10 ? state - 3 : state - 6;
				--remaining;
				continue;
			}

			uint_fast16_t len;
			if (this->bit(this->p.is_rep[state])) // REP?
			{
				SOUP_ASSERT(this->total != 0); // Empty dictionary?
				if (!this->bit(this->p.is_rep_g0[state]))
				{
					if (!this->bit(this->p.is_rep0_long[state][pos_state])) // SHORTREP?
					{
						state = state < LIT_STATES ? 9 : 11;
						//std::cout << "<SHORTREP>" << (char)win_get(rep0 + 1) << "</SHORTREP>";
						win_put(win_get(rep0 + 1));
						--remaining;
						continue;
					}
					// LONGREP[0]
				}
				else // LONGREP[1-3]
				{
					uint32_t dist;
					if (!this->bit(this->p.is_rep_g1[state]))
					{
						dist = rep1;
					}
					else
					{
						if (!this->bit(this->p.is_rep_g2[state]))
						{
							dist = rep2;
						}
						else
						{
							dist = rep3;
							rep3 = rep2;
						}
						rep2 = rep1;
					}
					rep1 = rep0;
					rep0 = dist;
				}
				len = decodeLength(this->p.rep_len, pos_state);
				state = state < LIT_STATES ? 8 : 11;
			}
			else // MATCH
			{
				rep3 = rep2;
				rep2 = rep1;
				rep1 = rep0;
				len = this->decodeLength(this->p.len, pos_state);
				state = state < LIT_STATES ? 7 : 10;
				rep0 = this->decodeDistance(len);
				SOUP_ASSERT(rep0 != 0xFFFFFFFFu); // End of payload marker?
				SOUP_ASSERT(rep0 < this->wsize);
			}
			len += MATCH_MIN_LEN;
			// Copy the match
			SOUP_ASSERT(len <= remaining);
			//std::cout << "<MATCH>";
			for (unsigned i = 0; i != len; ++i)
			{
				win_put(win_get(rep0 + 1));
			}
			//std::cout << "</MATCH>";
			remaining -= len;
		}
	}

	uint8_t lzma::Decoder::next()
	{
		uint8_t v;
		SOUP_ASSERT(this->r.u8(v), "incomplete data");
		return v;
	}

	void lzma::Decoder::normalise()
	{
		if (this->range < TOP_VALUE)
		{
			this->range <<= 8;
			this->code = (this->code << 8) | this->next();
		}
	}

	bool lzma::Decoder::bit(prob_t& p)
	{
		this->normalise();
		uint32_t bound = (this->range >> PROB_BITS) * p;
		bool bit;
		if (this->code < bound)
		{
			this->range = bound;
			p += ((1u << PROB_BITS) - p) >> MOVE_BITS;
			bit = false;
		}
		else
		{
			this->code -= bound;
			this->range -= bound;
			p -= p >> MOVE_BITS;
			bit = true;
		}
		return bit;
	}

	uint32_t lzma::Decoder::direct(unsigned n)
	{
		uint32_t res = 0;
		do
		{
			this->normalise();
			this->range >>= 1;
			this->code -= this->range;
			uint32_t t = 0u - (this->code >> 31); // all ones if code went "negative"
			this->code += this->range & t;
			SOUP_ASSERT(this->code != this->range, "corrupt data");
			res = (res << 1) + t + 1;
		} while (--n);
		return res;
	}

	unsigned lzma::Decoder::tree(prob_t* probs, unsigned nbits)
	{
		unsigned m = 1;
		for (unsigned i = 0; i != nbits; ++i)
		{
			m = (m << 1) | this->bit(probs[m]);
		}
		return m - (1u << nbits);
	}

	unsigned lzma::Decoder::treeRev(prob_t* probs, unsigned nbits)
	{
		unsigned m = 1;
		unsigned sym = 0;
		for (unsigned i = 0; i != nbits; ++i)
		{
			unsigned bit = this->bit(probs[m]);
			m = (m << 1) | bit;
			sym |= bit << i;
		}
		return sym;
	}

	void lzma::Decoder::decodeLiteral(uint_fast8_t state, uint32_t rep0)
	{
		unsigned prev = this->total ? this->win_get(1) : 0;
		uint32_t lit_state = (((uint32_t)this->total & ((1u << this->lp) - 1)) << this->lc) + (prev >> (8 - this->lc));
		prob_t* probs = this->lit + (size_t)0x300 * lit_state;
		unsigned sym = 1;

		if (state >= LIT_STATES)
		{
			/* "Matched" literal: the byte at rep0 predicts this one, so the
			 * probabilities are split by whether the bits agree so far. */
			unsigned match_byte = this->win_get(rep0 + 1);
			do
			{
				unsigned match_bit = (match_byte >> 7) & 1;
				match_byte <<= 1;
				unsigned bit = this->bit(probs[((1 + match_bit) << 8) + sym]);
				sym = (sym << 1) | bit;
				if (match_bit != bit)
				{
					break;
				}
			} while (sym < 0x100);
		}
		while (sym < 0x100)
		{
			sym = (sym << 1) | this->bit(probs[sym]);
		}

		this->win_put(static_cast<uint8_t>(sym));
	}

	uint_fast16_t lzma::Decoder::decodeLength(LenProbs& lp, uint32_t pos_state)
	{
		if (!this->bit(lp.choice))
		{
			return this->tree(lp.low[pos_state], 3);
		}
		if (!this->bit(lp.choice2))
		{
			return 8 + this->tree(lp.mid[pos_state], 3);
		}
		return 16 + this->tree(lp.high, 8);
	}

	uint32_t lzma::Decoder::decodeDistance(uint_fast16_t len_m2)
	{
		uint_fast16_t len_state = len_m2 < NUM_LEN_TO_POS ? len_m2 : NUM_LEN_TO_POS - 1;
		unsigned slot = this->tree(this->p.pos_slot[len_state], 6);

		if (slot < 4)
		{
			return slot;
		}

		unsigned num_direct = (slot >> 1) - 1;
		uint32_t dist = (2u | (slot & 1)) << num_direct;

		if (slot < END_POS_MODEL_INDEX)
		{
			dist += this->treeRev(this->p.pos_special + dist - slot, num_direct);
		}
		else
		{
			dist += this->direct(num_direct - NUM_ALIGN_BITS) << NUM_ALIGN_BITS;
			dist += this->treeRev(this->p.align, NUM_ALIGN_BITS);
		}
		return dist;
	}

	void lzma::Decoder::win_put(uint8_t b)
	{
		this->win[this->wpos++] = b;
		if (this->wpos == this->wsize)
		{
			this->wpos = 0;
		}
		this->total++;
		this->w.u8(b);
		//std::cout << (char)b;
	}

	uint8_t lzma::Decoder::win_get(uint32_t dist)
	{
		uint32_t i = this->wpos >= dist ? this->wpos - dist : this->wsize - dist + this->wpos;
		return this->win[i];
	}
}
