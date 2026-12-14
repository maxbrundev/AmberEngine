#pragma once

namespace AmberRendering::Settings
{
	enum class EFrustumBehavior
	{
		DISABLED = 0,
		CULL_MODEL = 1,
		CULL_MESHES = 2,
		CULL_CUSTOM = 3
	};
}