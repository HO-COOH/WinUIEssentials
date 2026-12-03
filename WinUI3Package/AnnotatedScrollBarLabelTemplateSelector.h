#pragma once
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>

struct AnnotatedScrollBarLabelTemplateSelector : winrt::Microsoft::UI::Xaml::Controls::DataTemplateSelectorT<AnnotatedScrollBarLabelTemplateSelector>
{
	winrt::Microsoft::UI::Xaml::DataTemplate StringTemplate{ nullptr };
	winrt::Microsoft::UI::Xaml::DataTemplate PassthroughTemplate{ nullptr };
	winrt::Microsoft::UI::Xaml::IElementFactory UserTemplate{ nullptr };
	int64_t PropertyChangedToken{};

	AnnotatedScrollBarLabelTemplateSelector();

	winrt::hstring GetRuntimeClassName() const override;

	winrt::Microsoft::UI::Xaml::DataTemplate SelectTemplateCore(
		winrt::Windows::Foundation::IInspectable const& item
	);

	winrt::Microsoft::UI::Xaml::DataTemplate SelectTemplateCore(
		winrt::Windows::Foundation::IInspectable const& item,
		winrt::Microsoft::UI::Xaml::DependencyObject const& container
	);
};
