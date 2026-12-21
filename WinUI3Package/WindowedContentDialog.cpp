#include "pch.h"
#include "WindowedContentDialog.h"
#if __has_include("WindowedContentDialog.g.cpp")
#include "WindowedContentDialog.g.cpp"
#endif
#include "VisualTreeHelper.hpp"
#include <winrt/Microsoft.UI.Windowing.h>
#include <HwndHelper.hpp>
#include <wil/resource.h>

namespace winrt::WinUI3Package::implementation
{
    WindowedContentDialog::WindowedContentDialog()
    {
        setContent();
    }

    WindowedContentDialog::WindowedContentDialog(winrt::Microsoft::UI::Xaml::Controls::ContentDialog const& dialog) : m_dialog{dialog}
    {
        setContent();
    }

    winrt::Microsoft::UI::Xaml::Controls::ContentDialog WindowedContentDialog::Content()
    {
        if (!m_dialog)
            m_dialog = {};

        return m_dialog;
    }

    void WindowedContentDialog::Content(winrt::Microsoft::UI::Xaml::Controls::ContentDialog const& value)
    {
        m_dialog = value;
    }

    winrt::Windows::Foundation::IAsyncOperation<winrt::Microsoft::UI::Xaml::Controls::ContentDialogResult> WindowedContentDialog::ShowAsync()
    {
        co_return co_await ShowAsync(nullptr);
    }

    winrt::Windows::Foundation::IAsyncOperation<winrt::Microsoft::UI::Xaml::Controls::ContentDialogResult> WindowedContentDialog::ShowAsync(winrt::Microsoft::UI::Xaml::Window parentWindow)
    {
        //keep this alive
		auto strongThis = get_strong();

        if (!m_placeholder.IsLoaded())
            co_await waitForPlaceholderLoaded();

        m_dialog.Style(winrt::Microsoft::UI::Xaml::Application::Current().Resources().Lookup(winrt::box_value(L"WindowedContentDialogStyle")).as<winrt::Microsoft::UI::Xaml::Style>());
        m_placeholder.Children().ReplaceAll({ winrt::WinUI3Package::WindowCaptionButtonThemeWorkaround{m_window->Window()}, m_dialog});
        m_dialog.XamlRoot(m_placeholder.XamlRoot());
        m_dialog.UpdateLayout(); //necessary for correct window size calculation
        

        /*
            Read the HWND and AppWindow directly instead of through WindowEx.AppWindow()/Hwnd():
            both call prepareToShow(), which shows the window as soon as the render delay is up.
            The window has to stay hidden until its owner is set, otherwise it is shown as an
            ordinary unowned window.
        */
        auto const appWindow = GetAppWindow(m_selfHwnd);
        appWindow.ResizeClient(getDesiredWindowSize());
		auto presenter = appWindow.Presenter().as<winrt::Microsoft::UI::Windowing::OverlappedPresenter>();
		presenter.IsResizable(false);

		if (parentWindow)
		{
			m_window->SetModal(parentWindow);
			centerWindowInParent(appWindow, parentWindow);

			m_window->Closed([parentWindow](auto&&...) { parentWindow.Activate(); });
			syncThemeToParent(parentWindow);

			if (presenter.State() == Microsoft::UI::Windowing::OverlappedPresenterState::Minimized)
			{
				presenter.Restore();

				SwitchToThisWindow(m_selfHwnd, TRUE);
			}
		}

        //This will NOT leak
        appWindow.Closing([strongThis = get_strong()](auto&&, auto&& args)
        {
            if (strongThis->m_isClosingByCode)
                return;

            args.Cancel(true);
            strongThis->m_dialog.Hide();
        });
        m_window->Activate();

        winrt::Microsoft::UI::Xaml::Controls::ContentDialogResult result = winrt::Microsoft::UI::Xaml::Controls::ContentDialogResult::None;
        try
        {
            result = co_await m_dialog.ShowAsync();
        }
        catch (...)
        {
            // If the dialog is canceled or the window is closed externally, ShowAsync might throw.
        }

        m_isClosingByCode = true;
        m_window->Close();
        m_isClosingByCode = false;

        co_return result;
    }

    winrt::Windows::Foundation::IAsyncOperation<winrt::Microsoft::UI::Xaml::Controls::ContentDialogResult> WindowedContentDialog::ShowAsync(winrt::Microsoft::UI::Xaml::Window parentWindow, winrt::WinUI3Package::UnderlayMode underlay)
    {
        UnderlayElement underlayPopup{ nullptr };
        switch (underlay)
        {
            case UnderlayMode::Smoke:
            {
                winrt::Microsoft::UI::Xaml::Shapes::Rectangle border;
                border.Fill(winrt::Microsoft::UI::Xaml::Application::Current().Resources().Lookup(winrt::box_value(L"ContentDialogSmokeFill")).as<winrt::Microsoft::UI::Xaml::Media::Brush>());
                border.Opacity(0.5);
                underlayPopup = UnderlayElement{ parentWindow.Content().XamlRoot(), border };
                break;
            }
            case UnderlayMode::Blur:
            {
                underlayPopup = UnderlayElement{ parentWindow.Content().XamlRoot(), winrt::WinUI3Package::HostBackdropVisual{} };
                break;
            }
            default:
                break;
        }
        auto closeUnderlay = wil::scope_exit([&underlayPopup] 
        {
            try
            {
                if (underlayPopup)
                    underlayPopup.IsOpen(false);
            }
            catch (...)
            {
            }
        });
        co_return co_await ShowAsync(parentWindow);
    }

    winrt::Windows::Graphics::SizeInt32 WindowedContentDialog::getDesiredWindowSize()
    {
        auto backgroundElement = VisualTreeHelper::FindVisualChildByName<winrt::Microsoft::UI::Xaml::FrameworkElement>(m_dialog, L"BackgroundElement");
        m_acrylicBackground = VisualTreeHelper::FindVisualChildByType<winrt::WinUI3Package::AcrylicVisual>(m_dialog);
        auto commandSpace = VisualTreeHelper::FindVisualChildByName<winrt::Microsoft::UI::Xaml::Controls::Grid>(m_dialog, L"CommandSpace");
        auto primaryButton = VisualTreeHelper::FindVisualChildByName<winrt::Microsoft::UI::Xaml::Controls::Button>(m_dialog, L"PrimaryButton");
        auto secondaryButton = VisualTreeHelper::FindVisualChildByName<winrt::Microsoft::UI::Xaml::Controls::Button>(m_dialog, L"SecondaryButton");
        auto closeButton = VisualTreeHelper::FindVisualChildByName<winrt::Microsoft::UI::Xaml::Controls::Button>(m_dialog, L"CloseButton");
        float width = 320.0f;
        float height = 200.0f;
        auto const availableSize = winrt::Windows::Foundation::Size{
            std::numeric_limits<float>::infinity(),
            std::numeric_limits<float>::infinity()
        };
        if (backgroundElement)
        {
            backgroundElement.Measure(availableSize);
            auto desiredSize = backgroundElement.DesiredSize();
            if (desiredSize.Width > 0 && desiredSize.Height > 0)
            {
                width = desiredSize.Width;
                height = desiredSize.Height;
            }
        }

        if (commandSpace)
        {
            int buttonCount = 0;
            double longestButtonWidth = 0.0;

            auto measureButton = [&buttonCount, &longestButtonWidth, availableSize](winrt::Microsoft::UI::Xaml::Controls::Button const& button, winrt::hstring const& text)
            {
                if (!button || text.empty())
                {
                    return;
                }

                button.Measure(availableSize);
                longestButtonWidth = (std::max)(longestButtonWidth, static_cast<double>(button.DesiredSize().Width));
                ++buttonCount;
            };

            measureButton(primaryButton, m_dialog.PrimaryButtonText());
            measureButton(secondaryButton, m_dialog.SecondaryButtonText());
            measureButton(closeButton, m_dialog.CloseButtonText());

            if (buttonCount > 0)
            {
                auto const resources = winrt::Microsoft::UI::Xaml::Application::Current().Resources();
                auto const buttonMaxWidth = winrt::unbox_value<double>(resources.Lookup(winrt::box_value(L"ContentDialogButtonMaxWidth")));
                auto const buttonSpacing = buttonCount > 1
                    ? winrt::unbox_value<winrt::Microsoft::UI::Xaml::GridLength>(resources.Lookup(winrt::box_value(L"ContentDialogButtonSpacing"))).Value
                    : 0.0;
                auto const padding = commandSpace.Padding();
                auto const commandWidth = padding.Left + padding.Right + buttonCount * (std::min)(longestButtonWidth, buttonMaxWidth) + (buttonCount - 1) * buttonSpacing;
                width = static_cast<float>((std::max)(static_cast<double>(width), commandWidth));
            }
        }

        width = (std::max)(width, 320.0f);
        height = (std::max)(height, 200.0f);

        auto const scale = m_placeholder.XamlRoot().RasterizationScale();
        return 
        {
             static_cast<int32_t>(width * scale),
             static_cast<int32_t>(height * scale)
		};
    }

    void WindowedContentDialog::setContent()
    {
        static bool resourceAdded = [] {
            winrt::Microsoft::UI::Xaml::ResourceDictionary resources;
            resources.Source(winrt::Windows::Foundation::Uri{ L"ms-appx:///WinUI3Package/WindowedContentDialog_Resource.xaml" });
			winrt::Microsoft::UI::Xaml::Application::Current().Resources().MergedDictionaries().Append(resources);
            return true;
        }();

        m_window->Content(m_placeholder);
        m_window->ExtendsContentIntoTitleBar(true);
		m_nonResizableWorkaround.Window(m_window->Window());
    }

    void WindowedContentDialog::centerWindowInParent(winrt::Microsoft::UI::Windowing::AppWindow const& appWindow, winrt::Microsoft::UI::Xaml::Window const& parentWindow)
    {
        auto const parentHwnd = GetHwnd(parentWindow);
        RECT parentRect;
        GetWindowRect(parentHwnd, &parentRect);

        auto const windowSize = appWindow.Size();
        RECT windowRect
        {
            .left = parentRect.left + (parentRect.right - parentRect.left - windowSize.Width) / 2,
            .top = parentRect.top + (parentRect.bottom - parentRect.top - windowSize.Height) / 2
        };
        windowRect.right = windowRect.left + windowSize.Width;
        windowRect.bottom = windowRect.top + windowSize.Height;
        windowRect = ClampWindowRect(windowRect);

        appWindow.Move({ windowRect.left, windowRect.top });
    }

    winrt::Windows::Foundation::IAsyncAction WindowedContentDialog::waitForPlaceholderLoaded()
    {
        winrt::handle loadedEvent{ CreateEventW(nullptr, TRUE, FALSE, nullptr) };
        auto token = m_placeholder.Loaded([hEvent = loadedEvent.get()](auto&&...) { SetEvent(hEvent); });
        co_await winrt::resume_on_signal(loadedEvent.get());
        m_placeholder.Loaded(token);
        co_await wil::resume_foreground(m_window->DispatcherQueue());
    }

    void WindowedContentDialog::syncThemeToParent(winrt::Microsoft::UI::Xaml::Window const& parent)
    {
        auto content = parent.Content();
        if (!content)
            return;

        if (auto element = content.try_as<winrt::Microsoft::UI::Xaml::FrameworkElement>())
        {
            auto const theme = element.ActualTheme();
            m_placeholder.RequestedTheme(theme);
            m_acrylicBackground.RequestedTheme(theme);
            m_themeChangedRevoker = element.ActualThemeChanged(winrt::auto_revoke, [this](winrt::Microsoft::UI::Xaml::FrameworkElement const& sender, auto&&...)
            {
                auto const theme = sender.ActualTheme();
                m_placeholder.RequestedTheme(theme);
                m_acrylicBackground.RequestedTheme(theme);
            });
        }
    }
}
