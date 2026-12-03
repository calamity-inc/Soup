#pragma once

#include <atomic>

#include "PoppedNode.hpp"

NAMESPACE_SOUP
{
	template <typename Data>
	struct AtomicStack
	{
		struct Node
		{
			Node* next = nullptr;
			Data data;

			Node(Data&& data)
				: data(std::move(data))
			{
			}
		};

		std::atomic<Node*> head = nullptr;

		void emplace_front(Data data)
		{
			Node* node = new Node(std::move(data));
			node->next = head.load();
			while (!head.compare_exchange_weak(node->next, node))
			{
			}
		}

		PoppedNode<Node, Data> pop_front() noexcept
		{
			Node* node;
			do
			{
				node = head.load();
			} while (node && !head.compare_exchange_weak(node, node->next));
			return node;
		}

		// non-atomic operations

		constexpr AtomicStack() noexcept = default;

		AtomicStack(AtomicStack&& b) noexcept
			: head(b.head.load())
		{
			b.head = nullptr;
		}

		~AtomicStack() noexcept
		{
			for (Node* node = head.load(); node != nullptr; )
			{
				Node* tbd = node;
				node = node->next;
				delete tbd;
			}
		}

		AtomicStack& operator=(AtomicStack&& b) noexcept
		{
			head = b.head.load();
			b.head = nullptr;
			return *this;
		}

		[[nodiscard]] bool empty() const noexcept
		{
			return head.load() == nullptr;
		}

		[[nodiscard]] size_t size() const noexcept
		{
			size_t accum = 0;
			for (Node* node = head.load(); node != nullptr; node = node->next)
			{
				++accum;
			}
			return accum;
		}

		void erase(Node* target) noexcept
		{
			if (head.load() == target)
			{
				head = target->next;
			}
			else for (Node* node = head.load(); node != nullptr; node = node->next)
			{
				if (node->next == target)
				{
					node->next = target->next;
					break;
				}
			}
			delete target;
		}
	};
}
