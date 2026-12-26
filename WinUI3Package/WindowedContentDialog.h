#pragma once

#include "WindowedContentDialog.g.h"
#include "UnderlayElement.h"
#include "WindowEx.h"

namespace winrt::WinUI3Package::implementation
{
    struct WindowedContentDialog : WindowedContentDialogT<WindowedContentDialog>
    {
        WindowedContentDialog();
		WindowedContentDialog(winrt::Microsoft::UI::Xaml::Controls::ContentDialog const& m_dialog);

        winrt::Microsoft::UI::Xaml::Controls::ContentDialog Content();
        void Content(winrt::Microsoft::UI::Xaml::Controls::ContentDialog const& value);

        winrt::Windows::Foundation::IAsyncOperation<winrt::Microsoft::UI::Xaml::Controls::ContentDialogResult> ShowAsync();
        winrt::Windows::Foundation::IAsyncOperation<winrt::Microsoft::UI::Xaml::Controls::ContentDialogResult> ShowAsync(winrt::Microsoft::UI::Xaml::Window parentWindow);
        winrt::Windows::Foundation::IAsyncOperation<winrt::Microsoft::UI::Xaml::Controls::ContentDialogResult> ShowAsync(
            winrt::Microsoft::UI::Xaml::Window parentWindow,
            winrt::WinUI3Package::UnderlayMode underlay
        );
    private:
        winrt::com_ptr<WindowEx> m_window = winrt::make_self<WindowEx>();
        HWND const m_selfHwnd = GetHwnd(m_window->Window());
        winrt::WinUI3Package::ModernStandardWindowContextMenu m_modernMenu{ m_window->Window()};
		winrt::WinUI3Package::NonMaximizableWindowWorkaround m_nonResizableWorkaround{ m_window->Window(), false};
        winrt::WinUI3Package::DelayWindowCloseWorkaround m_delayClose{ m_window->Window() };
        winrt::Microsoft::UI::Xaml::Controls::Grid m_placeholder;
        winrt::Microsoft::UI::Xaml::Controls::ContentDialog m_dialog{ nullptr };
        winrt::Microsoft::UI::Xaml::FrameworkElement::ActualThemeChanged_revoker m_themeChangedRevoker;
        winrt::Microsoft::UI::Xaml::FrameworkElement m_acrylicBackground{ nullptr };

        bool m_isClosingByCode{ false };

        winrt::Windows::Graphics::SizeInt32 getDesiredWindowSize();
        void setContent();
        void centerWindowInParent(
            winrt::Microsoft::UI::Windowing::AppWindow const& appWindow,
            winrt::Microsoft::UI::Xaml::Window const& parentWindow
        );
        winrt::Windows::Foundation::IAsyncAction waitForPlaceholderLoaded();
        void syncThemeToParent(winrt::Microsoft::UI::Xaml::Window const& parent);
    };
}

namespace winrt::WinUI3Package::factory_implementation
{
    struct WindowedContentDialog : WindowedContentDialogT<WindowedContentDialog, implementation::WindowedContentDialog>
    {
    };
}
