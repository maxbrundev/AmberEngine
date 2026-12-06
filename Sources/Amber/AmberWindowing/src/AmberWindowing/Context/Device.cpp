#include "Amberpch.h"

#include "AmberWindowing/Context/Device.h"

AmberTools::Eventing::Event<AmberWindowing::Context::EDeviceError, std::string> AmberWindowing::Context::Device::ERROR_EVENT;

AmberWindowing::Context::Device::Device(const AmberWindowing::Settings::DeviceSettings& p_deviceSettings)
{
	InitGLFW();

	m_isAlive = true;

	if (p_deviceSettings.DebugProfile)
	{
		BindErrorCallback();
	}

	glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, p_deviceSettings.DebugProfile);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, p_deviceSettings.ContextVersionMajor);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, p_deviceSettings.ContextVersionMinor);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
}

AmberWindowing::Context::Device::~Device()
{
	if (m_isAlive)
	{
		glfwTerminate();
	}
}

void AmberWindowing::Context::Device::InitGLFW()
{
	const int initializationCode = glfwInit();

	if (initializationCode == GLFW_FALSE)
	{
		glfwTerminate();
		throw std::runtime_error("Failed to initialize GLFW");
	}
}

void AmberWindowing::Context::Device::PollEvents() const
{
	glfwPollEvents();
}

void AmberWindowing::Context::Device::SetVsync(bool p_value)
{
	glfwSwapInterval(p_value ? 1 : 0);
	m_vsync = p_value;
}

bool AmberWindowing::Context::Device::HasVsync() const
{
	return m_vsync;
}

float AmberWindowing::Context::Device::GetElapsedTime() const
{
	return static_cast<float>(glfwGetTime());
}

std::pair<int16_t, int16_t> AmberWindowing::Context::Device::GetMonitorSize() const
{
	const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor());

	return std::pair<int16_t, int16_t>(static_cast<int16_t>(mode->width), static_cast<int16_t>(mode->height));
}

std::pair<int16_t, int16_t> AmberWindowing::Context::Device::GetMonitorWorkAreaPosition() const
{
	int x, y, width, height;
	glfwGetMonitorWorkarea(glfwGetPrimaryMonitor(), &x, &y, &width, &height);

	return std::pair<int16_t, int16_t>(static_cast<int16_t>(x), static_cast<int16_t>(y));
}

std::pair<int16_t, int16_t> AmberWindowing::Context::Device::GetMonitorWorkAreaSize() const
{
	int x, y, width, height;
	glfwGetMonitorWorkarea(glfwGetPrimaryMonitor(), &x, &y, &width, &height);

	return std::pair<int16_t, int16_t>(static_cast<int16_t>(width), static_cast<int16_t>(height));
}

void AmberWindowing::Context::Device::BindErrorCallback()
{
	auto errorCallback = [](int p_code, const char* p_description)
	{
		ERROR_EVENT.Invoke(static_cast<EDeviceError>(p_code), p_description);
	};

	glfwSetErrorCallback(errorCallback);
}
