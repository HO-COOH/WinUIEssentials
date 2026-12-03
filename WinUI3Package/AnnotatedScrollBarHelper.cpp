#include "pch.h"
#include "AnnotatedScrollBarHelper.h"
#if __has_include("AnnotatedScrollBarHelper.g.cpp")
#include "AnnotatedScrollBarHelper.g.cpp"
#endif
#include "AnnotatedScrollBarLabelTemplateSelector.h"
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

	winrt::Microsoft::UI::Xaml::DependencyProperty AnnotatedScrollBarHelper::s_labelWorkaroundProperty =
		winrt::Microsoft::UI::Xaml::DependencyProperty::RegisterAttached(
			L"LabelWorkaround",
			winrt::xaml_typename<bool>(),
			winrt::xaml_typename<winrt::WinUI3Package::AnnotatedScrollBarHelper>(),
			winrt::Microsoft::UI::Xaml::PropertyMetadata{ winrt::box_value(false), &AnnotatedScrollBarHelper::labelWorkaroundChanged }
		);

	winrt::Microsoft::UI::Xaml::DependencyProperty AnnotatedScrollBarHelper::AcrylicWorkaroundProperty()
	{
		return s_acrylicWorkaroundProperty;
	}

	winrt::Microsoft::UI::Xaml::DependencyProperty AnnotatedScrollBarHelper::LabelWorkaroundProperty()
	{
		return s_labelWorkaroundProperty;
	}

	bool AnnotatedScrollBarHelper::GetAcrylicWorkaround(winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar const& annotatedScrollBar)
	{
		return winrt::unbox_value<bool>(annotatedScrollBar.GetValue(s_acrylicWorkaroundProperty));
	}

	bool AnnotatedScrollBarHelper::GetLabelWorkaround(winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar const& annotatedScrollBar)
	{
		return winrt::unbox_value<bool>(annotatedScrollBar.GetValue(s_labelWorkaroundProperty));
	}

	void AnnotatedScrollBarHelper::SetAcrylicWorkaround(
		winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar const& annotatedScrollBar,
		bool value
	)
	{
		annotatedScrollBar.SetValue(s_acrylicWorkaroundProperty, winrt::box_value(value));
	}

	void AnnotatedScrollBarHelper::SetLabelWorkaround(
		winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar const& annotatedScrollBar,
		bool value
	)
	{
		annotatedScrollBar.SetValue(s_labelWorkaroundProperty, winrt::box_value(value));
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

	void AnnotatedScrollBarHelper::labelWorkaroundChanged(
		winrt::Microsoft::UI::Xaml::DependencyObject const& object,
		winrt::Microsoft::UI::Xaml::DependencyPropertyChangedEventArgs const& arg
	)
	{
		auto annotatedScrollBar = object.as<winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar>();
		auto const labelTemplateProperty = winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar::LabelTemplateProperty();

		if (!winrt::unbox_value<bool>(arg.NewValue()))
		{
			if (auto existingSelector = annotatedScrollBar.LabelTemplate().try_as<AnnotatedScrollBarLabelTemplateSelector>())
			{
				annotatedScrollBar.UnregisterPropertyChangedCallback(labelTemplateProperty, existingSelector->PropertyChangedToken);
				if (existingSelector->UserTemplate)
					annotatedScrollBar.LabelTemplate(existingSelector->UserTemplate);
				else
					annotatedScrollBar.ClearValue(labelTemplateProperty);
			}
			return;
		}

		if (annotatedScrollBar.LabelTemplate().try_as<AnnotatedScrollBarLabelTemplateSelector>())
			return;

		auto selector = winrt::make_self<AnnotatedScrollBarLabelTemplateSelector>();
		auto localValue = annotatedScrollBar.ReadLocalValue(labelTemplateProperty);
		if (localValue != winrt::Microsoft::UI::Xaml::DependencyProperty::UnsetValue())
			selector->UserTemplate = localValue.try_as<winrt::Microsoft::UI::Xaml::IElementFactory>();

		annotatedScrollBar.LabelTemplate(*selector);

		selector->PropertyChangedToken = annotatedScrollBar.RegisterPropertyChangedCallback(
			labelTemplateProperty,
			[selector](winrt::Microsoft::UI::Xaml::DependencyObject const& sender, winrt::Microsoft::UI::Xaml::DependencyProperty const& dp)
			{
				auto bar = sender.as<winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar>();
				if (bar.LabelTemplate() == static_cast<winrt::Microsoft::UI::Xaml::IElementFactory>(*selector))
					return;

				auto newLocal = bar.ReadLocalValue(dp);
				selector->UserTemplate = (newLocal != winrt::Microsoft::UI::Xaml::DependencyProperty::UnsetValue())
					? newLocal.try_as<winrt::Microsoft::UI::Xaml::IElementFactory>()
					: nullptr;
				bar.LabelTemplate(*selector);
			}
		);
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
