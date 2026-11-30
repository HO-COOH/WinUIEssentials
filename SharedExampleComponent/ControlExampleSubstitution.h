#pragma once

#include "ControlExampleSubstitution.g.h"

namespace winrt::PackageRoot::implementation
{
    struct CodeSource;

    struct ControlExampleSubstitution : ControlExampleSubstitutionT<ControlExampleSubstitution>
    {
        
		winrt::hstring Key();
		void Key(winrt::hstring const& value);

		winrt::hstring Value();
		void Value(winrt::hstring const& value);

		bool IsEnabled();
		void IsEnabled(bool value);

		CodeSource* m_codeSource{};
    private:
		winrt::hstring m_key;
		winrt::hstring m_value;
		bool m_isEnabled = true;
    };
}

namespace winrt::PackageRoot::factory_implementation
{
    struct ControlExampleSubstitution : ControlExampleSubstitutionT<ControlExampleSubstitution, implementation::ControlExampleSubstitution>
    {
    };
}
