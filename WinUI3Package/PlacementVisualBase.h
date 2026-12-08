#pragma once

#include <winrt/Microsoft.UI.Composition.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>

//Handles automatic sizing and CornerRadius handling of a placement visual
class PlacementVisualBase
{
protected:
	PlacementVisualBase() = default;
	winrt::Microsoft::UI::Composition::Visual m_placementVisual{ nullptr };
	
	//Call after the placement visual is attached to the host
	void BindPlacementVisual(this auto& self)
	{
		self.RegisterPropertyChangedCallback(
			winrt::Microsoft::UI::Xaml::Controls::Control::CornerRadiusProperty(),
			{ &self, &PlacementVisualBase::cornerRadiusChanged }
		);

		auto const hostVisual = winrt::Microsoft::UI::Xaml::Hosting::ElementCompositionPreview::GetElementVisual(self);
		auto sizeAnimation = hostVisual.Compositor().CreateExpressionAnimation(L"host.Size");
		sizeAnimation.SetReferenceParameter(L"host", hostVisual);
		self.m_placementVisual.StartAnimation(L"Size", sizeAnimation);

		//CornerRadius can change before the derived class attaches the placement visual, in which case the clip is still waiting for it
		if (self.m_clip)
			self.m_placementVisual.Clip(self.m_clip);
	}
private:
	PlacementVisualBase(PlacementVisualBase const&) = delete;

	winrt::Microsoft::UI::Composition::RectangleClip m_clip{ nullptr };
	
	void cornerRadiusChanged(
		winrt::Microsoft::UI::Xaml::DependencyObject const& host,
		winrt::Microsoft::UI::Xaml::DependencyProperty const& cornerRadiusProperty
	);
};
