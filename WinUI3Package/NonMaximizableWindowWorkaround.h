#pragma once

#include "NonMaximizableWindowWorkaround.g.h"
#include "WindowSubclass.hpp"

namespace winrt::WinUI3Package::implementation
{
    struct NonMaximizableWindowWorkaround : NonMaximizableWindowWorkaroundT<NonMaximizableWindowWorkaround>
    {
        NonMaximizableWindowWorkaround() = default;
		NonMaximizableWindowWorkaround(winrt::Microsoft::UI::Xaml::Window const& window, bool isMaximizable);

        winrt::Microsoft::UI::Xaml::Window Window();
        void Window(winrt::Microsoft::UI::Xaml::Window const& value);

        bool IsMaximizable();
        void IsMaximizable(bool value);
    private:
        LRESULT subclassProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

        std::optional<bool> m_isMaximizable;
        WindowSubclass<NonMaximizableWindowWorkaround, &NonMaximizableWindowWorkaround::subclassProc> m_subclass{ this };
    };
}

namespace winrt::WinUI3Package::factory_implementation
{
    struct NonMaximizableWindowWorkaround : NonMaximizableWindowWorkaroundT<NonMaximizableWindowWorkaround, implementation::NonMaximizableWindowWorkaround>
    {
    };
}
