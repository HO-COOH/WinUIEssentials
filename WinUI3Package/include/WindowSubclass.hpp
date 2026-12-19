#pragma once
#include <Windows.h>
#include <CommCtrl.h>
#include <utility>

template<typename Owner, LRESULT (Owner::*Proc)(HWND, UINT, WPARAM, LPARAM), UINT_PTR Id = static_cast<UINT_PTR>(-1)>
class WindowSubclass;

// Default template, automatically remove subclass when window destroied or reassigned
template<typename Owner, LRESULT (Owner::*Proc)(HWND, UINT, WPARAM, LPARAM)>
class WindowSubclass<Owner, Proc, static_cast<UINT_PTR>(-1)>
{
	Owner* const m_owner;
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

		return (reinterpret_cast<Owner*>(owner)->*Proc)(hwnd, msg, wParam, lParam);
	}

public:
	explicit WindowSubclass(Owner* owner, HWND hwnd = nullptr) noexcept : m_owner{ owner }
	{
		*this = hwnd;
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
			if (hwnd && SetWindowSubclass(hwnd, &prelude, id(), reinterpret_cast<DWORD_PTR>(m_owner)))
				m_hwnd = hwnd;
		}
		return *this;
	}

	constexpr operator HWND() const noexcept
	{
		return m_hwnd;
	}
};

//Explicit specify subclass ID, allowing GetWindowSubclass
template<typename Owner, LRESULT (Owner::*Proc)(HWND, UINT, WPARAM, LPARAM), UINT_PTR Id>
class WindowSubclass
{
	Owner* const m_owner;
	HWND m_hwnd{};

	void reset() noexcept
	{
		if (auto const hwnd = std::exchange(m_hwnd, nullptr))
			RemoveWindowSubclass(hwnd, &prelude, Id);
	}

	static LRESULT CALLBACK prelude(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR owner)
	{
		return (reinterpret_cast<Owner*>(owner)->*Proc)(hwnd, msg, wParam, lParam);
	}

public:
	WindowSubclass(Owner* owner, HWND hwnd = nullptr) noexcept : m_owner{ owner }
	{
		*this = hwnd;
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
			if (hwnd && SetWindowSubclass(hwnd, &prelude, Id, reinterpret_cast<DWORD_PTR>(m_owner)))
				m_hwnd = hwnd;
		}
		return *this;
	}

	constexpr operator HWND() const noexcept
	{
		return m_hwnd;
	}

	/**
	 * @return The owner instance subclassing `hwnd` under `Id`, or nullptr
	 */
	static Owner* GetOwner(HWND hwnd) noexcept
	{
		DWORD_PTR owner{};
		if (!hwnd || !GetWindowSubclass(hwnd, &prelude, Id, &owner))
			return nullptr;

		return reinterpret_cast<Owner*>(owner);
	}
};
