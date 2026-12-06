#pragma once

#include "AmberRendering/Resources/ETextureFilteringMode.h"
#include "AmberRendering/Resources/ETextureType.h"

namespace AmberRendering::Resources::Loaders
{
	class TextureLoader;
}

namespace AmberRendering::Resources
{
	class Texture
	{
		friend class Loaders::TextureLoader;

	public:
		Texture(const std::string p_filePath, const std::string p_name, uint32_t p_id, uint32_t p_width, uint32_t p_height, uint32_t p_bitsPerPixel, ETextureFilteringMode p_firstFilter, ETextureFilteringMode p_secondFilter, ETextureType p_textureType, bool p_generateMipmap);
		~Texture() = default;

		void Bind(uint32_t p_slot = 0) const;
		void Unbind() const;

	public:
		const uint32_t ID;
		const uint32_t Width;
		const uint32_t Height;
		const uint32_t BitsPerPixel;

		const std::string Path;
		const std::string Name;

		const ETextureFilteringMode FirstFilter;
		const ETextureFilteringMode SecondFilter;

		const ETextureType Type;

		const bool HasMipmaps;
	};
}
