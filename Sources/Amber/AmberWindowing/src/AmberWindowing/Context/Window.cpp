#include "Amberpch.h"

#include "AmberWindowing/Context/Window.h"

AmberTools::Eventing::Event<bool> AmberWindowing::Context::Window::CLOSE_EVENT;

std::unordered_map<GLFWwindow*, AmberWindowing::Context::Window*> AmberWindowing::Context::Window::WINDOWS_MAP;

AmberWindowing::Context::Window::Window(AmberWindowing::Context::Device& p_device, const AmberWindowing::Settings::WindowSettings& p_windowSettings) :
m_glfwWindow(nullptr),
m_device(p_device),
m_title(p_windowSettings.Title),
m_size{ p_windowSettings.Width, p_windowSettings.Height },
m_fullscreen(p_windowSettings.FullScreen)
{
	glfwWindowHint(GLFW_RESIZABLE, p_windowSettings.Resizable);
	glfwWindowHint(GLFW_SAMPLES, p_windowSettings.Samples);
	glfwWindowHint(GLFW_DECORATED, p_windowSettings.Decorated);
	glfwWindowHint(GLFW_MAXIMIZED, p_windowSettings.FullScreen);

	CreateGlfwWindow();

	BindKeyCallback();
	BindMouseCallback();
	BindScrollCallback();
	BindResizeCallback();
	BindFramebufferResizeCallback();

	MakeCurrentContext();

	SetCursorMode(ECursorMode::NORMAL);

	if (glfwRawMouseMotionSupported())
	{
		glfwSetInputMode(m_glfwWindow, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
	}

	m_device.SetVsync(p_windowSettings.Vsync);

	m_closeEventListenerId = CLOSE_EVENT.AddListener(std::bind(&Window::SetShouldClose, this, std::placeholders::_1));
	ResizeEvent.AddListener(std::bind(&Window::OnResizeWindow, this, std::placeholders::_1, std::placeholders::_2));
	FrameBufferResizeEvent.AddListener(std::bind(&Window::OnResizeFramebuffer, this, std::placeholders::_1, std::placeholders::_2));
}

AmberWindowing::Context::Window::~Window()
{
	CLOSE_EVENT.RemoveListener(m_closeEventListenerId);
	WINDOWS_MAP.erase(m_glfwWindow);

	glfwDestroyWindow(m_glfwWindow);
}

void AmberWindowing::Context::Window::CreateGlfwWindow()
{
	GLFWmonitor* primaryMonitor = nullptr;

	if (m_fullscreen)
	{
		primaryMonitor = glfwGetPrimaryMonitor();
	}

	m_glfwWindow = glfwCreateWindow(static_cast<int>(m_size.first), static_cast<int>(m_size.second), m_title.c_str(), primaryMonitor, nullptr);

	if (!m_glfwWindow)
	{
		glfwTerminate();
		throw std::runtime_error("Failed to create GLFW window");
	}

	WINDOWS_MAP[m_glfwWindow] = this;
}

void AmberWindowing::Context::Window::SetWindowUserPointer()
{
	glfwSetWindowUserPointer(m_glfwWindow, static_cast<void*>(this));
}

void AmberWindowing::Context::Window::MakeCurrentContext() const
{
	glfwMakeContextCurrent(m_glfwWindow);
}

void AmberWindowing::Context::Window::SetShouldClose(bool p_value) const
{
	glfwSetWindowShouldClose(m_glfwWindow, p_value);
}

void AmberWindowing::Context::Window::SwapBuffers() const
{
	glfwSwapBuffers(m_glfwWindow);
}

AmberWindowing::Context::Window* AmberWindowing::Context::Window::FindInstance(GLFWwindow* p_glfwWindow)
{
	return WINDOWS_MAP.find(p_glfwWindow) != WINDOWS_MAP.end() ? WINDOWS_MAP[p_glfwWindow] : nullptr;
}

void AmberWindowing::Context::Window::SetCursorMode(ECursorMode p_cursorMode)
{
	m_cursorMode = p_cursorMode;
	glfwSetInputMode(m_glfwWindow, GLFW_CURSOR, static_cast<int>(p_cursorMode));
}

void AmberWindowing::Context::Window::SetSize(uint16_t p_width, uint16_t p_height)
{
	m_size.first = p_width;
	m_size.second = p_height;

	glfwSetWindowSize(m_glfwWindow, static_cast<int>(m_size.first), static_cast<int>(m_size.second));
}

void AmberWindowing::Context::Window::SetPosition(int16_t p_x, int16_t p_y)
{
	glfwSetWindowPos(m_glfwWindow, static_cast<int>(p_x), static_cast<int>(p_y));
}

void AmberWindowing::Context::Window::FitToMonitorWorkArea()
{
	const auto [workAreaX, workAreaY] = m_device.GetMonitorWorkAreaPosition();
	const auto [workAreaWidth, workAreaHeight] = m_device.GetMonitorWorkAreaSize();

	int frameLeft;
	int frameTop;
	int frameRight;
	int frameBottom;

	glfwGetWindowFrameSize(m_glfwWindow, &frameLeft, &frameTop, &frameRight, &frameBottom);

	SetSize(static_cast<uint16_t>(workAreaWidth - frameLeft - frameRight), static_cast<uint16_t>(workAreaHeight - frameTop - frameBottom));
	SetPosition(static_cast<int16_t>(workAreaX + frameLeft), static_cast<int16_t>(workAreaY + frameTop));
}

void AmberWindowing::Context::Window::Restore() const
{
	glfwRestoreWindow(m_glfwWindow);
}

void AmberWindowing::Context::Window::SetIconFromMemory(uint8_t* p_data, uint32_t p_width, uint32_t p_height) const
{
	GLFWimage images[1];
	images[0].pixels = p_data;
	images[0].width = p_width;
	images[0].height = p_height;

	glfwSetWindowIcon(m_glfwWindow, 1, images);
}

void AmberWindowing::Context::Window::Hide() const
{
	glfwHideWindow(m_glfwWindow);
}

bool AmberWindowing::Context::Window::ShouldClose() const
{
	return glfwWindowShouldClose(m_glfwWindow);
}

bool AmberWindowing::Context::Window::IsActive() const
{
	return !glfwWindowShouldClose(m_glfwWindow);
}

bool AmberWindowing::Context::Window::IsFullscreen() const
{
	return m_fullscreen;
}

GLFWwindow* AmberWindowing::Context::Window::GetGlfwWindow() const
{
	return m_glfwWindow;
}

std::pair<uint16_t, uint16_t> AmberWindowing::Context::Window::GetSize() const
{
	return m_size;
}

int AmberWindowing::Context::Window::GetKey(const int p_key) const
{
	return glfwGetKey(m_glfwWindow, p_key);
}

AmberWindowing::Context::ECursorMode AmberWindowing::Context::Window::GetCursorMode() const
{
	return m_cursorMode;
}

void AmberWindowing::Context::Window::BindKeyCallback() const
{
	auto keyCallback = [](GLFWwindow* p_window, int p_key, int p_scancode, int p_action, int p_mods)
	{
		Window* windowInstance = FindInstance(p_window);

		if (windowInstance)
		{
			if (p_action == GLFW_PRESS)
			{
				windowInstance->KeyPressedEvent.Invoke(p_key);
			}

			if (p_action == GLFW_RELEASE)
			{
				windowInstance->KeyReleasedEvent.Invoke(p_key);
			}
		}
	};

	glfwSetKeyCallback(m_glfwWindow, keyCallback);
}

void AmberWindowing::Context::Window::BindMouseCallback() const
{
	auto mouseCallback = [](GLFWwindow* p_window, int p_button, int p_action, int p_mods)
	{
		Window* windowInstance = FindInstance(p_window);

		if (windowInstance)
		{
			if (p_action == GLFW_PRESS)
			{
				windowInstance->MouseButtonPressedEvent.Invoke(p_button);
			}

			if (p_action == GLFW_RELEASE)
			{
				windowInstance->MouseButtonReleasedEvent.Invoke(p_button);
			}
		}
	};

	glfwSetMouseButtonCallback(m_glfwWindow, mouseCallback);
}

void AmberWindowing::Context::Window::BindScrollCallback() const
{
	auto scrollCallback = [](GLFWwindow* p_window, double p_xOffset, double p_yOffset)
	{
		Window* windowInstance = FindInstance(p_window);

		if (windowInstance)
		{
			windowInstance->MouseScrollEvent.Invoke(p_xOffset, p_yOffset);
		}
	};

	glfwSetScrollCallback(m_glfwWindow, scrollCallback);
}

void AmberWindowing::Context::Window::BindCursorPosCallback() const
{
	auto cursorPosCallback = [](GLFWwindow* p_window, double p_xpos, double p_ypos)
	{
		Window* windowInstance = FindInstance(p_window);

		if (windowInstance)
		{
			windowInstance->CursorPositionEvent.Invoke(p_xpos, p_ypos);
		}
	};

	glfwSetCursorPosCallback(m_glfwWindow, cursorPosCallback);
}

void AmberWindowing::Context::Window::BindResizeCallback() const
{
	auto resizeCallback = [](GLFWwindow* p_window, int p_width, int p_height)
	{
		Window* windowInstance = FindInstance(p_window);

		if (windowInstance)
		{
			windowInstance->ResizeEvent.Invoke(static_cast<uint16_t>(p_width), static_cast<uint16_t>(p_height));
		}
	};

	glfwSetWindowSizeCallback(m_glfwWindow, resizeCallback);
}

void AmberWindowing::Context::Window::BindFramebufferResizeCallback() const
{
	auto framebufferResizeCallback = [](GLFWwindow* p_window, int p_width, int p_height)
	{
		Window* windowInstance = FindInstance(p_window);

		if (windowInstance)
		{
			windowInstance->FrameBufferResizeEvent.Invoke(static_cast<uint16_t>(p_width), static_cast<uint16_t>(p_height));
		}
	};

	glfwSetFramebufferSizeCallback(m_glfwWindow, framebufferResizeCallback);
}

void AmberWindowing::Context::Window::OnResizeWindow(uint16_t p_width, uint16_t p_height)
{
	int width, height;
	glfwGetWindowSize(m_glfwWindow, &width, &height);

	m_size.first = width;
	m_size.second = height;
}

void AmberWindowing::Context::Window::OnResizeFramebuffer(uint16_t p_width, uint16_t p_height)
{
	int width, height;
	glfwGetWindowSize(m_glfwWindow, &width, &height);

	m_size.first = width;
	m_size.second = height;
}
