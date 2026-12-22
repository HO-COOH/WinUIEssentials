// Copyright (c) Microsoft Corporation and Contributors.
// Licensed under the MIT License.

#include "pch.h"
#include "MainWindow.xaml.h"
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif
#include <HwndHelper.hpp>
#include <wil/cppwinrt.h>
#include <LayoutUpdateAwaiter.hpp>
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <winrt/Windows.System.h>

// To learn more about WinUI, the WinUI project structure,
// and more about our project templates, see: http://aka.ms/winui-project-info.

namespace winrt::WinUI3Example::implementation
{
	HWND MainWindow::Hwnd;

	MainWindow::MainWindow()
	{
		Hwnd = GetHwnd(Window());
	}

	void MainWindow::NavigationView_SelectionChanged(
		winrt::Microsoft::UI::Xaml::Controls::NavigationView const&,
		winrt::Microsoft::UI::Xaml::Controls::NavigationViewSelectionChangedEventArgs const& args)
	{
		auto const frame = ContentFrame();
		if (args.IsSettingsSelected())
		{
			if (frame.CurrentSourcePageType().Name != winrt::name_of<WinUI3Example::AboutPage>())
			{
				frame.Navigate(winrt::xaml_typename<WinUI3Example::AboutPage>());
				ComponentsList().ItemsSource(nullptr);
			}
			return;
		}

		if (auto const container = args.SelectedItemContainer())
		{
			if (auto const tag = container.Tag())
			{
				auto const type = winrt::unbox_value<winrt::Windows::UI::Xaml::Interop::TypeName>(tag);
				if (frame.CurrentSourcePageType().Name != type.Name)
					frame.Navigate(type);
			}
		}
	}

	void winrt::WinUI3Example::implementation::MainWindow::ExitItem_Click(
		winrt::Windows::Foundation::IInspectable const&, 
		winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
	{
		//ExitProcess(0);
		MainIcon().Remove();
		winrt::Microsoft::UI::Xaml::Application::Current().Exit();
	}

	void MainWindow::WindowEx_Closed(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::WindowEventArgs const&)
	{
		MainIcon().Remove();
	}

	void MainWindow::WindowEx_Activated(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::WindowActivatedEventArgs const& args)
	{
		TitleBarTextBlock().Opacity(args.WindowActivationState() == winrt::Microsoft::UI::Xaml::WindowActivationState::Deactivated ? 0.5f : 1.0f);
	}

	void MainWindow::FooterMenuItemsHost_Loaded(
		winrt::Windows::Foundation::IInspectable const& sender, 
		winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
	{
		auto itemsRepeater = sender.as<winrt::Microsoft::UI::Xaml::Controls::ItemsRepeater>();
		auto items = itemsRepeater.ItemsSource().as<winrt::Windows::Foundation::Collections::IVector<winrt::Windows::Foundation::IInspectable>>();
		auto settingsButton = items.GetAt(1).as<winrt::Microsoft::UI::Xaml::Controls::NavigationViewItem>();
		settingsButton.Content(winrt::box_value(L"About"));
		if (ContentFrame().CurrentSourcePageType().Name == winrt::name_of<WinUI3Example::AboutPage>())
			NavView().SelectedItem(settingsButton);
	}


	winrt::Windows::Foundation::IAsyncAction MainWindow::MoreButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
	{
		auto target = PageSourceContentButton();
		auto button = MoreButton();

		button.IsHitTestVisible(false);
		target.IsHitTestVisible(false);

		button.ReleasePointerCaptures();
		winrt::Microsoft::UI::Xaml::VisualStateManager::GoToState(button, L"Normal", false);
		winrt::Microsoft::UI::Xaml::VisualStateManager::GoToState(target, L"Normal", false);

		if (target.Visibility() == winrt::Microsoft::UI::Xaml::Visibility::Collapsed)
		{
			target.Visibility(winrt::Microsoft::UI::Xaml::Visibility::Visible);
			co_await LayoutUpdateAwaiter{ target };
		}

		m_sourceButtonAnimations.CreateForwardPass(button, target);
		m_sourceButtonAnimations.Play();
	}

	void MainWindow::PageSourceContentButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
	{

	}

	winrt::Windows::Foundation::Uri MainWindow::GetXamlUrl(winrt::hstring const& name)
	{
		return winrt::Windows::Foundation::Uri{ std::format(L"https://github.com/HO-COOH/WinUIEssentials/blob/master/WinUI3Package/{}.xaml", name) };
	}


	void MainWindow::RootGrid_Loaded(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
	{
		auto const timeDiffMilliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - AppStartTime);
		TitleBarTextBlock().Text(winrt::hstring{ std::format(L"{}   StartTime: {}", WindowTitle(), timeDiffMilliseconds) });
	}

	void MainWindow::GithubFlyoutItem_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
	{
		winrt::Windows::System::Launcher::LaunchUriAsync(winrt::Windows::Foundation::Uri{ L"https://github.com/HO-COOH/WinUIEssentials" });
	}

	void MainWindow::StoreFlyoutItem_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
	{
		winrt::Windows::System::Launcher::LaunchUriAsync(winrt::Windows::Foundation::Uri{ L"ms-windows-store://pdp/?productid=9PCC690BCMT9" });
	}

	void MainWindow::AutoSuggestBox_QuerySubmitted(
		winrt::Microsoft::UI::Xaml::Controls::AutoSuggestBox const&,
		winrt::Microsoft::UI::Xaml::Controls::AutoSuggestBoxQuerySubmittedEventArgs const& args)
	{
		m_navigationHelper.OnAutoSuggestBoxQuerySubmitted(args, NavView());
	}

	void MainWindow::AutoSuggestBox_TextChanged(
		winrt::Microsoft::UI::Xaml::Controls::AutoSuggestBox const& sender,
		winrt::Microsoft::UI::Xaml::Controls::AutoSuggestBoxTextChangedEventArgs const& args)
	{
		if (args.Reason() != winrt::Microsoft::UI::Xaml::Controls::AutoSuggestionBoxTextChangeReason::UserInput)
			return;

		m_navigationHelper.OnAutoSuggestBoxTextChanged(sender);
	}

}
