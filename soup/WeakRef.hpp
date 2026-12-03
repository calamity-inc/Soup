#pragma once

#include "base.hpp"
#include "TransientToken.hpp"

NAMESPACE_SOUP
{
	// To make your structs weakref-able, simply add this property -> soup::TransientToken transient_token;
	template <class T>
	class WeakRef
	{
	private:
		TransientTokenRef tt;
	public:
		union
		{
			T* _private_ptr;
			[[deprecated("Use getPointer() instead")]] T* ptr;
		};

		WeakRef()
			: tt(false), _private_ptr(nullptr)
		{
		}

		WeakRef(T& inst)
			: WeakRef(inst, &T::transient_token)
		{
		}

		[[deprecated]] WeakRef(T* ptr)
			: WeakRef(*ptr)
		{
		}

		WeakRef(T& inst, TransientToken T::* tt)
			: tt(inst.*tt), _private_ptr(&inst)
		{
		}

		[[deprecated]] WeakRef(const TransientTokenBase& tt, T* ptr)
			: tt(tt), _private_ptr(ptr)
		{
		}

	private:
		WeakRef(bool valid, T* ptr)
			: tt(valid), _private_ptr(ptr)
		{
		}

	public:
		[[deprecated]] static WeakRef makeValidNullptrRef()
		{
			return WeakRef(true, nullptr);
		}

		[[nodiscard]] bool isValid() const noexcept
		{
			return tt.isValid();
		}

		[[nodiscard]] T* getPointer() const noexcept
		{
			// return reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(ptr) * isValid());
			SOUP_IF_LIKELY (isValid())
			{
				return _private_ptr;
			}
			return nullptr;
		}

		operator bool() const noexcept
		{
			return _private_ptr != nullptr;
		}

		void reset() SOUP_EXCAL
		{
			tt.reset();
			_private_ptr = nullptr;
		}
	};
}
