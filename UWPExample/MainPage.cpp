#include "pch.h"
#include "MainPage.h"
#include "MainPage.g.cpp"


namespace winrt::UWPExample::implementation
{
	MainPage::MainPage()
	{
		winrt::Windows::ApplicationModel::Core::CoreApplication::GetCurrentView().TitleBar().ExtendViewIntoTitleBar(true);
		auto titlebar = winrt::Windows::UI::ViewManagement::ApplicationView::GetForCurrentView().TitleBar();
		titlebar.ButtonBackgroundColor(winrt::Windows::UI::Colors::Transparent());
		titlebar.ButtonInactiveBackgroundColor(winrt::Windows::UI::Colors::Transparent());
	}

	void MainPage::NavigationView_SelectionChanged(
		winrt::Microsoft::UI::Xaml::Controls::NavigationView const& sender, 
		winrt::Microsoft::UI::Xaml::Controls::NavigationViewSelectionChangedEventArgs const& args)
	{
		auto const frame = ContentFrame();
		if (args.IsSettingsSelected())
		{
			if (frame.CurrentSourcePageType().Name != winrt::name_of<UWPExample::AboutPage>())
				frame.Navigate(winrt::xaml_typename<UWPExample::AboutPage>());
			return;
		}

		if (auto tag = args.SelectedItemContainer().Tag())
		{
			auto const type = winrt::unbox_value<winrt::Windows::UI::Xaml::Interop::TypeName>(tag);
			if (frame.CurrentSourcePageType().Name != type.Name)
				frame.Navigate(type);
		}
	}

	winrt::hstring MainPage::WindowTitle()
	{
#if (defined DEBUG) || (defined _DEBUG)
		return L"WinUIEssentials.UWPExample(Dev)";
#else
		return L"WinUIEssentials.UWPExample";
#endif
	}


	void MainPage::FooterMenuItemsHost_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::UI::Xaml::RoutedEventArgs const&)
	{
		auto itemsRepeater = sender.as<winrt::Microsoft::UI::Xaml::Controls::ItemsRepeater>();
		auto items = itemsRepeater.ItemsSource().as<winrt::Windows::Foundation::Collections::IVector<winrt::Windows::Foundation::IInspectable>>();
		auto settingsButton = items.GetAt(1).as<winrt::Microsoft::UI::Xaml::Controls::NavigationViewItem>();
		settingsButton.Content(winrt::box_value(L"About"));
		if (ContentFrame().CurrentSourcePageType().Name == winrt::name_of<UWPExample::AboutPage>())
			NavView().SelectedItem(settingsButton);
	}

	void MainPage::AutoSuggestBox_QuerySubmitted(
		winrt::Windows::UI::Xaml::Controls::AutoSuggestBox const&,
		winrt::Windows::UI::Xaml::Controls::AutoSuggestBoxQuerySubmittedEventArgs const& args)
	{
		m_navigationHelper.OnAutoSuggestBoxQuerySubmitted(args, NavView());
	}

	void MainPage::AutoSuggestBox_TextChanged(
		winrt::Windows::UI::Xaml::Controls::AutoSuggestBox const& sender,
		winrt::Windows::UI::Xaml::Controls::AutoSuggestBoxTextChangedEventArgs const& args)
	{
		if (args.Reason() != winrt::Windows::UI::Xaml::Controls::AutoSuggestionBoxTextChangeReason::UserInput)
			return;

		m_navigationHelper.OnAutoSuggestBoxTextChanged(sender);
	}

}
