#include "pch.h"
#include "DelayWindowCloseWorkaroundPage.xaml.h"
#if __has_include("DelayWindowCloseWorkaroundPage.g.cpp")
#include "DelayWindowCloseWorkaroundPage.g.cpp"
#endif
#include "WindowCloseWithWorkaround.xaml.h"
#include "WindowCloseWithoutWorkaround.xaml.h"
#include <winrt/Microsoft.UI.Content.h>
#include <winrt/Microsoft.UI.Windowing.h>

using namespace winrt;
using namespace Microsoft::UI::Xaml;

// To learn more about WinUI, the WinUI project structure,
// and more about our project templates, see: http://aka.ms/winui-project-info.

namespace winrt::WinUI3Example::implementation
{
	static void centerWindowsSideBySide(
		winrt::Microsoft::UI::Xaml::XamlRoot const& xamlRoot,
		winrt::Microsoft::UI::Xaml::Window const& leftWindow,
		winrt::Microsoft::UI::Xaml::Window const& rightWindow)
	{
		constexpr int WindowWidth = 800;
		constexpr int WindowHeight = 600;

		auto const displayArea = winrt::Microsoft::UI::Windowing::DisplayArea::GetFromWindowId(
			xamlRoot.ContentIslandEnvironment().AppWindowId(),
			winrt::Microsoft::UI::Windowing::DisplayAreaFallback::Nearest
		);
		auto const workArea = displayArea.WorkArea();
		auto const startX = workArea.X + (workArea.Width - WindowWidth * 2) / 2;
		auto const startY = workArea.Y + (workArea.Height - WindowHeight) / 2;

		leftWindow.AppWindow().MoveAndResize({
			.X = startX,
			.Y = startY,
			.Width = WindowWidth,
			.Height = WindowHeight
		});
		rightWindow.AppWindow().MoveAndResize({
			.X = startX + WindowWidth,
			.Y = startY,
			.Width = WindowWidth,
			.Height = WindowHeight
		});
	}

	void DelayWindowCloseWorkaroundPage::Button_Click_1(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
	{
		auto withWorkaround = winrt::make_self<WindowCloseWithWorkaround>();
		auto withoutWorkaround = winrt::make_self<WindowCloseWithoutWorkaround>();
		withWorkaround->m_comparison = withoutWorkaround;
		withoutWorkaround->m_comparison = withWorkaround;

		centerWindowsSideBySide(XamlRoot(), *withWorkaround, *withoutWorkaround);

		withWorkaround->Activate();
		withoutWorkaround->Activate();
	}

	void DelayWindowCloseWorkaroundPage::Button_Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
	{
		auto withWorkaround = winrt::make_self<WindowCloseWithWorkaround>();
		auto withoutWorkaround = winrt::make_self<WindowCloseWithoutWorkaround>();
		withWorkaround->m_comparison = withoutWorkaround;
		withWorkaround->ExtendsContentIntoTitleBar(true);
		withoutWorkaround->m_comparison = withWorkaround;
		withoutWorkaround->ExtendsContentIntoTitleBar(true);

		centerWindowsSideBySide(XamlRoot(), *withWorkaround, *withoutWorkaround);

		withWorkaround->Activate();
		withoutWorkaround->Activate();
	}

}
