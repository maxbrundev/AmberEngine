#pragma once

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "AmberTools/Eventing/Event.h"
#include "AmberWindowing/Context/EDeviceError.h"
#include "AmberWindowing/Settings/DeviceSettings.h"

namespace AmberWindowing::Context
{
	class Device
	{
	public:
		static AmberTools::Eventing::Event<EDeviceError, std::string> ERROR_EVENT;

		Device(const AmberWindowing::Settings::DeviceSettings& p_deviceSettings);
		~Device();

		void PollEvents() const;

		void SetVsync(bool p_value);
		bool HasVsync() const;

		float GetElapsedTime() const;
		std::pair<int16_t, int16_t> GetMonitorSize() const;

		// Area of the primary monitor left free by the taskbar and other permanent UI.
		std::pair<int16_t, int16_t> GetMonitorWorkAreaPosition() const;
		std::pair<int16_t, int16_t> GetMonitorWorkAreaSize() const;

	private:
		void InitGLFW();
		void BindErrorCallback();

	private:
		bool m_isAlive = false;
		bool m_vsync = false;
	};
}
