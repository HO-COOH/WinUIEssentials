#include "pch.h"
#include "AnnotatedScrollBarLabelTemplateSelector.h"
#include "AnnotatedScrollBarHelper_Resource.xaml.h"

AnnotatedScrollBarLabelTemplateSelector::AnnotatedScrollBarLabelTemplateSelector()
{
	[[maybe_unused]] static bool s_resourceAdded = []
	{
		winrt::Microsoft::UI::Xaml::Application::Current().Resources().MergedDictionaries().Append(
			winrt::WinUI3Package::AnnotatedScrollBarHelper_Resource{}
		);
		return true;
	}();

	auto appResources = winrt::Microsoft::UI::Xaml::Application::Current().Resources();
	StringTemplate = appResources
		.Lookup(winrt::box_value(L"AnnotatedScrollBarLabelWorkaroundTemplate"))
		.as<winrt::Microsoft::UI::Xaml::DataTemplate>();
	PassthroughTemplate = appResources
		.Lookup(winrt::box_value(L"AnnotatedScrollBarPassthroughLabelTemplate"))
		.as<winrt::Microsoft::UI::Xaml::DataTemplate>();
}

winrt::hstring AnnotatedScrollBarLabelTemplateSelector::GetRuntimeClassName() const
{
	return winrt::xaml_typename<winrt::Microsoft::UI::Xaml::Controls::DataTemplateSelector>().Name;
}

winrt::Microsoft::UI::Xaml::DataTemplate AnnotatedScrollBarLabelTemplateSelector::SelectTemplateCore(
	winrt::Windows::Foundation::IInspectable const& item
)
{
	return SelectTemplateCore(item, nullptr);
}

winrt::Microsoft::UI::Xaml::DataTemplate AnnotatedScrollBarLabelTemplateSelector::SelectTemplateCore(
	winrt::Windows::Foundation::IInspectable const& item,
	winrt::Microsoft::UI::Xaml::DependencyObject const& container
)
{
	if (auto label = item.try_as<winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBarLabel>())
	{
		if (label.Content().try_as<winrt::Windows::Foundation::IReference<winrt::hstring>>())
			return StringTemplate;
	}

	if (UserTemplate)
	{
		if (auto dataTemplate = UserTemplate.try_as<winrt::Microsoft::UI::Xaml::DataTemplate>())
			return dataTemplate;
		if (auto selector = UserTemplate.try_as<winrt::Microsoft::UI::Xaml::Controls::DataTemplateSelector>())
			return container ? selector.SelectTemplate(item, container) : selector.SelectTemplate(item);
	}

	return PassthroughTemplate;
}
