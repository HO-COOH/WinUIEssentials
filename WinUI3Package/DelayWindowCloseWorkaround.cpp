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

static void bltWindowVisible(HWND hwnd, RECT windowRect)
{
	if(auto windowDC = wil::GetWindowDC(hwnd))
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
		m_windowClosedRevoker{ window.Closed({ get_weak(), &DelayWindowCloseWorkaround::onWindowClosed }) }, //weak ref because this might get deleted/detached in xaml or in code-behind
		m_windowRef{ window },
		m_subclass{ this, GetHwnd(window) }
	{
	}

	DelayWindowCloseWorkaround::~DelayWindowCloseWorkaround()
	{
		revokeTimer();
	}

	winrt::Microsoft::UI::Xaml::Window DelayWindowCloseWorkaround::Window()
	{
		return m_windowRef.get();
	}

	void DelayWindowCloseWorkaround::Window(winrt::Microsoft::UI::Xaml::Window const& window)
	{
		revokeTimer();
		m_windowRef = window;
		if (!window)
			return;
		m_closeTimer = window.DispatcherQueue().CreateTimer();
		m_windowClosedRevoker = window.Closed({ get_weak(), &DelayWindowCloseWorkaround::onWindowClosed });
		m_subclass = GetHwnd(window);
	}

	void DelayWindowCloseWorkaround::revokeWindowClosed()
	{
		if (auto const token = std::exchange(m_windowClosedRevoker, {}))
		{
			if (auto window = m_windowRef.get())
				window.Closed(token);
		}
	}

	void DelayWindowCloseWorkaround::onWindowClosed(
		winrt::Windows::Foundation::IInspectable const&,
		winrt::Microsoft::UI::Xaml::WindowEventArgs const& args)
	{
		if (args.Handled())
			return;

		if (m_closeTimerRevoker)
		{
			args.Handled(true);
			return;
		}

		if (!m_closeTimer || !IsWindowVisible(m_subclass) || IsIconic(m_subclass) || !isWindowAnimationEnabled())
			return;

		args.Handled(true);

		if (GetWindowsVersion().dwBuildNumber < 22000)
			paintRedirectionSurface(m_subclass);

		//Re-enable the owner window immediately if this is a modal window
		if (GetWindow(m_subclass, GW_OWNER))
			removeModal();

		ShowWindow(m_subclass, SW_HIDE);
		m_closeTimer.Interval(std::chrono::milliseconds{ 300 });
		m_closeTimerRevoker = m_closeTimer.Tick([strongThis = get_strong()](auto&&...) {
			auto const self = strongThis;
			self->revokeTimer();
			if (auto window = self->m_windowRef.get())
				window.Close();
		});
		m_closeTimer.Start();
	}

	void DelayWindowCloseWorkaround::revokeTimer()
	{
		revokeWindowClosed();
		if (m_closeTimer)
		{
			m_closeTimer.Stop();
			if (auto closeTimerRevoker = std::exchange(m_closeTimerRevoker, {}))
				m_closeTimer.Tick(closeTimerRevoker);
			m_closeTimer = nullptr;
		}
	}

	void DelayWindowCloseWorkaround::removeModal()
	{
		if (auto presenter = GetAppWindow(m_subclass).Presenter().try_as<winrt::Microsoft::UI::Windowing::OverlappedPresenter>())
			presenter.IsModal(false);
	}

	LRESULT DelayWindowCloseWorkaround::subProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
	{
		if (msg == WM_NCDESTROY)
			revokeTimer();

		return DefSubclassProc(hwnd, msg, wparam, lparam);
	}
}
