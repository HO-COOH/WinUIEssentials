#pragma once
#include <winrt/Microsoft.UI.Xaml.h>
#include "HwndHelper.hpp"
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

class WindowCloseBlankBackgroundWorkaround
{
protected:
	winrt::Microsoft::UI::Xaml::Window::Closed_revoker m_closedRevoker;
public:
	WindowCloseBlankBackgroundWorkaround(winrt::Microsoft::UI::Xaml::Window const& window, HWND hwnd) :
		m_closedRevoker{ window.Closed(
			winrt::auto_revoke,
			[hwnd](auto&&...)
			{
				ShowWindow(hwnd, SW_HIDE);
				DwmFlush();
			}
		) }
	{
	}

	WindowCloseBlankBackgroundWorkaround(winrt::Microsoft::UI::Xaml::Window const& window) :
		WindowCloseBlankBackgroundWorkaround{window, GetHwnd(window)}
	{
	}
};
