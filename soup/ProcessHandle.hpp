#pragma once

#include "base.hpp"
#if !SOUP_WASM

#include <vector>

#if SOUP_WINDOWS
#include "Module.hpp"
#else
#include "type.hpp"
#endif

#include "Range.hpp"

NAMESPACE_SOUP
{
	class ProcessHandle
#if SOUP_WINDOWS
		: public Module
#endif
	{
#if SOUP_WINDOWS
	public:
		using Module::Module;
#else
	private:
		const pid_t pid;
	public:
		ProcessHandle(const pid_t pid)
			: pid(pid)
		{
		}
#endif

		struct AllocationInfo
		{
			Range range;
			int allowed_access; // memGuard::AllowedAccessFlags
		};
		[[nodiscard]] std::vector<AllocationInfo> getAllocations() const;

		size_t externalRead(Pointer p, void* out, size_t size) const noexcept;

		template <typename T>
		[[nodiscard]] T externalRead(Pointer p) const noexcept
		{
			T val;
			externalRead(p, &val, sizeof(val));
			return val;
		}

		[[nodiscard]] std::string externalReadString(Pointer p) const;

#if SOUP_WINDOWS
		[[nodiscard]] Pointer externalScan(const Pattern& sig) const SOUP_EXCAL { return externalScan(this->range, sig); }
		[[nodiscard]] size_t externalScanWithMultipleResults(const Pattern& sig, Pointer buf[], size_t buflen) const SOUP_EXCAL { return externalScanWithMultipleResults(this->range, sig, buf, buflen); }
#endif

		[[nodiscard]] Pointer externalScan(const Range& range, const Pattern& sig) const SOUP_EXCAL
		{
			Pointer ptr{};
			SOUP_UNUSED(externalScanWithMultipleResults(range, sig, &ptr, 1));
			return ptr;
		}

		[[nodiscard]] size_t externalScanWithMultipleResults(const Range& range, const Pattern& sig, Pointer buf[], size_t buflen) const SOUP_EXCAL;
	};
}

#endif
