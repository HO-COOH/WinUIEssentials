#include "pch.h"
#include "WindowContextMenu.h"
#if __has_include("WindowContextMenu.g.cpp")
#include "WindowContextMenu.g.cpp"
#endif

namespace winrt::WinUI3Package::implementation
{
    WindowContextMenu::WindowContextMenu(winrt::Microsoft::UI::Xaml::Controls::MenuFlyout const& menu, winrt::Microsoft::UI::Xaml::Window const& window) : m_menu{ menu }
    {
        Window(window);
    }

    winrt::Microsoft::UI::Xaml::Controls::MenuFlyout WindowContextMenu::Menu()
    {
        return m_menu;
    }

    void WindowContextMenu::Menu(winrt::Microsoft::UI::Xaml::Controls::MenuFlyout const& value)
    {
        m_menu = value;
    }
}
