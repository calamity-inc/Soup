#pragma once

#include "base.hpp"

#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <cstring> // memset
#include <iterator>
#include <queue>

NAMESPACE_SOUP
{
	struct huffman
	{
		template <typename FreqT = size_t>
		static void lengths(uint8_t lengths[/*num_symbols*/], const FreqT frequencies[/*num_symbols*/], uint_fast16_t num_symbols, uint_fast8_t max_length) SOUP_EXCAL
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
				return;
			}
			if (m == 1)
			{
				lengths[used[0]] = 1;
				return;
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

			SOUP_IF_LIKELY (deepest <= max_length)
			{
				for (size_t i = 0; i != m; ++i)
				{
					lengths[used[i]] = depth[i];
				}
			}
			else
			{
				package_merge(lengths, frequencies, used, max_length);
			}
		}

		// Canonical Huffman codes (RFC 1951 3.2.2), returned bit-reversed.
		static void codes(uint16_t codes[/*num_symbols*/], const uint8_t lengths[/*num_symbols*/], uint_fast16_t num_symbols) noexcept;

		// Length-limit code lengths via package-merge (Larmore & Hirschberg, 1990).
		template <typename FreqT>
		static void package_merge(uint8_t lengths[], const FreqT frequencies[], const std::vector<size_t>& used, uint_fast8_t max_length) SOUP_EXCAL
		{
			struct Item
			{
				size_t weight;
				std::vector<size_t> leaves; // indices into `order`, with multiplicity
			};

			const size_t m = used.size();

			// Leaves sorted by ascending frequency
			std::vector<size_t> order = used;
			std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b)
			{
				return frequencies[a] < frequencies[b];
			});

			std::vector<Item> leaves;
			leaves.reserve(m);
			for (size_t i = 0; i != m; ++i)
			{
				leaves.push_back({ frequencies[order[i]], { i } });
			}

			auto by_weight = [](const Item& a, const Item& b) { return a.weight < b.weight; };

			std::vector<Item> prev; // list for level+1; empty at the deepest level
			for (uint_fast8_t level = max_length; level != 0; --level)
			{
				// Package consecutive pairs of the previous list
				std::vector<Item> packages;
				for (size_t i = 0; i + 1 < prev.size(); i += 2)
				{
					Item p;
					p.weight = prev[i].weight + prev[i + 1].weight;
					p.leaves = prev[i].leaves;
					p.leaves.insert(p.leaves.end(), prev[i + 1].leaves.begin(), prev[i + 1].leaves.end());
					packages.push_back(std::move(p));
				}

				// Merge the original leaves with the packages
				std::vector<Item> cur;
				cur.reserve(m + packages.size());
				std::merge(leaves.begin(), leaves.end(), packages.begin(), packages.end(), std::back_inserter(cur), by_weight);
				prev = std::move(cur);
			}

			// The first 2m-2 items of the final list are the solution; a leaf's length is the number of selected items containing it.
			std::vector<size_t> counts(m, 0);
			for (size_t i = 0; i != 2 * m - 2; ++i)
			{
				for (size_t leaf : prev[i].leaves)
				{
					++counts[leaf];
				}
			}
			for (size_t i = 0; i != m; ++i)
			{
				lengths[order[i]] = static_cast<uint8_t>(counts[i]);
			}
		}
	};
}
