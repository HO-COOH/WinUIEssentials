#include "pch.h"
#include "PlacementVisualBase.h"

void PlacementVisualBase::cornerRadiusChanged(
	winrt::Microsoft::UI::Xaml::DependencyObject const& host, 
	winrt::Microsoft::UI::Xaml::DependencyProperty const& cornerRadiusProperty
)
{
	if (!m_clip)
	{
		auto const hostVisual = winrt::Microsoft::UI::Xaml::Hosting::ElementCompositionPreview::GetElementVisual(host.as<winrt::Microsoft::UI::Xaml::UIElement>());
		auto const compositor = hostVisual.Compositor();
		m_clip = compositor.CreateRectangleClip();

		auto rightAnimation = compositor.CreateExpressionAnimation(L"host.Size.X");
		rightAnimation.SetReferenceParameter(L"host", hostVisual);
		m_clip.StartAnimation(L"Right", rightAnimation);

		auto bottomAnimation = compositor.CreateExpressionAnimation(L"host.Size.Y");
		bottomAnimation.SetReferenceParameter(L"host", hostVisual);
		m_clip.StartAnimation(L"Bottom", bottomAnimation);

		if (m_placementVisual)
			m_placementVisual.Clip(m_clip);
	}

	auto const radius = host.GetValue(cornerRadiusProperty).as<winrt::Microsoft::UI::Xaml::CornerRadius>();
	m_clip.TopLeftRadius({ static_cast<float>(radius.TopLeft), static_cast<float>(radius.TopLeft) });
	m_clip.TopRightRadius({ static_cast<float>(radius.TopRight), static_cast<float>(radius.TopRight) });
	m_clip.BottomLeftRadius({ static_cast<float>(radius.BottomLeft), static_cast<float>(radius.BottomLeft) });
	m_clip.BottomRightRadius({ static_cast<float>(radius.BottomRight), static_cast<float>(radius.BottomRight) });
}
