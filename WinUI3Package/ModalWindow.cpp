#include "pch.h"
#include "ModalWindow.h"
#if __has_include("ModalWindow.g.cpp")
#include "ModalWindow.g.cpp"
#endif

namespace winrt::WinUI3Package::implementation
{
	ModalWindow::ModalWindow(winrt::Microsoft::UI::Xaml::Window const& parent)
	{
		SetModal(parent);

		m_activatedRevoker = Activated(winrt::auto_revoke, [this](auto&, winrt::Microsoft::UI::Xaml::WindowActivatedEventArgs const& arg)
		{
			m_activatedRevoker.revoke();
			AppWindow().Show();
		});
	}
}
