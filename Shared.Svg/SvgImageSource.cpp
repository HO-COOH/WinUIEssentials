#include "pch.h"
#include "SvgImageSource.h"
#include "SvgImageSource.g.cpp"

#include <winrt/Windows.Web.Http.h>
#include <winrt/Windows.Web.Http.Headers.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Graphics.Imaging.h>
#if defined Build_WinUIPackage
#include <winrt/Microsoft.UI.Xaml.Data.h>
#else
#include <winrt/Windows.UI.Xaml.Data.h>
#include <winrt/Windows.Graphics.Display.h>
#endif
#include <wil/resource.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include "RenderTree.h"
#include "ScaleResult.h"
#include <winrt/Windows.Storage.h>

static double getDpiScale([[maybe_unused]] auto&& imageControl)
{
#if defined Build_WinUIPackage
    if (auto xamlRoot = imageControl.XamlRoot())
        return xamlRoot.RasterizationScale();
    return 1.0;
#else
    winrt::Windows::Graphics::Display::DisplayInformation displayInfo = winrt::Windows::Graphics::Display::DisplayInformation::GetForCurrentView();
    return displayInfo.RawPixelsPerViewPixel();
#endif
}

namespace winrt::PackageRoot::Svg::implementation
{
    winrt::WinUINamespace::UI::Xaml::DependencyProperty SvgImageSource::s_uriSourceProperty = nullptr;
    winrt::WinUINamespace::UI::Xaml::DependencyProperty SvgImageSource::s_stringSourceProperty = nullptr;
    winrt::WinUINamespace::UI::Xaml::DependencyProperty SvgImageSource::s_rasterizePixelWidthProperty = nullptr;
    winrt::WinUINamespace::UI::Xaml::DependencyProperty SvgImageSource::s_rasterizePixelHeightProperty = nullptr;

    resvg_options* SvgImageSource::GetResvgOptions()
    {
        static resvg_options* opts = [] {
            auto* o = resvg_options_create();
            resvg_options_load_system_fonts(o);
            return o;
        }();
        return opts;
    }

    void SvgImageSource::EnsureDependencyProperties()
    {
        if (s_uriSourceProperty) return;

        s_uriSourceProperty = winrt::WinUINamespace::UI::Xaml::DependencyProperty::Register(
            L"UriSource",
            winrt::xaml_typename<winrt::Windows::Foundation::Uri>(),
            winrt::xaml_typename<class_type>(),
            winrt::WinUINamespace::UI::Xaml::PropertyMetadata{
                nullptr,
                winrt::WinUINamespace::UI::Xaml::PropertyChangedCallback{ &SvgImageSource::onUriSourceChanged }
            });

        s_rasterizePixelHeightProperty = winrt::WinUINamespace::UI::Xaml::DependencyProperty::Register(
            L"RasterizePixelHeight",
            winrt::xaml_typename<double>(),
            winrt::xaml_typename<class_type>(),
            winrt::WinUINamespace::UI::Xaml::PropertyMetadata{
                winrt::box_value(0.0),
                winrt::WinUINamespace::UI::Xaml::PropertyChangedCallback{ &SvgImageSource::onRasterizeSizeChanged }
            });

        s_rasterizePixelWidthProperty = winrt::WinUINamespace::UI::Xaml::DependencyProperty::Register(
            L"RasterizePixelWidth",
            winrt::xaml_typename<double>(),
            winrt::xaml_typename<class_type>(),
            winrt::WinUINamespace::UI::Xaml::PropertyMetadata{
                winrt::box_value(0.0),
                winrt::WinUINamespace::UI::Xaml::PropertyChangedCallback{ &SvgImageSource::onRasterizeSizeChanged }
            });

        s_stringSourceProperty = winrt::WinUINamespace::UI::Xaml::DependencyProperty::Register(
            L"StringSource",
            winrt::xaml_typename<winrt::hstring>(),
            winrt::xaml_typename<class_type>(),
            winrt::WinUINamespace::UI::Xaml::PropertyMetadata{
                winrt::box_value(winrt::hstring{}),
                winrt::WinUINamespace::UI::Xaml::PropertyChangedCallback{ &SvgImageSource::onStringSourceChanged }
            });
    }

    winrt::WinUINamespace::UI::Xaml::DependencyProperty SvgImageSource::UriSourceProperty()
    {
        return s_uriSourceProperty;
    }

    winrt::hstring SvgImageSource::StringSource()
    {
        return winrt::unbox_value<winrt::hstring>(GetValue(s_stringSourceProperty));
    }

    void SvgImageSource::StringSource(winrt::hstring const& value)
    {
        SetValue(s_stringSourceProperty, winrt::box_value(value));
    }

    winrt::WinUINamespace::UI::Xaml::DependencyProperty SvgImageSource::StringSourceProperty()
    {
        return s_stringSourceProperty;
    }

    winrt::WinUINamespace::UI::Xaml::DependencyProperty SvgImageSource::RasterizePixelWidthProperty()
    {
        return s_rasterizePixelWidthProperty;
    }

    winrt::WinUINamespace::UI::Xaml::DependencyProperty SvgImageSource::RasterizePixelHeightProperty()
    {
        return s_rasterizePixelHeightProperty;
    }

    winrt::Windows::Foundation::IInspectable SvgImageSource::UriSource() const
    {
        return GetValue(s_uriSourceProperty);
    }

    void SvgImageSource::UriSource(winrt::Windows::Foundation::IInspectable const& value)
    {
        // XAML hands us different shapes for custom IDL types: an unresolved Binding
        // markup, a Uri, or a boxed string. Route each to the DP so OnUriSourceChanged
        // drives the load.
        if (auto binding = value.try_as<winrt::WinUINamespace::UI::Xaml::Data::Binding>())
        {
            auto self = get_strong().as<winrt::WinUINamespace::UI::Xaml::DependencyObject>();
            winrt::WinUINamespace::UI::Xaml::Data::BindingOperations::SetBinding(
                self, s_uriSourceProperty, binding);
            return;
        }

        if (auto uri = value.try_as<winrt::Windows::Foundation::Uri>())
        {
            SetValue(s_uriSourceProperty, uri);
            return;
        }

        winrt::hstring str;
        if (auto pv = value.try_as<winrt::Windows::Foundation::IPropertyValue>();
            pv && pv.Type() == winrt::Windows::Foundation::PropertyType::String)
        {
            str = pv.GetString();
        }
        if (!str.empty())
        {
            SetValue(s_uriSourceProperty, winrt::Windows::Foundation::Uri{ str });
            return;
        }

        SetValue(s_uriSourceProperty, nullptr);
    }

    double SvgImageSource::RasterizePixelWidth() const
    {
        return winrt::unbox_value<double>(GetValue(s_rasterizePixelWidthProperty));
    }

    void SvgImageSource::RasterizePixelWidth(double value)
    {
        SetValue(s_rasterizePixelWidthProperty, winrt::box_value(value));
    }

    double SvgImageSource::RasterizePixelHeight() const
    {
        return winrt::unbox_value<double>(GetValue(s_rasterizePixelHeightProperty));
    }

    void SvgImageSource::RasterizePixelHeight(double value)
    {
        SetValue(s_rasterizePixelHeightProperty, winrt::box_value(value));
    }

    void SvgImageSource::renderCurrentTree()
    {
        double scale = 1.0;
        if (auto image = m_boundImage.get())
            scale = getDpiScale(image);
        renderAsync(RasterizePixelWidth() * scale, RasterizePixelHeight() * scale);
    }

    void SvgImageSource::onUriSourceChanged(
        winrt::WinUINamespace::UI::Xaml::DependencyObject const& d,
        winrt::WinUINamespace::UI::Xaml::DependencyPropertyChangedEventArgs const& e)
    {
        auto self = winrt::get_self<SvgImageSource>(d.as<class_type>());
        self->m_renderVersion.fetch_add(1, std::memory_order_relaxed);
        self->m_tree.reset();

        auto uri = e.NewValue().try_as<winrt::Windows::Foundation::Uri>();
        if (!uri)
        {
            self->m_currentVersion.fetch_add(1, std::memory_order_relaxed);
            self->m_currentSource = std::monostate{};
            return;
        }

        self->m_currentSource = uri;
        self->loadFromUri(uri);
    }

    void SvgImageSource::onStringSourceChanged(
        winrt::WinUINamespace::UI::Xaml::DependencyObject const& d,
        winrt::WinUINamespace::UI::Xaml::DependencyPropertyChangedEventArgs const& e)
    {
        auto str = winrt::unbox_value_or<winrt::hstring>(e.NewValue(), L"");
        auto self = GetSelf(d);
        self->m_renderVersion.fetch_add(1, std::memory_order_relaxed);
        self->m_tree.reset();

        if (str.empty())
        {
            self->m_currentVersion.fetch_add(1, std::memory_order_relaxed);
            self->m_currentSource = std::monostate{};
            return;
        }
        self->m_currentSource = str;
        self->loadFromString(str);
    }

    void SvgImageSource::onRasterizeSizeChanged(
        winrt::WinUINamespace::UI::Xaml::DependencyObject const& d,
        winrt::WinUINamespace::UI::Xaml::DependencyPropertyChangedEventArgs const&)
    {
        auto self = winrt::get_self<SvgImageSource>(d.as<class_type>());
        if (self->m_isHandlingImageSizeChanged || std::holds_alternative<std::monostate>(self->m_currentSource))
            return;
        self->renderAsync(self->RasterizePixelWidth(), self->RasterizePixelHeight());
    }

    winrt::fire_and_forget SvgImageSource::loadFromUri(winrt::Windows::Foundation::Uri uri)
    {
        auto const version = m_currentVersion.fetch_add(1, std::memory_order_relaxed) + 1;
        auto strong = get_strong();
        try
        {
            auto buffer = co_await getSvgContent(uri);
            if (!buffer || buffer.Length() == 0 || version != strong->m_currentVersion.load(std::memory_order_relaxed))
                co_return;

            co_await winrt::resume_background();
            if (version != strong->m_currentVersion.load(std::memory_order_relaxed))
                co_return;

            auto tree = std::make_shared<resvg::RenderTree>();
            if (!tree->Parse(reinterpret_cast<char const*>(buffer.data()), buffer.Length(), GetResvgOptions()))
                co_return;

            if (version != strong->m_currentVersion.load(std::memory_order_relaxed))
                co_return;

#if defined Build_WinUIPackage
            co_await wil::resume_foreground(strong->DispatcherQueue());
#else
            co_await wil::resume_foreground(strong->Dispatcher());
#endif
            if (version != strong->m_currentVersion.load(std::memory_order_relaxed))
                co_return;

            strong->m_tree = std::move(tree);
            strong->renderCurrentTree();
        }
        catch (...)
        {
        }
    }

    winrt::fire_and_forget SvgImageSource::loadFromString(winrt::hstring str)
    {
        auto const version = m_currentVersion.fetch_add(1, std::memory_order_relaxed) + 1;
        auto strong = get_strong();
        try
        {
            co_await winrt::resume_background();
            if (version != strong->m_currentVersion.load(std::memory_order_relaxed))
                co_return;

            auto utf8 = winrt::to_string(str);
            auto tree = std::make_shared<resvg::RenderTree>();
            if (!tree->Parse(utf8.data(), utf8.size(), GetResvgOptions()))
                co_return;

            if (version != strong->m_currentVersion.load(std::memory_order_relaxed))
                co_return;

#if defined Build_WinUIPackage
            co_await wil::resume_foreground(strong->DispatcherQueue());
#else
            co_await wil::resume_foreground(strong->Dispatcher());
#endif
            if (version != strong->m_currentVersion.load(std::memory_order_relaxed))
                co_return;

            strong->m_tree = std::move(tree);
            strong->renderCurrentTree();
        }
        catch (...)
        {
        }
    }

    winrt::fire_and_forget SvgImageSource::renderAsync(double rasterWidth, double rasterHeight)
    {
        if (!m_tree)
            co_return;

        auto const renderVersion = m_renderVersion.fetch_add(1, std::memory_order_relaxed) + 1;
        auto tree = m_tree;
        auto strong = get_strong();
        try
        {
            co_await winrt::resume_background();
            if (renderVersion != strong->m_renderVersion.load(std::memory_order_relaxed))
                co_return;

            auto [naturalWidth, naturalHeight] = tree->GetSize();
            if (naturalWidth == 0 || naturalHeight == 0)
                co_return;

            ScaleResult const scaleResult{ rasterWidth, rasterHeight, naturalWidth, naturalHeight };
            if (!scaleResult)
                co_return;

            auto pixels = tree->Render(scaleResult.scale, scaleResult.width, scaleResult.height);
            if (renderVersion != strong->m_renderVersion.load(std::memory_order_relaxed))
                co_return;

            winrt::Windows::Storage::Streams::InMemoryRandomAccessStream pngStream;
            auto encoder = co_await winrt::Windows::Graphics::Imaging::BitmapEncoder::CreateAsync(winrt::Windows::Graphics::Imaging::BitmapEncoder::PngEncoderId(), pngStream);
            encoder.SetPixelData(
                winrt::Windows::Graphics::Imaging::BitmapPixelFormat::Rgba8,
                winrt::Windows::Graphics::Imaging::BitmapAlphaMode::Premultiplied,
                scaleResult.width, scaleResult.height,
                96.0, 96.0,
                winrt::array_view<uint8_t const>{ pixels.data(), pixels.data() + pixels.size() });
            co_await encoder.FlushAsync();
            pngStream.Seek(0);

            if (renderVersion != strong->m_renderVersion.load(std::memory_order_relaxed))
                co_return;

#if defined Build_WinUIPackage
            co_await wil::resume_foreground(strong->DispatcherQueue());
#else
            co_await wil::resume_foreground(strong->Dispatcher());
#endif

            if (renderVersion != strong->m_renderVersion.load(std::memory_order_relaxed) || tree != strong->m_tree)
                co_return;

            auto op = strong->SetSourceAsync(pngStream);
            op.Completed([](auto const&, auto) noexcept {});
        }
        catch (...)
        {
        }
    }

    void SvgImageSource::BindSizeTo(winrt::WinUINamespace::UI::Xaml::Controls::Image const& image)
    {
        m_sizeChangedRevoker.revoke();
        m_boundImage = {};

        if (!image)
            return;

        m_boundImage = image;
        m_isHandlingImageSizeChanged = true;
        auto scopeExit = wil::scope_exit([&]() { m_isHandlingImageSizeChanged = false; });
        auto width = image.ActualWidth();
        auto height = image.ActualHeight();
        RasterizePixelWidth(width);
        RasterizePixelHeight(height);
        double const scale = getDpiScale(image);
        renderAsync(width * scale, height * scale);

        m_sizeChangedRevoker = image.SizeChanged(
            winrt::auto_revoke,
            [weakSelf = get_weak()](winrt::Windows::Foundation::IInspectable const& sender, winrt::WinUINamespace::UI::Xaml::SizeChangedEventArgs const& e)
            {
                auto self = weakSelf.get();
                if (!self)
                    return;

                self->m_isHandlingImageSizeChanged = true;
                auto scopeExit = wil::scope_exit([&]() { self->m_isHandlingImageSizeChanged = false; });
                if (std::holds_alternative<std::monostate>(self->m_currentSource))
                    return;
                auto image = sender.as<winrt::WinUINamespace::UI::Xaml::FrameworkElement>();
                double const scale = getDpiScale(image);

                auto [width, height] = e.NewSize();
                self->RasterizePixelWidth(width);
                self->RasterizePixelHeight(height);
                self->renderAsync(width * scale, height * scale);
            }
        );
    }

    winrt::WinUINamespace::UI::Xaml::Controls::Image SvgImageSource::BindSizeTo()
    {
        return m_boundImage.get();
    }

    static auto localPathFromFileUri(winrt::Windows::Foundation::Uri const& uri)
    {
        std::wstring path{ winrt::Windows::Foundation::Uri::UnescapeComponent(uri.Path()) };
        if (auto const host = uri.Host(); !host.empty())
        {
            /*
                host not empty, eg:  file://server/share/a.svg  Host: server, Path: /share/a.svg
                after:     \\server/share/a.svg
            */
            path.insert(0, std::format(L"\\\\{}", host));
        }
        else if (!path.empty() && path.front() == L'/')
        {
            /*
                host empty, path not empty and starts with /, eg: file:///C:/tmp/b.svg Host: empty, Path: /C:/tmp/b.svg
                after:  C:/tmp/b.svg
            */
            path.erase(0, 1);
        }
        //else, Path is empty or not Path not start with L'/', throw exception in StorageFile.GetFileFromPathAsync()
        std::ranges::replace(path, L'/', L'\\');
        return path;
    }

    winrt::Windows::Foundation::IAsyncOperation<winrt::Windows::Storage::Streams::IBuffer> SvgImageSource::getSvgContent(winrt::Windows::Foundation::Uri uri)
    {
        auto const scheme = uri.SchemeName();

        if (scheme == L"http" || scheme == L"https")
        {
            static winrt::Windows::Web::Http::HttpClient httpClient = []
            {
                winrt::Windows::Web::Http::HttpClient client;
#if defined Build_WinUIPackage
                constexpr auto userAgent = L"WinUIEssential.WinUI3.Svg (+https://github.com/HO-COOH/WinUIEssentials)";
#else
                constexpr auto userAgent = L"WinUIEssential.UWP.Svg (+https://github.com/HO-COOH/WinUIEssentials)";
#endif
                client.DefaultRequestHeaders().TryAppendWithoutValidation(L"User-Agent", userAgent);
                return client;
            }();
            co_return co_await httpClient.GetBufferAsync(uri);
        }

        auto file = (scheme == L"file")
            ? co_await winrt::Windows::Storage::StorageFile::GetFileFromPathAsync(localPathFromFileUri(uri))
            : co_await winrt::Windows::Storage::StorageFile::GetFileFromApplicationUriAsync(uri);
        co_return co_await winrt::Windows::Storage::FileIO::ReadBufferAsync(file);
    }
}
