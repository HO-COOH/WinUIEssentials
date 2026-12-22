#pragma once

#include "DelayWindowCloseWorkaround.g.h"
#include <WindowSubclass.hpp>

namespace winrt::WinUI3Package::implementation
{
    struct DelayWindowCloseWorkaround : DelayWindowCloseWorkaroundT<DelayWindowCloseWorkaround>
    {
        DelayWindowCloseWorkaround() = default;
        DelayWindowCloseWorkaround(winrt::Microsoft::UI::Xaml::Window const& window);

        winrt::Microsoft::UI::Xaml::Window Window();
        void Window(winrt::Microsoft::UI::Xaml::Window const& window);
    private:
        winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer m_closeTimer{ nullptr };
        winrt::event_token m_closeTimerRevoker{};
        winrt::weak_ref<winrt::Microsoft::UI::Xaml::Window> m_windowRef;

        bool onWM_Close(); //return whether to intercept window close
        void onWM_NCDestroy();
        LRESULT subProc(
            HWND hwnd,
            UINT msg,
            WPARAM wparam,
            LPARAM lparam
        );

        WindowSubclass<DelayWindowCloseWorkaround, &DelayWindowCloseWorkaround::subProc> m_subclass{ this };
    };
}

namespace winrt::WinUI3Package::factory_implementation
{
    struct DelayWindowCloseWorkaround : DelayWindowCloseWorkaroundT<DelayWindowCloseWorkaround, implementation::DelayWindowCloseWorkaround>
    {
    };
}
