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
        static LRESULT CALLBACK subclassProc(
            HWND hwnd,
            UINT msg,
            WPARAM wparam,
            LPARAM lparam,
            UINT_PTR uIdSubclass,
            DWORD_PTR dwRefData
        );

        std::optional<bool> m_isMaximizable;
        WindowSubclass<&subclassProc> m_subclass{ this };
    };
}

namespace winrt::WinUI3Package::factory_implementation
{
    struct NonMaximizableWindowWorkaround : NonMaximizableWindowWorkaroundT<NonMaximizableWindowWorkaround, implementation::NonMaximizableWindowWorkaround>
    {
    };
}
