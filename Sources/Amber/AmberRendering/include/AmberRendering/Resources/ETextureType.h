#pragma once

namespace AmberRendering::Resources
{
	enum class ETextureType : uint8_t
	{
		DIFFUSE_MAP,
		SPECULAR_MAP,
		NORMAL_MAP,
		HEIGHT_MAP,
		MASK_MAP,
		METALLIC_MAP,
		ROUGHNESS_MAP,
		AMBIENT_OCCLUSION_MAP,
		EMISSIVE_MAP
	};
}
