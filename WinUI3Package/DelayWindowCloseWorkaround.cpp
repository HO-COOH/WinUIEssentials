#include "pch.h"
#include "DelayWindowCloseWorkaround.h"
#if __has_include("DelayWindowCloseWorkaround.g.cpp")
#include "DelayWindowCloseWorkaround.g.cpp"
#endif
#include <HwndHelper.hpp>
#include <wil/resource.h>
#include <dwmapi.h>
#include "WindowsVersion.hpp"
#pragma comment(lib, "dwmapi.lib")

static bool isWindowAnimationEnabled()
{
	ANIMATIONINFO info{ .cbSize = sizeof(info) };
	return 
		SystemParametersInfoW(SPI_GETANIMATION, sizeof(info), &info, 0) &&
		info.iMinAnimate != 0;
}

constexpr bool isLayeredWindowTransparent(LONG_PTR windowStyle)
{
	return 
		(windowStyle & WS_EX_LAYERED) &&
		(windowStyle & WS_EX_TRANSPARENT);
}

static bool isWindowOccluded(HWND hwnd, RECT screenRect)
{
	for (HWND upperWindow = GetWindow(hwnd, GW_HWNDPREV); upperWindow != nullptr; upperWindow = GetWindow(upperWindow, GW_HWNDPREV))
	{
		if (!IsWindowVisible(upperWindow) || IsIconic(upperWindow))
			continue;

		DWORD cloaked{};
		if (FAILED(DwmGetWindowAttribute(upperWindow, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) || cloaked)
			continue;

		if (isLayeredWindowTransparent(GetWindowLongPtrW(upperWindow, GWL_EXSTYLE)))
			continue;

		/*
			try getting the visible window rect(excluding the invisible drag border first)
			GetWindowRect() will include the invisible drag borders
		*/
		RECT visibleUpperWindowRect{};
		if (FAILED(DwmGetWindowAttribute(upperWindow, DWMWA_EXTENDED_FRAME_BOUNDS, &visibleUpperWindowRect, sizeof(visibleUpperWindowRect))) &&
			!GetWindowRect(upperWindow, &visibleUpperWindowRect))
			continue;

		RECT intersection{};
		if (IntersectRect(&intersection, &screenRect, &visibleUpperWindowRect))
			return true;
	}
	return false;
}

static RECT getVirtualScreenRect(UINT dpi)
{
	auto const screenX = GetSystemMetricsForDpi(SM_XVIRTUALSCREEN, dpi);
	auto const screenY = GetSystemMetricsForDpi(SM_YVIRTUALSCREEN, dpi);
	return RECT
	{
		.left = screenX,
		.top = screenY,
		.right = screenX + GetSystemMetricsForDpi(SM_CXVIRTUALSCREEN, dpi),
		.bottom = screenY + GetSystemMetricsForDpi(SM_CYVIRTUALSCREEN, dpi)
	};
}

constexpr static bool isRectContained(RECT rect, RECT containedWithin)
{
	return
		rect.left >= containedWithin.left &&
		rect.top >= containedWithin.top &&
		rect.right <= containedWithin.right &&
		rect.bottom <= containedWithin.bottom;
}

constexpr static bool isZeroSize(RECT rect)
{
	return
		(rect.right - rect.left) <= 0 ||
		(rect.bottom - rect.top) <= 0;
}

static bool isFullyOnScreen(RECT screenRect, UINT dpi)
{
	return isRectContained(screenRect, getVirtualScreenRect(dpi));
}

static bool noRedirectionBitmap(HWND hwnd)
{
	return (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_NOREDIRECTIONBITMAP);
}

static void bltEntireWindow(HDC windowDC, RECT windowRect)
{
	if (auto screenDC = wil::GetDC(nullptr))
	{
		BitBlt(
			windowDC,
			0,
			0,
			windowRect.right - windowRect.left,
			windowRect.bottom - windowRect.top,
			screenDC.get(),
			windowRect.left,
			windowRect.top,
			SRCCOPY
		);
	}
}

static void clipDC(HDC windowDC, RECT windowRect, std::vector<RECT> const& occlusionRect)
{
	for (auto rect : occlusionRect)
	{
		ExcludeClipRect(
			windowDC,
			rect.left - windowRect.left,
			rect.top - windowRect.top,
			rect.right - windowRect.left,
			rect.bottom - windowRect.top
		);
	}
}

static void bltWindowVisible(HWND hwnd, RECT windowRect)
{
	auto windowDC = wil::GetWindowDC(hwnd);
	PrintWindow(hwnd, windowDC.get(), PW_RENDERFULLCONTENT); //non documented flag warning!
}

static void paintRedirectionSurface(HWND hwnd)
{
	if (noRedirectionBitmap(hwnd))
		return;

	RECT windowRect{};
	if (!GetWindowRect(hwnd, &windowRect) || isZeroSize(windowRect))
		return;

	if (isFullyOnScreen(windowRect, GetDpiForWindow(hwnd)) && !isWindowOccluded(hwnd, windowRect))
		bltEntireWindow(wil::GetWindowDC(hwnd).get(), windowRect);
	else
		bltWindowVisible(hwnd, windowRect);
}

namespace winrt::WinUI3Package::implementation
{
	DelayWindowCloseWorkaround::DelayWindowCloseWorkaround(winrt::Microsoft::UI::Xaml::Window const& window) :
		m_closeTimer{ window.DispatcherQueue().CreateTimer() },
		m_windowRef{ window },
		m_subclass{ this, GetHwnd(window) }
	{
	}

	winrt::Microsoft::UI::Xaml::Window DelayWindowCloseWorkaround::Window()
	{
		return m_windowRef.get();
	}

	void DelayWindowCloseWorkaround::Window(winrt::Microsoft::UI::Xaml::Window const& window)
	{
		m_windowRef = window;
		if (m_closeTimer)
			m_closeTimer.Stop();
		m_closeTimer = window.DispatcherQueue().CreateTimer();
		m_subclass = GetHwnd(window);
	}

	bool DelayWindowCloseWorkaround::onWM_Close()
	{
		if (m_closeTimerRevoker || !IsWindowVisible(m_subclass) || IsIconic(m_subclass) || !isWindowAnimationEnabled())
			return false;

		if (GetWindowsVersion().dwBuildNumber < 22000)
			paintRedirectionSurface(m_subclass);
		ShowWindow(m_subclass, SW_HIDE);
		m_closeTimer.Interval(std::chrono::milliseconds{ 300 });
		m_closeTimerRevoker = m_closeTimer.Tick([weakThis = get_weak()](auto&&...) {
			auto self = weakThis.get();
			if (!self)
				return;

			self->m_closeTimer.Stop();
			self->m_closeTimer.Tick(self->m_closeTimerRevoker);
			self->m_closeTimer = nullptr;
			self->m_closeTimerRevoker = {};
			PostMessageW(self->m_subclass, WM_CLOSE, 0, 0);
		});
		m_closeTimer.Start();
		return true;
	}

	void DelayWindowCloseWorkaround::onWM_NCDestroy()
	{
		if (m_closeTimer)
		{
			m_closeTimer.Stop();
			m_closeTimer = nullptr;
		}
	}

	LRESULT DelayWindowCloseWorkaround::subProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
	{
		switch (msg)
		{
			case WM_CLOSE:
				if (onWM_Close())
					return 0;
				break;
			case WM_NCDESTROY:
				onWM_NCDestroy();
				break;
			default:
				break;
		}

		return DefSubclassProc(hwnd, msg, wparam, lparam);
	}
}
