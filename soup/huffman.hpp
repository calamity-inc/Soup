#pragma once

#include "base.hpp"

#include <cstdint>
#include <cstddef>
#include <cstring> // memset
#include <queue>

NAMESPACE_SOUP
{
	// Returns the greatest length.
	template <typename FreqT = size_t>
	uint8_t huffman_lengths(uint8_t lengths[/*num_symbols*/], const FreqT frequencies[/*num_symbols*/], uint_fast16_t num_symbols) SOUP_EXCAL
	{
		memset(lengths, 0, num_symbols);

		std::vector<size_t> used;
		for (size_t i = 0; i != num_symbols; ++i)
		{
			if (frequencies[i] != 0)
			{
				used.push_back(i);
			}
		}

		const size_t m = used.size();
		if (m == 0)
		{
			return 0;
		}
		if (m == 1)
		{
			lengths[used[0]] = 1;
			return 1;
		}

		// Build the Huffman tree (leaves: 0..m-1, internal: m..2m-2)
		using Item = std::pair<size_t, size_t>; // (weight, node id) -> deterministic ties
		std::priority_queue<Item, std::vector<Item>, std::greater<Item>> pq;
		for (size_t i = 0; i != m; ++i)
		{
			pq.emplace(frequencies[used[i]], i);
		}
		std::vector<size_t> parent(2 * m - 1, 0);
		size_t next = m;
		while (pq.size() > 1)
		{
			Item a = pq.top(); pq.pop();
			Item b = pq.top(); pq.pop();
			parent[a.second] = parent[b.second] = next;
			pq.emplace(a.first + b.first, next);
			++next;
		}

		// Depths: parents always have larger ids than children, so go top-down.
		std::vector<uint8_t> depth(2 * m - 1, 0);
		uint8_t deepest = 0;
		for (size_t i = 2 * m - 2; i-- > 0;)
		{
			depth[i] = depth[parent[i]] + 1;
			if (i < m) deepest = std::max(deepest, depth[i]);
		}

		for (size_t i = 0; i != m; ++i)
		{
			lengths[used[i]] = depth[i];
		}

		return deepest;
	}

	// Canonical Huffman codes (RFC 1951 3.2.2), returned bit-reversed.
	void huffman_codes(uint16_t codes[/*num_symbols*/], const uint8_t lengths[/*num_symbols*/], uint_fast16_t num_symbols) noexcept;
}
