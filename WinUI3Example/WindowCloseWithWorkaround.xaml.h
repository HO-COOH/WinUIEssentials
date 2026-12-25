#pragma once

#include "WindowCloseWithWorkaround.g.h"

namespace winrt::WinUI3Example::implementation
{
    struct WindowCloseWithoutWorkaround;

    struct WindowCloseWithWorkaround : WindowCloseWithWorkaroundT<WindowCloseWithWorkaround>
    {
        winrt::weak_ref<WindowCloseWithoutWorkaround> m_comparison;
        void Button_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
    };
}
