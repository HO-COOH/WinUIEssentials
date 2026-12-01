#pragma once
#include "HwndHelper.hpp"
#include <winrt/Microsoft.UI.Input.h>

class ModalWindowBase
{
	winrt::Microsoft::UI::Xaml::Window::Closed_revoker m_closedRevoker;
	winrt::Microsoft::UI::Input::InputPointerSource m_selfPointerSource{ nullptr };
	winrt::Microsoft::UI::Input::InputPointerSource m_parentPointerSource{ nullptr };
	winrt::event_token m_selfPointerEnteredToken{};
	winrt::event_token m_parentPointerExitedToken{};

	bool m_isPending{};

	[[nodiscard]] static bool isCursorOver(HWND root);
	void clearHandlers();

	void applyModalDeferred(this auto&& self)
	{
		if (!self.m_isPending)
			return;

		self.clearHandlers();
		self.DispatcherQueue().TryEnqueue([strong = self.get_strong()]{
			if (!std::exchange(strong->m_isPending, false))
				return;

			strong->AppWindow().Presenter().as<winrt::Microsoft::UI::Windowing::OverlappedPresenter>().IsModal(true);
		});
	}

	void findPointerSource(HWND self, HWND parent);
protected:
	winrt::weak_ref<winrt::Microsoft::UI::Xaml::Window> m_parent;
	~ModalWindowBase();
public:
	void SetModal(this auto&& self, winrt::Microsoft::UI::Xaml::Window const& parent)
	{
		self.m_parent = parent;
		self.m_closedRevoker = self.Closed(winrt::auto_revoke, [&self](auto&&...) {
			self.m_isPending = false;
			self.clearHandlers();
			if (auto parent = self.m_parent.get())
				parent.Activate();
		});


		auto const selfHwnd = GetHwnd(self);
		auto const ownerHwnd = GetHwnd(parent);

		SetWindowLongPtr(selfHwnd, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(ownerHwnd));

		if (!isCursorOver(ownerHwnd))
		{
			self.AppWindow().Presenter().as<winrt::Microsoft::UI::Windowing::OverlappedPresenter>().IsModal(true);
			return;
		}

		self.findPointerSource(selfHwnd, ownerHwnd);
		if (!self.m_parentPointerSource)
		{
			self.AppWindow().Presenter().as<winrt::Microsoft::UI::Windowing::OverlappedPresenter>().IsModal(true);
			return;
		}

		self.m_isPending = true;
		self.m_parentPointerExitedToken = self.m_parentPointerSource.PointerExited([&self](auto&&...) {
			self.applyModalDeferred();
		});
		if (self.m_selfPointerSource)
		{
			self.m_selfPointerEnteredToken = self.m_selfPointerSource.PointerEntered([&self](auto&&...) {
				self.applyModalDeferred();
			});
		}
	}
};