#include "pch.h"
#include "InputSourceBase.hpp"
#include "ModernWindowCaptionButtonToolTip.h"

void InputSourceBase::onPointerPressed()
{
	m_captionButtonTooltip.CloseToolTip();
	m_captionButtonTooltip.m_isSuppressedUntilButtonChanges = true;
}
