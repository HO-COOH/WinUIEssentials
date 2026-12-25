#include "pch.h"
#include "WindowCloseWithWorkaround.xaml.h"
#if __has_include("WindowCloseWithWorkaround.g.cpp")
#include "WindowCloseWithWorkaround.g.cpp"
#endif
#include "WindowCloseWithoutWorkaround.xaml.h"

// To learn more about WinUI, the WinUI project structure,
// and more about our project templates, see: http://aka.ms/winui-project-info.

namespace winrt::WinUI3Example::implementation
{
	void WindowCloseWithWorkaround::Button_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
	{
		if (auto comparison = m_comparison.get())
			comparison->Close();
		Close();
	}
}
