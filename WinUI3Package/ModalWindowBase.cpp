#include "pch.h"
#include "ModalWindowBase.hpp"
#include <winrt/Microsoft.UI.Content.h>

bool ModalWindowBase::isCursorOver(HWND root)
{
	POINT cursorPos;
	if (!GetCursorPos(&cursorPos))
		return false;

	return GetAncestor(WindowFromPoint(cursorPos), GA_ROOT) == root;
}

void ModalWindowBase::clearHandlers()
{
	if (m_selfPointerEnteredToken)
		m_selfPointerSource.PointerEntered(m_selfPointerEnteredToken);
	if (m_parentPointerSource)
		m_parentPointerSource.PointerExited(m_parentPointerExitedToken);
}

void ModalWindowBase::findPointerSource(HWND self, HWND parent)
{
	for (auto island : winrt::Microsoft::UI::Content::ContentIsland::FindAllForCurrentThread())
	{
		auto const hwnd = reinterpret_cast<HWND>(island.Environment().AppWindowId().Value);
		if (hwnd == self)
			m_selfPointerSource = winrt::Microsoft::UI::Input::InputPointerSource::GetForIsland(island);
		else if (hwnd == parent)
			m_parentPointerSource = winrt::Microsoft::UI::Input::InputPointerSource::GetForIsland(island);

		if (m_selfPointerSource && m_parentPointerSource)
			return;
	}
}

ModalWindowBase::~ModalWindowBase()
{
	clearHandlers();
}
