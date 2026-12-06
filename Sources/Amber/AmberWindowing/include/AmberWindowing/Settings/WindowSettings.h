#pragma once

namespace AmberWindowing::Settings
{
	struct WindowSettings
	{
		const char* Title;

		uint16_t Width;
		uint16_t Height;

		bool FullScreen = false;
		bool Resizable = true;
		bool Vsync = true;
		bool Decorated = true;

		uint8_t Samples = 4;
	};
}
