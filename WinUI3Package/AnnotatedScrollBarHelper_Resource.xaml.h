#pragma once

#include "AnnotatedScrollBarHelper_Resource.g.h"

namespace winrt::WinUI3Package::implementation
{
    struct AnnotatedScrollBarHelper_Resource : AnnotatedScrollBarHelper_ResourceT<AnnotatedScrollBarHelper_Resource>
    {
    };
}

namespace winrt::WinUI3Package::factory_implementation
{
    struct AnnotatedScrollBarHelper_Resource : AnnotatedScrollBarHelper_ResourceT<AnnotatedScrollBarHelper_Resource, implementation::AnnotatedScrollBarHelper_Resource>
    {
    };
}
