#pragma once

#include "AmberGame/Core/Context.h"
#include "AmberGame/Core/GameRenderer.h"
#include "AmberGame/Utils/FPSCounter.h"
#include "AmberUI/Canvas.h"

#ifdef _DEBUG
#include "AmberGame/Debug/DriverInfo.h"
#include "AmberGame/Debug/FrameInfo.h"
#include "AmberGame/Debug/GameProfiler.h"
#endif

namespace AmberGame::Core
{
	class Game
	{
	public:
		Game(Context& p_context);
		~Game();

		void PreUpdate();
		void Update(float p_deltaTime);
		void PostUpdate();

	private:
		static constexpr float MAX_FIXED_UPDATE_TIME = 0.25f;

		float m_elapsed = 0.0f;
		float m_fixedDeltaTime = 1.0f / 60.0f;
		float m_fixedUpdateAccumulator = 0.0f;

		Context& m_context;
		AmberUI::Canvas m_canvas;

		GameRenderer m_gameRenderer;

		Utils::FPSCounter m_fpsCounter;

		#ifdef _DEBUG
		Debug::DriverInfo m_driverInfo;
		Debug::GameProfiler m_gameProfiler;
		Debug::FrameInfo m_frameInfo;
		#endif

		#ifdef _DEBUG
		bool m_showDebugInformation = true;
		#else
		bool m_showDebugInformation = false;
		#endif
	};
}
