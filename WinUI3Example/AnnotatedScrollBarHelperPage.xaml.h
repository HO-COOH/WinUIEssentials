#pragma once

#include "AnnotatedScrollBarHelperPage.g.h"

namespace winrt::WinUI3Example::implementation
{
    struct AnnotatedScrollBarHelperPage : AnnotatedScrollBarHelperPageT<AnnotatedScrollBarHelperPage>
    {
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Microsoft::UI::Xaml::Media::SolidColorBrush> ColorCollection();
        void annotatedScrollBar_DetailLabelRequested(winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar const& sender, winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBarDetailLabelRequestedEventArgs const& args);
        void itemsRepeater_SizeChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::SizeChangedEventArgs const& e);
        void Page_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
    private:
		static std::vector<winrt::Microsoft::UI::Xaml::Media::SolidColorBrush> createColorCollection();
        
        constexpr static int AzureCount = 32;
        constexpr static int CrimsonCount = 50;
        constexpr static int CyanCount = 8;
        constexpr static int FuchsiaCount = 70;
        constexpr static int GoldCount = 90;
        constexpr static int ItemWidth = 120;
        constexpr static int ItemHeight = 90;
        constexpr static wchar_t const* GetItemColor(int itemIndex)
        {
			if (itemIndex < AzureCount)
				return L"Azure";
			else if (itemIndex < AzureCount + CrimsonCount)
				return L"Crimson";
			else if (itemIndex < AzureCount + CrimsonCount + CyanCount)
				return L"Cyan";
			else if (itemIndex < AzureCount + CrimsonCount + CyanCount + FuchsiaCount)
				return L"Fuchsia";
			else
				return L"Gold";
        }

        int getItemsPerRow();
        double getOffsetOfItem(int itemIndex);
        wchar_t const* getOffsetLabel(double offset);
        void populateLabelCollection();

        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Microsoft::UI::Xaml::Media::SolidColorBrush> m_colorCollection = 
			winrt::single_threaded_observable_vector<winrt::Microsoft::UI::Xaml::Media::SolidColorBrush>(createColorCollection());
    };
}

namespace winrt::WinUI3Example::factory_implementation
{
    struct AnnotatedScrollBarHelperPage : AnnotatedScrollBarHelperPageT<AnnotatedScrollBarHelperPage, implementation::AnnotatedScrollBarHelperPage>
    {
    };
}
