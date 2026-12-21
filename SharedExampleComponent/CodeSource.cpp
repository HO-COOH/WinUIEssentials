#include "pch.h"
#include "CodeSource.h"
#if __has_include("CodeSource.g.cpp")
#include "CodeSource.g.cpp"
#endif
#include "ControlExampleSubstitution.h"

template<typename String, typename... Args>
static auto vFormat(String&& code, Args&&... args)
{
    return std::vformat(code, std::make_wformat_args(args...));
}

namespace winrt::PackageRoot::implementation
{
    CodeSource::CodeSource(winrt::PackageRoot::Language language, winrt::hstring const& code) : 
        m_codeLanguage{language},
        m_code{code}
    {
    }

    CodeSource::~CodeSource()
    {
        for (auto const& substitution : m_substitutions->m_data)
        {
            if (substitution && substitution->m_codeSource == this)
                substitution->m_codeSource = nullptr;
        }
    }

    winrt::hstring CodeSource::Code()
    {
        for (auto const& substitution : m_substitutions->m_data)
        {
            if (substitution)
                substitution->m_codeSource = this;
        }
        return winrt::hstring{ FormatCode() };
    }

    void CodeSource::Code(winrt::hstring const& value)
    {
        if (m_code == value)
            return;

        m_code = value;
        raisePropertyChange(L"Code");
    }
    winrt::Windows::Foundation::Uri CodeSource::CodeUrl()
    {
        return m_codeUrl;
    }
    void CodeSource::CodeUrl(winrt::Windows::Foundation::Uri const& value)
    {
        m_codeUrl = value;
    }
    winrt::Windows::Foundation::Uri CodeSource::FileUri()
    {
        return m_fileUri;
    }
    void CodeSource::FileUri(winrt::Windows::Foundation::Uri const& value)
    {
        m_fileUri = value;
    }
    winrt::Windows::Foundation::Collections::IVector<winrt::PackageRoot::ControlExampleSubstitution> CodeSource::Substitutions()
    {
        return *m_substitutions;
    }
    std::wstring CodeSource::FormatCode()
    {
        switch (m_substitutions->m_data.size())
        {
            case 0:
                return std::wstring{ m_code };
            case 1:
                return vFormat(m_code, m_substitutions->m_data[0]->Value());
            case 2:
                return vFormat(
                    m_code,
                    m_substitutions->m_data[0]->Value(),
                    m_substitutions->m_data[1]->Value());
            case 3:
                return vFormat(
                    m_code,
                    m_substitutions->m_data[0]->Value(),
                    m_substitutions->m_data[1]->Value(),
                    m_substitutions->m_data[2]->Value()
                );
            case 4:
                return vFormat(
                    m_code,
                    m_substitutions->m_data[0]->Value(),
                    m_substitutions->m_data[1]->Value(),
                    m_substitutions->m_data[2]->Value(),
                    m_substitutions->m_data[3]->Value()
                );
            case 5:
                return vFormat(
                    m_code,
                    m_substitutions->m_data[0]->Value(),
                    m_substitutions->m_data[1]->Value(),
                    m_substitutions->m_data[2]->Value(),
                    m_substitutions->m_data[3]->Value(),
                    m_substitutions->m_data[4]->Value()
                );
            case 6:
                return vFormat(
                    m_code,
                    m_substitutions->m_data[0]->Value(),
                    m_substitutions->m_data[1]->Value(),
                    m_substitutions->m_data[2]->Value(),
                    m_substitutions->m_data[3]->Value(),
                    m_substitutions->m_data[4]->Value(),
                    m_substitutions->m_data[5]->Value()
                );
            default:
                //Too many substitutions?
                assert(false);
                return std::wstring{ m_code };
        }
    }

    void CodeSource::OnSubstitutionValueChanged()
    {
        raisePropertyChange(L"Code");
    }
}
