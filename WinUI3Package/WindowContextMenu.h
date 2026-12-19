#pragma once

#include "WindowContextMenu.g.h"
#include "WindowContextMenuBase.hpp"

namespace winrt::WinUI3Package::implementation
{
    struct WindowContextMenu :
        WindowContextMenuT<WindowContextMenu>,
        WindowContextMenuBase<WindowContextMenu>
    {
		WindowContextMenu() = default;
		WindowContextMenu(winrt::Microsoft::UI::Xaml::Controls::MenuFlyout const& menu, winrt::Microsoft::UI::Xaml::Window const& window);

        winrt::Microsoft::UI::Xaml::Controls::MenuFlyout Menu();
        void Menu(winrt::Microsoft::UI::Xaml::Controls::MenuFlyout const& value);
    private:
        friend class WindowContextMenuBase<WindowContextMenu>;

        constexpr void onSubclassMessage(UINT, WPARAM, LPARAM)
        {
        }

        winrt::Microsoft::UI::Xaml::Controls::MenuFlyout m_menu{ nullptr };
    };
}

namespace winrt::WinUI3Package::factory_implementation
{
    struct WindowContextMenu : WindowContextMenuT<WindowContextMenu, implementation::WindowContextMenu>
    {
    };
}
