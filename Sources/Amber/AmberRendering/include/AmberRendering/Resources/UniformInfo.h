#pragma once

#include <any>
#include <string>

#include "AmberRendering/Resources/EUniformType.h"

namespace AmberRendering::Resources
{
	struct UniformInfo
	{
		EUniformType Type;
		std::string  Name;
		uint32_t     Location;
		std::any     DefaultValue;
	};
}
