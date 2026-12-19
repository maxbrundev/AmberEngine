#pragma once

#include "AmberWindowing/Context/Window.h"
#include "AmberWindowing/Inputs/EKey.h"
#include "AmberWindowing/Inputs/EKeyState.h"
#include "AmberWindowing/Inputs/EMouseButton.h"
#include "AmberWindowing/Inputs/EMouseButtonState.h"

namespace AmberWindowing::Inputs
{
	class InputManager
	{
	public:
		InputManager(AmberWindowing::Context::Window& p_window);
		~InputManager();

		void ClearEvents();

		void SetEnabled(bool p_enabled);

		EKeyState GetKey(EKey p_key) const;
		EMouseButtonState GetMouseButton(EMouseButton p_button) const;

		bool IsKeyPressed(EKey p_key) const;
		bool IsKeyReleased(EKey p_key) const;

		bool IsMouseButtonPressed(EMouseButton p_button) const;
		bool IsMouseButtonReleased(EMouseButton p_button) const;

		std::pair<double, double> GetMousePosition() const;
		double GetMouseScroll() const;

	private:
		void OnKeyPressed(int p_key);
		void OnKeyReleased(int p_key);
		void OnMouseButtonPressed(int p_button);
		void OnMouseButtonReleased(int p_button);
		void OnMouseScroll(double p_xOffset, double p_yOffset);

	private:
		AmberWindowing::Context::Window& m_window;

		uint64_t m_keyPressedEventListenerId;
		uint64_t m_keyReleasedEventListenerId;
		uint64_t m_mousePressedEventListenerId;
		uint64_t m_mouseReleasedEventListenerId;
		uint64_t m_mouseScrollEventListenerId;

		std::unordered_map<EKey, EKeyState> m_keyEvents;
		std::unordered_map<EMouseButton, EMouseButtonState> m_mouseEvents;

		double m_mouseScroll = 0.0;

		bool m_enabled = true;
	};
}
