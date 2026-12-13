#pragma once
#include "Scope.h"

namespace ColorCode
{
	struct Token
	{
		Scope scope;
		uint32_t start;
		uint32_t length;
	};
}