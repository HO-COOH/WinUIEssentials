#include "pch.h"
#include "AboutPage.xaml.h"
#if __has_include("AboutPage.g.cpp")
#include "AboutPage.g.cpp"
#endif
#if defined Build_WinUIExample
#include <WindowsAppSDK-VersionInfo.h>
#include <appmodel.h>
#include <shellapi.h>
#include <cmath>
#pragma comment(lib, "Shell32.lib")
#endif

#include <winrt/Windows.System.h>
#include <winrt/Windows.ApplicationModel.h>
#include "GithubRequest.h"
#include <winrt/Windows.Data.Json.h>
#include "NugetPackageInfo.h"
#include "ContributorItem.h"
#include <winrt/Windows.Foundation.Metadata.h>
#if defined GetObjectW
#undef GetObjectW
#endif
#include <winrt/Windows.Storage.h>

// To learn more about WinUI, the WinUI project structure,
// and more about our project templates, see: http://aka.ms/winui-project-info.

namespace winrt::PackageRoot::implementation
{
	winrt::hstring AboutPage::WASDKReleaseVersion()
	{
#if defined Build_WinUIExample
		return winrt::hstring{ std::format(
			L"{}.{}.{}.{}-{}",
			WINDOWSAPPSDK_RELEASE_MAJOR,
			WINDOWSAPPSDK_RELEASE_MINOR,
			WINDOWSAPPSDK_RELEASE_PATCH,
			WINDOWSAPPSDK_RELEASE_MAJORMINOR,
			WINDOWSAPPSDK_RELEASE_CHANNEL_W
		) };
#else
		return {};
#endif
	}

	winrt::hstring AboutPage::WASDKRuntimeVersion()
	{
#ifdef Build_UWPExample
		for (auto const& dep : winrt::Windows::ApplicationModel::Package::Current().Dependencies())
		{
			auto const id = dep.Id();
			std::wstring_view name{ id.Name() };
			if (name.starts_with(L"Microsoft.UI.Xaml."))
			{
				auto const v = id.Version();
				return winrt::hstring{ std::format(L"{}.{}.{}.{}", v.Major, v.Minor, v.Build, v.Revision) };
			}
		}
		return L"";
#else
		return WINDOWSAPPSDK_RUNTIME_VERSION_DOTQUADSTRING_W;
#endif
	}

	int AboutPage::Stars()
	{
		return m_repoInfo? m_repoInfo->Stars : 0;
	}

	int AboutPage::Forks()
	{
		return m_repoInfo? m_repoInfo->Forks : 0;
	}

	int AboutPage::Issues()
	{
		return m_repoInfo ? m_repoInfo->Issues : 0;
	}

	winrt::hstring AboutPage::UpdatedAt()
	{
		return m_repoInfo ? m_repoInfo->UpdatedAt : L"";
	}

	winrt::hstring AboutPage::CommitMessage()
	{
		return m_commitMessage;
	}

	winrt::hstring AboutPage::Architecture()
	{
#if defined(_M_ARM64EC)
		return L"ARM64EC";
#elif defined(_M_X64) // or _M_AMD64
		return L"x64";
#elif defined(_M_ARM64)
		return L"ARM64";
#elif defined(_M_IX86)
		return L"x86";
#elif defined(_M_ARM)
		return L"ARM";
#else
		return L"Unknown";
#endif
	}

	void AboutPage::SettingsCard_Click(
		winrt::Windows::Foundation::IInspectable const&, 
		winrt::WinUINamespace::UI::Xaml::RoutedEventArgs const&)
	{
		winrt::Windows::System::Launcher::LaunchUriAsync(winrt::Windows::Foundation::Uri{ L"https://github.com/HO-COOH/WinUIEssentials" });
	}

#if defined Build_WinUIExample
	static bool relaunchViaAppsFolder()
	{
		wchar_t aumid[APPLICATION_USER_MODEL_ID_MAX_LENGTH]{};
		UINT32 length = std::size(aumid);
		if (::GetCurrentApplicationUserModelId(&length, aumid) != ERROR_SUCCESS)
			return false;

		auto const target = std::wstring{ L"shell:AppsFolder\\" } + aumid;

		SHELLEXECUTEINFOW info
		{
			.cbSize = sizeof(SHELLEXECUTEINFOW),
			.fMask = SEE_MASK_NOASYNC,
			.lpVerb = L"open",
			.lpFile = target.c_str(),
			.nShow = SW_SHOWNORMAL
		};
		return ::ShellExecuteExW(&info) != FALSE;
	}

	void AboutPage::RestartButton_Click(
		winrt::Windows::Foundation::IInspectable const&,
		winrt::WinUINamespace::UI::Xaml::RoutedEventArgs const&)
	{
		if (relaunchViaAppsFolder())
			winrt::WinUINamespace::UI::Xaml::Application::Current().Exit();
	}

	void AboutPage::DelayFramesBox_ValueChanged(
		winrt::WinUINamespace::UI::Xaml::Controls::NumberBox const&,
		winrt::WinUINamespace::UI::Xaml::Controls::NumberBoxValueChangedEventArgs const& e)
	{
		//NaN when the box is cleared
		auto const value = e.NewValue();
		if (std::isnan(value))
			return;

		//Also skips the initial value set in InitializeComponent, so the default is not saved as if it was picked
		auto const frames = static_cast<int32_t>(std::lround(value));
		if (frames == winrt::WinUI3Package::WindowEx::DelayFrames())
			return;

		winrt::WinUI3Package::WindowEx::DelayFrames(frames);
		winrt::Windows::Storage::ApplicationData::Current().LocalSettings().Values().Insert(L"DelayFrames", winrt::box_value(frames));

		DelayFrameWarning().Visibility(winrt::Microsoft::UI::Xaml::Visibility::Visible);
		DelayFrameWarning().IsOpen(true);
	}
#endif

	winrt::Windows::Foundation::Collections::IVector<winrt::Windows::Foundation::IInspectable> AboutPage::Contributors()
	{
		return m_contributors;
	}

	winrt::WinUINamespace::UI::Xaml::Visibility AboutPage::IsLoadingContributors()
	{
		return m_isLoadingContributors ? winrt::WinUINamespace::UI::Xaml::Visibility::Visible : winrt::WinUINamespace::UI::Xaml::Visibility::Collapsed;
	}

	void AboutPage::InitializeComponent()
	{
		AboutPageT::InitializeComponent();

#if defined Build_WinUIExample
		DelayFramesBox().Value(winrt::WinUI3Package::WindowEx::DelayFrames());
#endif

		auto m_compositor = winrt::WinUINamespace::UI::Xaml::Hosting::ElementCompositionPreview::GetElementVisual(*this).Compositor();
		addImplicitAnimationToLoading(m_compositor);
		addHeartbeatAnimation(m_compositor);

		loadContributors();
		loadRepoInfos();
		loadCommitMessage();
		loadNugetInfo();
	}

	bool AboutPage::IsLoadingRepoInfo()
	{
		return !m_repoInfo.has_value();
	}

	winrt::fire_and_forget AboutPage::loadContributors()
	{
		try
		{
			auto strongThis = get_strong();
			auto result = co_await client.SendRequestAsync(GithubRequest{ L"https://api.github.com/repos/HO-COOH/WinUIEssentials/contributors" });
			auto resultStr = co_await result.Content().ReadAsStringAsync();

			auto contributorsJsonArray = winrt::Windows::Data::Json::JsonArray::Parse(resultStr);
			std::vector<winrt::Windows::Foundation::IInspectable> contributors;
			std::ranges::transform(
				contributorsJsonArray,
				std::back_inserter(contributors),
				[](auto&& jsonObj) {return winrt::make<ContributorItem>(jsonObj.GetObject()); }
			);
			m_contributors = winrt::single_threaded_vector(std::move(contributors));
			m_isLoadingContributors = false;
			raisePropertyChange(L"Contributors");
			raisePropertyChange(L"IsLoadingContributors");
			co_return;
		}
		catch (winrt::hresult_error const& e)
		{
			GetContributorFailedBar().Message(GetContributorFailedBar().Message() + e.message());
		}
		catch (...)
		{
		}
		m_isLoadingContributors = false;
		raisePropertyChange(L"IsLoadingContributors");
		winrt::WinUINamespace::UI::Xaml::VisualStateManager::GoToState(*this, L"GetContributorFailed", false);
	}

	winrt::fire_and_forget AboutPage::loadRepoInfos()
	{
		try
		{
			auto strongThis = get_strong();
			auto result = co_await client.SendRequestAsync(GithubRequest{ L"https://api.github.com/repos/HO-COOH/WinUIEssentials" });
			auto resultStr = co_await result.Content().ReadAsStringAsync();

			m_repoInfo.emplace(winrt::Windows::Data::Json::JsonObject::Parse(resultStr));
			raisePropertyChange(L"IsLoadingRepoInfo");
			raisePropertyChange(L"Stars");
			raisePropertyChange(L"Forks");
			raisePropertyChange(L"Issues");
			raisePropertyChange(L"UpdatedAt");
		}
		catch (...)
		{
		}
	}

	winrt::fire_and_forget AboutPage::loadCommitMessage()
	{
		try
		{
			auto strongThis = get_strong();
			auto result = co_await client.SendRequestAsync(GithubRequest{ L"https://api.github.com/repos/HO-COOH/WinUIEssentials/commits?per_page=1" });
			auto resultStr = co_await result.Content().ReadAsStringAsync();
			m_commitMessage = winrt::Windows::Data::Json::JsonArray::Parse(resultStr).GetAt(0).GetObject().GetNamedObject(L"commit").GetNamedString(L"message");
			raisePropertyChange(L"CommitMessage");
		}
		catch (...)
		{
		}
	}

	winrt::fire_and_forget AboutPage::loadNugetInfo()
	{
		try
		{
			auto strongThis = get_strong();
			auto result = co_await client.GetStringAsync(winrt::Windows::Foundation::Uri{ L"https://nuget.azure.cn/v3/index.json" });
			auto resources = winrt::Windows::Data::Json::JsonObject::Parse(result).GetNamedArray(L"resources");
			for (auto resource : resources)
			{
				auto object = resource.GetObject();
				if (object.GetNamedString(L"@type") != L"SearchQueryService")
					continue;
				
				auto endPoint = object.GetNamedString(L"@id");
				for (auto item : NugetInfos().Items())
					winrt::get_self< NugetPackageInfo>(item.as<winrt::PackageRoot::NugetPackageInfo>())->request(client, endPoint);
				co_return;
			}
		}
		catch (...)
		{
		}
	}

	void AboutPage::addImplicitAnimationToLoading(winrt::WinUINamespace::UI::Composition::Compositor const& compositor)
	{
		auto opacityAnimation = compositor.CreateScalarKeyFrameAnimation();
		opacityAnimation.InsertKeyFrame(0.0f, 1.0f);
		opacityAnimation.InsertKeyFrame(1.0f, 0.0f);
		opacityAnimation.Target(L"Opacity");

		winrt::WinUINamespace::UI::Composition::CompositionEasingFunction accelerateEasing{ nullptr };
#ifdef Build_UWPExample
		if (winrt::Windows::Foundation::Metadata::ApiInformation::IsMethodPresent(
			L"Windows.UI.Composition.CompositionEasingFunction",
			L"CreateExponentialEasingFunction"))
		{
			accelerateEasing = winrt::WinUINamespace::UI::Composition::CompositionEasingFunction::CreateExponentialEasingFunction(
				compositor,
				winrt::WinUINamespace::UI::Composition::CompositionEasingFunctionMode::In,
				4.5f);
		}
		else
		{
			accelerateEasing = compositor.CreateCubicBezierEasingFunction({ 0.7f, 0.0f }, { 0.84f, 0.0f });
		}
#else
		accelerateEasing = winrt::WinUINamespace::UI::Composition::CompositionEasingFunction::CreateExponentialEasingFunction(
			compositor,
			winrt::WinUINamespace::UI::Composition::CompositionEasingFunctionMode::In,
			4.5f);
#endif

		auto offsetAnimation = compositor.CreateScalarKeyFrameAnimation();
		offsetAnimation.InsertKeyFrame(0.f, 0.f);
		offsetAnimation.InsertExpressionKeyFrame(1.f, L"this.Target.Size.X / 3", accelerateEasing);
		offsetAnimation.Target(L"Offset.X");

		auto group = compositor.CreateAnimationGroup();
		group.Add(opacityAnimation);
		group.Add(offsetAnimation);

		winrt::WinUINamespace::UI::Xaml::Hosting::ElementCompositionPreview::SetImplicitHideAnimation(LoadingContributorPanel(), group);
	}

	void AboutPage::addHeartbeatAnimation(winrt::WinUINamespace::UI::Composition::Compositor const& compositor)
	{
		constexpr auto overshooot = 0.15f;

		auto scaleAnimation = compositor.CreateVector2KeyFrameAnimation();
		winrt::WinUINamespace::UI::Composition::CompositionEasingFunction bounceEasing{ nullptr };
#ifdef Build_UWPExample
		if (winrt::Windows::Foundation::Metadata::ApiInformation::IsMethodPresent(
			L"Windows.UI.Composition.CompositionEasingFunction",
			L"CreateBackEasingFunction"))
		{
			bounceEasing = winrt::WinUINamespace::UI::Composition::CompositionEasingFunction::CreateBackEasingFunction(
				compositor,
				winrt::WinUINamespace::UI::Composition::CompositionEasingFunctionMode::Out,
				1);
		}
		else
		{
			bounceEasing = compositor.CreateCubicBezierEasingFunction({ 0.34f, 1.56f }, { 0.64f, 1.0f });
		}
#else
		bounceEasing = winrt::WinUINamespace::UI::Composition::CompositionEasingFunction::CreateBackEasingFunction(
			compositor,
			winrt::WinUINamespace::UI::Composition::CompositionEasingFunctionMode::Out,
			1);
#endif
		
		scaleAnimation.InsertKeyFrame(0.15f, { 1.f + overshooot, 1.f + overshooot }, bounceEasing);
		scaleAnimation.InsertKeyFrame(0.3f, { 1.f - overshooot / 2.f, 1.f - overshooot / 2.f }, bounceEasing);
		scaleAnimation.InsertKeyFrame(0.45f, { 1.f, 1.f }, bounceEasing);
		scaleAnimation.IterationBehavior(winrt::WinUINamespace::UI::Composition::AnimationIterationBehavior::Forever);
		scaleAnimation.Duration(std::chrono::milliseconds{ 1500 });
		scaleAnimation.Target(L"Scale.XY");

		auto centerAnimation = compositor.CreateExpressionAnimation(L"Vector2(this.Target.Size.X / 2.0f, this.Target.Size.Y / 2.0f)");

		auto visual = winrt::WinUINamespace::UI::Xaml::Hosting::ElementCompositionPreview::GetElementVisual(HeartIcon());
		visual.StartAnimation(L"CenterPoint.XY", centerAnimation);
		visual.StartAnimation(L"Scale.XY", scaleAnimation);
	}

	void AboutPage::Image_ImageOpened(
		winrt::Windows::Foundation::IInspectable const& sender, 
		winrt::WinUINamespace::UI::Xaml::RoutedEventArgs const&)
	{
#if defined Build_WinUIExample
		sender.as<winrt::WinUINamespace::UI::Xaml::FrameworkElement>().Parent().as<winrt::WinUI3Package::Shimmer>().IsLoading(false);
#else
		sender.as<winrt::WinUINamespace::UI::Xaml::FrameworkElement>().Parent().as<winrt::UWPPackage::Shimmer>().IsLoading(false);
#endif
	}
}
