#pragma once

#include "AnnotatedScrollBarHelper.g.h"

namespace winrt::WinUI3Package::implementation
{
    struct AnnotatedScrollBarHelper
    {
        static winrt::Microsoft::UI::Xaml::DependencyProperty AcrylicWorkaroundProperty();
		static bool GetAcrylicWorkaround(winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar const& annotatedScrollBar);
		static void SetAcrylicWorkaround(
			winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar const& annotatedScrollBar,
			bool value
		);

		static winrt::Microsoft::UI::Xaml::DependencyProperty LabelWorkaroundProperty();
		static bool GetLabelWorkaround(winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar const& annotatedScrollBar);
		static void SetLabelWorkaround(
			winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar const& annotatedScrollBar,
			bool value
		);
    private:
		static winrt::Microsoft::UI::Xaml::DependencyProperty s_acrylicWorkaroundProperty;
		static winrt::Microsoft::UI::Xaml::DependencyProperty s_labelWorkaroundProperty;
		static void acrylicWorkaroundChanged(
			winrt::Microsoft::UI::Xaml::DependencyObject const& object,
			winrt::Microsoft::UI::Xaml::DependencyPropertyChangedEventArgs const& arg
		);
		static void labelWorkaroundChanged(
			winrt::Microsoft::UI::Xaml::DependencyObject const& object,
			winrt::Microsoft::UI::Xaml::DependencyPropertyChangedEventArgs const& arg
		);
		static void applyAcrylic(winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar const& annotatedScrollBar);
    };
}

namespace winrt::WinUI3Package::factory_implementation
{
    struct AnnotatedScrollBarHelper : AnnotatedScrollBarHelperT<AnnotatedScrollBarHelper, implementation::AnnotatedScrollBarHelper>
    {
    };
}
