#include "pch.h"
#include "WindowCloseWithoutWorkaround.xaml.h"
#if __has_include("WindowCloseWithoutWorkaround.g.cpp")
#include "WindowCloseWithoutWorkaround.g.cpp"
#endif
#include "WindowCloseWithWorkaround.xaml.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

// To learn more about WinUI, the WinUI project structure,
// and more about our project templates, see: http://aka.ms/winui-project-info.

namespace winrt::WinUI3Example::implementation
{
	void WindowCloseWithoutWorkaround::Button_Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
	{
		if (auto comparison = m_comparison.get())
			comparison->Close();
		Close();
	}

}
