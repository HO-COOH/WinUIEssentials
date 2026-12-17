#include "pch.h"
#include "NonMaximizableWindowWorkaround.h"
#if __has_include("NonMaximizableWindowWorkaround.g.cpp")
#include "NonMaximizableWindowWorkaround.g.cpp"
#endif
#include "HwndHelper.hpp"

static void setMaximizableBox(HWND hwnd, bool isMaximizable)
{
	auto const style = GetWindowLongPtr(hwnd, GWL_STYLE);
	SetWindowLongPtr(hwnd, GWL_STYLE, isMaximizable ? style | WS_MAXIMIZEBOX : style & ~WS_MAXIMIZEBOX);
}

namespace winrt::WinUI3Package::implementation
{
	winrt::Microsoft::UI::Xaml::Window NonMaximizableWindowWorkaround::Window()
	{
		throw winrt::hresult_not_implemented{ L"NonMaximizableWindowWorkaround.Window is write-only" };
	}

	NonMaximizableWindowWorkaround::NonMaximizableWindowWorkaround(winrt::Microsoft::UI::Xaml::Window const& window, bool isMaximizable) : m_isMaximizable(isMaximizable)
	{
		Window(window);
	}

	void NonMaximizableWindowWorkaround::Window(winrt::Microsoft::UI::Xaml::Window const& value)
	{
		auto const hwnd = value ? GetHwnd(value) : nullptr;
		m_subclass = hwnd;

		if (hwnd && m_isMaximizable)
			setMaximizableBox(hwnd, *m_isMaximizable);
	}

	bool NonMaximizableWindowWorkaround::IsMaximizable()
	{
		return *m_isMaximizable;
	}

	void NonMaximizableWindowWorkaround::IsMaximizable(bool value)
	{
		m_isMaximizable = value;

		if (HWND const hwnd{ m_subclass }; hwnd)
			setMaximizableBox(hwnd, value);
	}

	LRESULT CALLBACK NonMaximizableWindowWorkaround::subclassProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam, UINT_PTR, DWORD_PTR dwRefData)
	{
		// The window can be subclassed before IsMaximizable is set, so only block when it is explicitly false
		if (msg == WM_SYSCOMMAND && wparam == SC_MAXIMIZE &&
			reinterpret_cast<NonMaximizableWindowWorkaround*>(dwRefData)->m_isMaximizable == false)
			return 1;

		return DefSubclassProc(hwnd, msg, wparam, lparam);
	}

}
