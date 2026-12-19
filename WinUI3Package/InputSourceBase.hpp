#pragma once
#include <Windows.h>

namespace winrt::WinUI3Package::implementation
{
	struct ModernWindowCaptionButtonToolTip;
}

/*
	The derived class must provide a WindowSubclass member named `m_subclass` that converts to its HWND,
	and be a friend of InputSourceBase
*/
class InputSourceBase
{
protected:
	constexpr InputSourceBase(winrt::WinUI3Package::implementation::ModernWindowCaptionButtonToolTip& tooltip) : m_captionButtonTooltip{ tooltip }
	{
	}

	[[nodiscard]] bool isPointerOver(this auto const& self)
	{
		POINT cursor{};
		if (!GetCursorPos(&cursor))
			return false;
		return WindowFromPoint(cursor) == static_cast<HWND>(self.m_subclass);
	}

	void onPointerPressed();

	winrt::WinUI3Package::implementation::ModernWindowCaptionButtonToolTip& m_captionButtonTooltip;
};
