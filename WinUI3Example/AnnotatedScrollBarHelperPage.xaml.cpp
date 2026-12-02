#include "pch.h"
#include "AnnotatedScrollBarHelperPage.xaml.h"
#if __has_include("AnnotatedScrollBarHelperPage.g.cpp")
#include "AnnotatedScrollBarHelperPage.g.cpp"
#endif

using namespace winrt;
using namespace Microsoft::UI::Xaml;

// To learn more about WinUI, the WinUI project structure,
// and more about our project templates, see: http://aka.ms/winui-project-info.

namespace winrt::WinUI3Example::implementation
{
	winrt::Windows::Foundation::Collections::IObservableVector<winrt::Microsoft::UI::Xaml::Media::SolidColorBrush> AnnotatedScrollBarHelperPage::ColorCollection()
	{
		return m_colorCollection;
	}

	std::vector<winrt::Microsoft::UI::Xaml::Media::SolidColorBrush> AnnotatedScrollBarHelperPage::createColorCollection()
	{
		std::vector<winrt::Microsoft::UI::Xaml::Media::SolidColorBrush> colorCollection;

		winrt::Microsoft::UI::Xaml::Media::SolidColorBrush solidColorBrush{ winrt::Microsoft::UI::Colors::Azure() };
		for (int colorInstance = 0; colorInstance < AzureCount; ++colorInstance)
			colorCollection.push_back(solidColorBrush);

		solidColorBrush = winrt::Microsoft::UI::Xaml::Media::SolidColorBrush{ winrt::Microsoft::UI::Colors::Crimson() };
		for (int colorInstance = 0; colorInstance < CrimsonCount; ++colorInstance)
			colorCollection.push_back(solidColorBrush);

		solidColorBrush = winrt::Microsoft::UI::Xaml::Media::SolidColorBrush{ winrt::Microsoft::UI::Colors::Cyan() };
		for (int colorInstance = 0; colorInstance < CyanCount; ++colorInstance)
			colorCollection.push_back(solidColorBrush);

		solidColorBrush = winrt::Microsoft::UI::Xaml::Media::SolidColorBrush{ winrt::Microsoft::UI::Colors::Fuchsia() };
		for (int colorInstance = 0; colorInstance < FuchsiaCount; ++colorInstance)
			colorCollection.push_back(solidColorBrush);

		solidColorBrush = winrt::Microsoft::UI::Xaml::Media::SolidColorBrush{ winrt::Microsoft::UI::Colors::Gold() };
		for (int colorInstance = 0; colorInstance < GoldCount; ++colorInstance)
			colorCollection.push_back(solidColorBrush);

		return colorCollection;
	}


	int AnnotatedScrollBarHelperPage::getItemsPerRow()
	{
		auto const actualWidth = itemsRepeater().ActualWidth();
		return actualWidth == 0 ? 1 : (std::max<int>)(actualWidth / ItemWidth, 1);
	}

	double AnnotatedScrollBarHelperPage::getOffsetOfItem(int itemIndex)
	{
		return ItemHeight * (itemIndex / getItemsPerRow());
	}

	wchar_t const* AnnotatedScrollBarHelperPage::getOffsetLabel(double offset)
	{
		if (offset <= getOffsetOfItem(AzureCount - 1))
			return GetItemColor(AzureCount - 1);
		else if (offset <= getOffsetOfItem(AzureCount + CrimsonCount - 1))
			return GetItemColor(AzureCount + CrimsonCount - 1);
		else if (offset <= getOffsetOfItem(AzureCount + CrimsonCount + CyanCount - 1))
			return GetItemColor(AzureCount + CrimsonCount + CyanCount - 1);
		else if (offset <= getOffsetOfItem(AzureCount + CrimsonCount + CyanCount + FuchsiaCount - 1))
			return GetItemColor(AzureCount + CrimsonCount + CyanCount + FuchsiaCount - 1);
		else
			return GetItemColor(AzureCount + CrimsonCount + CyanCount + FuchsiaCount);
	}

	void AnnotatedScrollBarHelperPage::populateLabelCollection()
	{
		annotatedScrollBar().Labels().ReplaceAll({
			winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBarLabel{ winrt::box_value(L"Azure"), getOffsetOfItem(0) },
			winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBarLabel{ winrt::box_value(L"Crimson"), getOffsetOfItem(AzureCount) },
			winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBarLabel{ winrt::box_value(L"Cyan"), getOffsetOfItem(AzureCount + CrimsonCount) },
			winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBarLabel{ winrt::box_value(L"Fuchsia"), getOffsetOfItem(AzureCount + CrimsonCount + CyanCount) },
			winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBarLabel{ winrt::box_value(L"Gold"), getOffsetOfItem(AzureCount + CrimsonCount + CyanCount + FuchsiaCount) }
		});
		annotatedScrollBar2().Labels().ReplaceAll({
			winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBarLabel{ winrt::box_value(L"Azure"), getOffsetOfItem(0) },
			winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBarLabel{ winrt::box_value(L"Crimson"), getOffsetOfItem(AzureCount) },
			winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBarLabel{ winrt::box_value(L"Cyan"), getOffsetOfItem(AzureCount + CrimsonCount) },
			winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBarLabel{ winrt::box_value(L"Fuchsia"), getOffsetOfItem(AzureCount + CrimsonCount + CyanCount) },
			winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBarLabel{ winrt::box_value(L"Gold"), getOffsetOfItem(AzureCount + CrimsonCount + CyanCount + FuchsiaCount) }
		});
	}

	void AnnotatedScrollBarHelperPage::annotatedScrollBar_DetailLabelRequested(
		winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBar const& sender,
		winrt::Microsoft::UI::Xaml::Controls::AnnotatedScrollBarDetailLabelRequestedEventArgs const& args)
	{
		args.Content(winrt::box_value(getOffsetLabel(args.ScrollOffset())));
	}

	void AnnotatedScrollBarHelperPage::itemsRepeater_SizeChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::SizeChangedEventArgs const& e)
	{
		populateLabelCollection();
	}

	void AnnotatedScrollBarHelperPage::Page_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
	{
		scrollView().ScrollPresenter().VerticalScrollController(annotatedScrollBar().ScrollController());
		scrollView2().ScrollPresenter().VerticalScrollController(annotatedScrollBar2().ScrollController());
	}

}
