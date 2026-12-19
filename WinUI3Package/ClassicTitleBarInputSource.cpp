#include "pch.h"
#include "ClassicTitleBarInputSource.h"
#include <CommCtrl.h>
#include <dwmapi.h>
#include "ModernWindowCaptionButtonToolTip.h"
#pragma comment(lib, "dwmapi.lib")

//Class atom of the system caption button tooltip, a single window owned by csrss and shared by the whole desktop
constexpr static ATOM SystemToolTipClassAtom = 32774;

ClassicTitleBarInputSource::ClassicTitleBarInputSource(winrt::WinUI3Package::implementation::ModernWindowCaptionButtonToolTip& owner, HWND mainWindow): 
    InputSourceBase{ owner },
    m_subclass{ this, mainWindow }
{
}


LRESULT ClassicTitleBarInputSource::subclassProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    try
    {
        switch (msg)
        {
            case WM_NCMOUSEMOVE:
            {
                auto const button = CaptionButton::FromHitTest(wparam);
                if (button == CaptionButton::None)
                    m_systemToolTipHook.reset();
                else
                    installSystemToolTipHook();
                m_captionButtonTooltip.SetHoveredButton(button);
                break;
            }

            case WM_NCLBUTTONDOWN:
            case WM_NCLBUTTONDBLCLK:
            case WM_NCRBUTTONDOWN:
            case WM_NCRBUTTONDBLCLK:
            case WM_NCMBUTTONDOWN:
            case WM_NCMBUTTONDBLCLK:
            case WM_NCXBUTTONDOWN:
            case WM_NCXBUTTONDBLCLK:
                onPointerPressed();
                break;

            case WM_NCMOUSELEAVE:
                //Leave notifications are only a hint, the cursor position decides whether the button is still hovered
                if (!isPointerOver())
                {
                    m_systemToolTipHook.reset();
                    m_captionButtonTooltip.SetHoveredButton(CaptionButton::None);
                }
                break;

            case WM_NCDESTROY:
                m_subclass = nullptr;
                m_systemToolTipHook.reset();
                m_captionButtonTooltip.SetHoveredButton(CaptionButton::None);
                break;
        }
    }
    catch (...)
    {
    }

    return DefSubclassProc(hwnd, msg, wparam, lparam);
}

void ClassicTitleBarInputSource::installSystemToolTipHook()
{
    if (m_systemToolTipHook)
        return;

    //Only listen to the thread of the system tooltip, or every window when it is not found
    DWORD processId{};
    DWORD threadId{};
    if (auto const tooltip = FindWindowExW(nullptr, nullptr, MAKEINTATOM(SystemToolTipClassAtom), nullptr))
        threadId = GetWindowThreadProcessId(tooltip, &processId);

    m_systemToolTipHook.reset(SetWinEventHook(
        EVENT_OBJECT_SHOW,
        EVENT_OBJECT_SHOW,
        nullptr,
        &onSystemToolTipShown,
        processId,
        threadId,
        WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS
    ));
}

void ClassicTitleBarInputSource::onSystemToolTipShown(HWINEVENTHOOK, DWORD, HWND hwnd, LONG idObject, LONG, DWORD, DWORD)
{
    if (idObject != OBJID_WINDOW || GetClassWord(hwnd, GCW_ATOM) != SystemToolTipClassAtom)
        return;

    //The tooltip is shared by every window, only hide it for the caption buttons of a window we handle
    POINT cursor{};
    if (!GetCursorPos(&cursor))
        return;

    auto const window = WindowFromPoint(cursor);
    if (!window || GetWindowThreadProcessId(window, nullptr) != GetCurrentThreadId() || !Subclass::GetOwner(window))
        return;

    SetWindowPos(
        hwnd, 
        nullptr, 
        0, 0, 0, 0, 
        SWP_HIDEWINDOW | SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOMOVE | SWP_NOSIZE
    );
}

LONG ClassicTitleBarInputSource::CaptionTop(LONG fallback) const
{
    //The window rect also has the invisible resize borders above the caption
    RECT rect{ .top = fallback };
    if (HWND const hwnd = m_subclass; hwnd)
        DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &rect, sizeof(rect));
    return rect.top;
}
