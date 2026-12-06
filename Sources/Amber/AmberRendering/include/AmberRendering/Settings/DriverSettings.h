#pragma once

namespace AmberRendering::Settings
{
	struct DriverSettings
	{
		bool EnableDepthTest		= true;
		bool EnableBackFaceCulling	= true;
		bool EnableBlend			= true;
		bool EnableMultisample		= true;
		bool EnableDebugCallback	= true;
	};
}
