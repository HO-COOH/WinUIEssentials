#pragma once
#include <Windows.h>
#include <CommCtrl.h>
#include <utility>

template<SUBCLASSPROC Proc>
class WindowSubclass
{
public:
	template<typename Owner>
	explicit WindowSubclass(Owner* owner, HWND hwnd = nullptr) noexcept :
		m_owner{ reinterpret_cast<DWORD_PTR>(owner) },
		m_hwnd{ hwnd }
	{
	}

	WindowSubclass(WindowSubclass const&) = delete;
	WindowSubclass& operator=(WindowSubclass const&) = delete;

	~WindowSubclass()
	{
		reset();
	}

	WindowSubclass& operator=(HWND hwnd)
	{
		if (hwnd != m_hwnd)
		{
			reset();
			if (hwnd && SetWindowSubclass(hwnd, &prelude, id(), m_owner))
				m_hwnd = hwnd;
		}
		return *this;
	}
	
	constexpr operator HWND() const noexcept
	{
		return m_hwnd;
	}

private:
	DWORD_PTR const m_owner;
	HWND m_hwnd{};

	constexpr UINT_PTR id() const noexcept
	{
		return reinterpret_cast<UINT_PTR>(this);
	}

	void reset() noexcept
	{
		if (auto const hwnd = std::exchange(m_hwnd, nullptr))
			RemoveWindowSubclass(hwnd, &prelude, id());
	}

	static LRESULT CALLBACK prelude(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR owner)
	{
		if (msg == WM_NCDESTROY)
			reinterpret_cast<WindowSubclass*>(id)->reset();

		return Proc(hwnd, msg, wParam, lParam, id, owner);
	}
};
