#pragma once

#include "AmberRendering/Data/Color.h"
#include "AmberUI/Widgets/AButton.h"
#include "AmberUI/Widgets/Image.h"

namespace AmberUI::Widgets
{
	class ButtonImage : public AButton
	{
	public:
		ButtonImage(uint32_t p_textureID, const glm::vec2& p_size);

	protected:
		void DrawImplementation() override;

	public:
		bool Disabled = false;

		AmberRendering::Data::Color Background = { 0, 0, 0, 0 };
		AmberRendering::Data::Color Tint = { 1, 1, 1, 1 };

		TextureID TextureID;
		glm::vec2 Size;
	};
}
