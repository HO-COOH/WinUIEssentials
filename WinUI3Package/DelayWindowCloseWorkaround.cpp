#include "pch.h"
#include "DelayWindowCloseWorkaround.h"
#if __has_include("DelayWindowCloseWorkaround.g.cpp")
#include "DelayWindowCloseWorkaround.g.cpp"
#endif
#include <HwndHelper.hpp>

static bool isWindowAnimationEnabled()
{
	BOOL enabled{};
	return SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0) &&
		enabled;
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
		if (m_closeTimerRevoker || !IsWindowVisible(m_subclass) || !isWindowAnimationEnabled())
			return false;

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
