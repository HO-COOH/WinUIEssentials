#pragma once
#include "HwndHelper.hpp"
#include <WindowSubclass.hpp>

//sunclassId: workaround for m_configuration not able to send inactive state when switching to other window created in the same app package
template<typename Derived>
struct CustomBackdropImplBase
{
	LRESULT CALLBACK windowActiveStateWorkaroundHandler(
		HWND hWnd,
		UINT uMsg,
		WPARAM wParam,
		LPARAM lParam)
	{
		if (uMsg == WM_SETFOCUS || (uMsg == WM_NCACTIVATE && wParam))
		{
			auto& self = static_cast<Derived&>(*this);
			self.m_configuration.IsInputActive(true);
		}
		else if (uMsg == WM_KILLFOCUS || (uMsg == WM_NCACTIVATE && !wParam))
		{
			auto& self = static_cast<Derived&>(*this);
			self.m_configuration.IsInputActive(self.EnableWhenInactive());
		}
		return DefSubclassProc(hWnd, uMsg, wParam, lParam);
	}

	WindowSubclass<CustomBackdropImplBase, &CustomBackdropImplBase::windowActiveStateWorkaroundHandler> m_windowSubclass{ this };
	winrt::Microsoft::UI::Xaml::XamlRoot::Changed_revoker m_xamlRootChangedRevoker;
	winrt::Microsoft::UI::Xaml::FrameworkElement::ActualThemeChanged_revoker m_actualThemeChangedRevoker;
	winrt::Microsoft::UI::Composition::SystemBackdrops::SystemBackdropConfiguration m_configuration{ nullptr };

	using DerivedType = Derived;

	constexpr static winrt::Microsoft::UI::Composition::SystemBackdrops::SystemBackdropTheme toBackdropTheme(winrt::Microsoft::UI::Xaml::ElementTheme theme)
	{
		switch (theme)
		{
			case winrt::Microsoft::UI::Xaml::ElementTheme::Light:
				return winrt::Microsoft::UI::Composition::SystemBackdrops::SystemBackdropTheme::Light;
			case winrt::Microsoft::UI::Xaml::ElementTheme::Dark:
				return winrt::Microsoft::UI::Composition::SystemBackdrops::SystemBackdropTheme::Dark;
			default:
				return winrt::Microsoft::UI::Composition::SystemBackdrops::SystemBackdropTheme::Default;
		}
	}

	template<typename DerivedImpl>
	void OnTargetDisconnected(this DerivedImpl& self, winrt::Microsoft::UI::Composition::ICompositionSupportsSystemBackdrop const& connectedTarget)
	{
		self.m_actualThemeChangedRevoker.revoke();
		self.m_xamlRootChangedRevoker.revoke();
		self.disposeController();
		self.m_windowSubclass = nullptr;
	}

	template<typename DerivedImpl>
	void OnTargetConnected(this DerivedImpl& self, winrt::Microsoft::UI::Composition::ICompositionSupportsSystemBackdrop const& connectedTarget, winrt::Microsoft::UI::Xaml::XamlRoot const& xamlRoot)
	{
		self.m_configuration = {};

		//Note: This method will be called before any Property setter get called.
		//So we do not need to apply the properties in this method
		self.makeController(connectedTarget);
		self.m_windowSubclass = GetHwnd(xamlRoot);


		self.m_xamlRootChangedRevoker = xamlRoot.Changed(winrt::auto_revoke, [&self](winrt::Microsoft::UI::Xaml::XamlRoot const& root, auto&&)
		{
			if (auto content = root.Content(); content != nullptr)
			{
				auto element = content.as<winrt::Microsoft::UI::Xaml::FrameworkElement>();
				self.changeTheme(content.as<winrt::Microsoft::UI::Xaml::FrameworkElement>().ActualTheme());
				self.m_actualThemeChangedRevoker = element.ActualThemeChanged(winrt::auto_revoke, [&self](winrt::Microsoft::UI::Xaml::FrameworkElement const& element, auto&&...)
				{
					self.changeTheme(element.ActualTheme());
				});
			}
		});
	}

	void changeTheme(winrt::Microsoft::UI::Xaml::ElementTheme theme)
	{
		m_configuration.Theme(toBackdropTheme(theme));
	}
};