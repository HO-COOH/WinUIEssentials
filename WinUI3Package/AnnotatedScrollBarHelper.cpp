#include "pch.h"
#include "AnnotatedScrollBarHelper.h"
#if __has_include("AnnotatedScrollBarHelper.g.cpp")
#include "AnnotatedScrollBarHelper.g.cpp"
#endif
#include "VisualTreeHelper.hpp"
#include "ToolTipHelper.h"

namespace winrt::WinUI3Package::implementation
{
	winrt::Microsoft::UI::Xaml::DependencyProperty AnnotatedScrollBarHelper::s_acrylicWorkaroundProperty = 
		winrt::Microsoft::UI::Xaml::DependencyProperty::RegisterAttached(
			L"AcrylicWorkaround",
			winrt::xaml_typename<bool>(),
			winrt::xaml_typename<winrt::WinUI3Package::AnnotatedScrollBarHelper>(),
			winrt::Microsoft::UI::Xaml::PropertyMetadata{ winrt::box_value(false), &AnnotatedScrollBarHelper::acrylicWorkaroundChanged }
		);

	winrt::Microsoft::UI::Xaml::DependencyProperty AnnotatedScrollBarHelper::AcrylicWorkaroundProperty()
	{
		return s_acrylicWorkaroundProperty;
	}

	bool AnnotatedScrollBarHelper::GetAcrylicWorkaround(winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar const& annotatedScrollBar)
	{
		return winrt::unbox_value<bool>(annotatedScrollBar.GetValue(s_acrylicWorkaroundProperty));
	}

	void AnnotatedScrollBarHelper::SetAcrylicWorkaround(
		winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar const& annotatedScrollBar,
		bool value
	)
	{
		annotatedScrollBar.SetValue(s_acrylicWorkaroundProperty, winrt::box_value(value));
	}

	void AnnotatedScrollBarHelper::acrylicWorkaroundChanged(
		winrt::Microsoft::UI::Xaml::DependencyObject const& object,
		winrt::Microsoft::UI::Xaml::DependencyPropertyChangedEventArgs const& arg
	)
	{
		auto const acrylicWorkaround = winrt::unbox_value<bool>(arg.NewValue());
		if (!acrylicWorkaround)
			return;
		
		auto annotatedScrollBar = object.as<winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar>();
		if (annotatedScrollBar.IsLoaded())
			applyAcrylic(annotatedScrollBar);

		auto loadedRevoker = std::make_shared<winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar::Loaded_revoker>();
		*loadedRevoker = annotatedScrollBar.Loaded(winrt::auto_revoke, [loadedRevoker](auto const& sender, auto const&)
		{
			loadedRevoker->revoke();
			applyAcrylic(sender.as<winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar>());
		});
	}

	void AnnotatedScrollBarHelper::applyAcrylic(winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar const& annotatedScrollBar)
	{
		auto toolTipRail = VisualTreeHelper::FindVisualChildByName<winrt::Microsoft::UI::Xaml::Controls::Border>(annotatedScrollBar, L"PART_ToolTipRail");
		if (!toolTipRail)
			return;

		auto toolTipRef = winrt::Microsoft::UI::Xaml::Controls::ToolTipService::GetToolTip(toolTipRail);
		if (!toolTipRef)
			return;

		auto toolTip = toolTipRef.as<winrt::Microsoft::UI::Xaml::Controls::ToolTip>();
		ToolTipHelper::SetAcrylicWorkaround(toolTip, true);
	}
}
