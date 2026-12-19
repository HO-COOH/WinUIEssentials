#pragma once
#include <Windows.h>
#include "InputSourceBase.hpp"
#include <wil/resource.h>
#include <WindowSubclass.hpp>

/*
	Caption button input of a window with the system title bar, where the InputNonClientPointerSource sink stays hidden
	and the window itself gets the caption input
*/
class ClassicTitleBarInputSource : public InputSourceBase
{
	friend class InputSourceBase;

	LRESULT subclassProc(
		HWND hwnd,
		UINT msg,
		WPARAM wparam,
		LPARAM lparam
	);
	static void CALLBACK onSystemToolTipShown(
		HWINEVENTHOOK hook,
		DWORD event,
		HWND hwnd,
		LONG idObject,
		LONG idChild,
		DWORD idEventThread,
		DWORD time
	);

	wil::unique_hwineventhook m_systemToolTipHook;

	constexpr static UINT_PTR SubclassId = 104;
	using Subclass = WindowSubclass<ClassicTitleBarInputSource, &ClassicTitleBarInputSource::subclassProc, SubclassId>;
	Subclass m_subclass;

	void installSystemToolTipHook();
public:
	ClassicTitleBarInputSource(winrt::WinUI3Package::implementation::ModernWindowCaptionButtonToolTip& owner, HWND mainWindow);

	//Screen y of the caption's top edge, or fallback when it is unknown
	[[nodiscard]] LONG CaptionTop(LONG fallback) const;
};
