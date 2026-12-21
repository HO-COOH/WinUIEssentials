#pragma once
#include "HwndHelper.hpp"

class ModalWindowBase
{
	winrt::Microsoft::UI::Xaml::Window::Closed_revoker m_closedRevoker;
	winrt::Microsoft::UI::Xaml::Window::Activated_revoker m_activatedRevoker;
protected:
	winrt::weak_ref<winrt::Microsoft::UI::Xaml::Window> m_parent;
public:
	/*
		Makes the window modal to parent: parent becomes the owner and is re-activated when the
		window closes. The modal state itself is applied on first activation, because IsModal set
		while the window is still hidden does not disable the owner window.
	*/
	void SetModal(this auto&& self, winrt::Microsoft::UI::Xaml::Window const& parent)
	{
		self.m_parent = parent;
		self.m_closedRevoker = self.Closed(winrt::auto_revoke, [&self](auto&&...) {
			if (auto parent = self.m_parent.get())
				parent.Activate();
		});

		SetWindowLongPtr(GetHwnd(self), GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(GetHwnd(parent)));

		self.m_activatedRevoker = self.Activated(winrt::auto_revoke, [&self](auto&&...) {
			self.m_activatedRevoker.revoke();

			if (!self.m_parent.get())
				return;

			self.AppWindow().Presenter().as<winrt::Microsoft::UI::Windowing::OverlappedPresenter>().IsModal(true);
		});
	}
};
