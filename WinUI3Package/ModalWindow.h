#pragma once

#include "ModalWindow.g.h"
#include "ModalWindowBase.hpp"

namespace winrt::WinUI3Package::implementation
{
	struct ModalWindow : ModalWindowT<ModalWindow>, ModalWindowBase
	{
		ModalWindow() = default;
		ModalWindow(winrt::Microsoft::UI::Xaml::Window const& parent);
	private:
		winrt::Microsoft::UI::Xaml::Window::Activated_revoker m_activatedRevoker;
	};
}

namespace winrt::WinUI3Package::factory_implementation
{
	struct ModalWindow : ModalWindowT<ModalWindow, implementation::ModalWindow>
	{
	};
}
