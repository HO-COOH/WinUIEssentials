#pragma once

#include "CodeSource.g.h"
#include "PropertyChangeHelper.hpp"
#include <functional>
#include <VectorBase.hpp>

namespace winrt::PackageRoot::implementation
{
    struct ControlExampleSubstitution;

    struct ControlExampleSubstitutions : 
        winrt::implements<
            ControlExampleSubstitutions,
            winrt::Windows::Foundation::Collections::IVector<winrt::PackageRoot::ControlExampleSubstitution>,
            winrt::Windows::Foundation::Collections::IIterable<winrt::PackageRoot::ControlExampleSubstitution>
        >,
        VectorBase<winrt::PackageRoot::ControlExampleSubstitution, winrt::com_ptr<ControlExampleSubstitution>>
    {
    };

    struct CodeSource : CodeSourceT<CodeSource>, MvvmHelper::PropertyChangeHelper<CodeSource>
    {
        ~CodeSource();

        winrt::hstring Code();
        void Code(winrt::hstring const& value);

        winrt::Windows::Foundation::Uri CodeUrl();
        void CodeUrl(winrt::Windows::Foundation::Uri const& value);

        winrt::Windows::Foundation::Uri FileUri();
        void FileUri(winrt::Windows::Foundation::Uri const& value);

        winrt::Windows::Foundation::Collections::IVector<winrt::PackageRoot::ControlExampleSubstitution> Substitutions();

        std::wstring FormatCode();

        winrt::PackageRoot::Language CodeLanguage();

        //Called by ControlExampleSubstitution::Value(hstring)
        void OnSubstitutionValueChanged();

        winrt::PackageRoot::Language m_codeLanguage;
        winrt::hstring m_code;
    private:
        winrt::Windows::Foundation::Uri m_codeUrl{ nullptr };
        winrt::Windows::Foundation::Uri m_fileUri{ nullptr };
        winrt::com_ptr<ControlExampleSubstitutions> m_substitutions = winrt::make_self<ControlExampleSubstitutions>();

        template<typename String, typename... Args>
        static auto vFormat(String&& code, Args&&... args)
        {
            return std::vformat(code, std::make_wformat_args(args...));
        }
    };
}

namespace winrt::PackageRoot::factory_implementation
{
    struct CodeSource : CodeSourceT<CodeSource, implementation::CodeSource>
    {
    };
}
