#pragma once
#include "HwndHelper.hpp"

//sunclassId: workaround for m_configuration not able to send inactive state when switching to other window created in the same app package
template<UINT_PTR subclassId>
struct CustomBackdropImplBase
{
	winrt::Microsoft::UI::Xaml::XamlRoot::Changed_revoker m_xamlRootChangedRevoker;
	winrt::Microsoft::UI::Xaml::FrameworkElement::ActualThemeChanged_revoker m_actualThemeChangedRevoker;
	HWND m_hwnd{};
	winrt::Microsoft::UI::Composition::SystemBackdrops::SystemBackdropConfiguration m_configuration{ nullptr };

	constexpr static winrt::Microsoft::UI::Composition::SystemBackdrops::SystemBackdropTheme toBackdropTheme(winrt::Microsoft::UI::Xaml::ElementTheme theme)
	{
		switch (theme)
		{
			case winrt::Microsoft::UI::Xaml::ElementTheme::Default:
				return winrt::Microsoft::UI::Composition::SystemBackdrops::SystemBackdropTheme::Default;
			case winrt::Microsoft::UI::Xaml::ElementTheme::Light:
				return winrt::Microsoft::UI::Composition::SystemBackdrops::SystemBackdropTheme::Light;
			case winrt::Microsoft::UI::Xaml::ElementTheme::Dark:
				return winrt::Microsoft::UI::Composition::SystemBackdrops::SystemBackdropTheme::Dark;
		}
	}

	template<typename DerivedImpl>
	void OnTargetDisconnected(this DerivedImpl& self, winrt::Microsoft::UI::Composition::ICompositionSupportsSystemBackdrop const& connectedTarget)
	{
		self.m_actualThemeChangedRevoker.revoke();
		self.m_xamlRootChangedRevoker.revoke();
		self.disposeController();
		BackdropWindowActiveStateWorkaroundHandler<DerivedImpl, subclassId>::Unset(self.m_hwnd);
	}

	template<typename DerivedImpl>
	void OnTargetConnected(this DerivedImpl& self, winrt::Microsoft::UI::Composition::ICompositionSupportsSystemBackdrop const& connectedTarget, winrt::Microsoft::UI::Xaml::XamlRoot const& xamlRoot)
	{
		self.m_configuration = {};

		//Note: This method will be called before any Property setter get called.
		//So we do not need to apply the properties in this method
		self.makeController(connectedTarget);
		self.m_hwnd = GetHwnd(xamlRoot);
		BackdropWindowActiveStateWorkaroundHandler<DerivedImpl, subclassId>::Set(self.m_hwnd, self);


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