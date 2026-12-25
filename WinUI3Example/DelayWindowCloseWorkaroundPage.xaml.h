#pragma once

#include "DelayWindowCloseWorkaroundPage.g.h"

namespace winrt::WinUI3Example::implementation
{
    struct DelayWindowCloseWorkaroundPage : DelayWindowCloseWorkaroundPageT<DelayWindowCloseWorkaroundPage>
    {
        void Button_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void Button_Click_1(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
    };
}

namespace winrt::WinUI3Example::factory_implementation
{
    struct DelayWindowCloseWorkaroundPage : DelayWindowCloseWorkaroundPageT<DelayWindowCloseWorkaroundPage, implementation::DelayWindowCloseWorkaroundPage>
    {
    };
}
