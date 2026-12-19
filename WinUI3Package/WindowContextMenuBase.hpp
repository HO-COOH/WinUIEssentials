#pragma once
#include <winrt/Microsoft.UI.Content.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include <winrt/Microsoft.UI.Xaml.Input.h>
#include <winrt/Microsoft.UI.Windowing.h>
#include <HwndHelper.hpp>
#include <utility>
#include <WindowSubclass.hpp>
#include "MenuFlyoutItemPaddingWorkaroundWrapper.hpp"
#include "WindowContextMenuUtils.h"

template<typename Derived>
class WindowContextMenuBase : protected MenuFlyoutItemPaddingWorkaroundWrapper
{
public:
    winrt::Microsoft::UI::Xaml::Window Window()
    {
        return m_window.get();
    }

    [[maybe_unused]] bool Window(winrt::Microsoft::UI::Xaml::Window const& window)
    {
        if (m_window.get() == window)
            return false;

        m_subclass = nullptr;
        m_window = window;
        if (!window)
        {
            m_converter = nullptr;
            return false;
        }

        m_converter = winrt::Microsoft::UI::Content::ContentCoordinateConverter::CreateForWindowId(window.AppWindow().Id());
        m_subclass = GetHwnd(window);
        return true;
    }
protected:
    /**
     * @brief Show `menu` at the point carried by the `lparam` of a right click message
     * @return false when there is nothing to show, so the caller can let the message through
     */
    bool showMenu(winrt::Microsoft::UI::Xaml::Controls::MenuFlyout const& menu, LPARAM lparam)
    {
        if (!prepareMenu(menu))
            return false;

        ShowAtImpl(menu, nullptr, WindowContextMenuUtils::GetFlyoutShowOptions(hwnd(), lparam, m_converter));
        return true;
    }

    /**
     * @brief Show `menu` in place of the system menu that Alt+Space opens,
     * which arrives as a `WM_SYSCOMMAND` of `SC_KEYMENU` carrying the space character in `lparam`
     * @return false when the message is not Alt+Space or there is nothing to show, so the caller can let the message through
     */
    bool showMenuOnAltSpace(winrt::Microsoft::UI::Xaml::Controls::MenuFlyout const& menu, WPARAM wparam, LPARAM lparam)
    {
        //The low four bits of wparam are used internally by the system.
        //A minimized window has no content to show the menu in, so leave that to the system menu
        if ((wparam & 0xFFF0) != SC_KEYMENU || lparam != VK_SPACE || IsIconic(hwnd()))
            return false;

        auto const window = prepareMenu(menu);
        if (!window)
            return false;

        removeFocus(menu);
        ShowAtImpl(menu, nullptr, WindowContextMenuUtils::GetFlyoutShowOptions(hwnd(), window.AppWindow().TitleBar()));
        return true;
    }

    //The window this menu is attached to, or null when it is not attached or the window has been destroyed
    constexpr HWND hwnd() const noexcept
    {
        return m_subclass;
    }

    constexpr static bool isFromChildWindow(WPARAM wparam, HWND hwnd)
    {
        return reinterpret_cast<HWND>(wparam) != hwnd;
    }

    /*Weak, or the reference the window holds to this menu closes a cycle and neither is ever freed*/
    winrt::weak_ref<winrt::Microsoft::UI::Xaml::Window> m_window{ nullptr };
    winrt::Microsoft::UI::Content::ContentCoordinateConverter m_converter{ nullptr };
private:
    winrt::Microsoft::UI::Xaml::Controls::Primitives::FlyoutBase::Opened_revoker m_openedRevoker;

    Derived& self() noexcept
    {
        return static_cast<Derived&>(*this);
    }

    LRESULT subclassProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
    {
        switch (msg)
        {
            case WM_CONTEXTMENU:
                //if this comes from a child window poping up, ignore it
                if (isFromChildWindow(wparam, hwnd))
                    break;
                [[fallthrough]];
            case WM_NCRBUTTONDOWN:
            case WM_NCRBUTTONUP:
                //Without a menu there is nothing to replace the system menu with, so leave it alone
                if (showMenu(self().Menu(), lparam))
                    return 0;
                break;
            case WM_SYSCOMMAND:
                if (showMenuOnAltSpace(self().Menu(), wparam, lparam))
                    return 0;
                break;
            default:
                self().onSubclassMessage(msg, wparam, lparam);
                break;
        }
        return DefSubclassProc(hwnd, msg, wparam, lparam);
    }

    /**
     * @return the window to show `menu` in, or null when there is nothing to show or nowhere to show it
     */
    winrt::Microsoft::UI::Xaml::Window prepareMenu(winrt::Microsoft::UI::Xaml::Controls::MenuFlyout const& menu)
    {
        auto window = m_window.get();
        if (!menu || !window)
            return nullptr;

        //The menu is not in the window's tree, so it has no XamlRoot to inherit.
        //Window has no XamlRoot of its own, so an empty window leaves the menu nowhere to show
        if (IsFirstShow())
        {
            auto const content = window.Content();
            auto const xamlRoot = content ? content.XamlRoot() : nullptr;
            if (!xamlRoot)
                return nullptr;
            menu.XamlRoot(xamlRoot);
        }

        return window;
    }

    /**
     * @brief Remove the focus visual `menu` draws on its first item the next time it opens from keyboard
     * @details Opening from keyboard gives the menu presenter keyboard focus, which it later hands to its first item, drawing a focus visual on it.
     * Downgrade it to pointer focus before that happens, which keeps arrow key navigation working but draws nothing
     */
    void removeFocus(winrt::Microsoft::UI::Xaml::Controls::MenuFlyout const& menu)
    {
        m_openedRevoker = menu.Opened(winrt::auto_revoke, [this](winrt::Windows::Foundation::IInspectable const& sender, auto&&)
        {
            auto const focusedElement = winrt::Microsoft::UI::Xaml::Input::FocusManager::GetFocusedElement(
                sender.as<winrt::Microsoft::UI::Xaml::Controls::MenuFlyout>().XamlRoot()
            ).try_as<winrt::Microsoft::UI::Xaml::UIElement>();
            if (focusedElement && focusedElement.FocusState() == winrt::Microsoft::UI::Xaml::FocusState::Keyboard)
                focusedElement.Focus(winrt::Microsoft::UI::Xaml::FocusState::Pointer);
            m_openedRevoker.revoke();
        });
    }

    WindowSubclass<WindowContextMenuBase, &WindowContextMenuBase::subclassProc> m_subclass{ this };
};
