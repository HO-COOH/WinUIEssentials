#pragma once

#include "WindowCloseWithoutWorkaround.g.h"

namespace winrt::WinUI3Example::implementation
{
    struct WindowCloseWithWorkaround;

    struct WindowCloseWithoutWorkaround : WindowCloseWithoutWorkaroundT<WindowCloseWithoutWorkaround>
    {
        winrt::weak_ref<WindowCloseWithWorkaround> m_comparison;
        void Button_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
    };
}
