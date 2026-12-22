#pragma once

#include <chrono>

namespace AmberTools::Time
{
	class Clock final
	{
	public:
		void Update();

		void SetTimeScale(float p_timeScale);
		float GetTimeScale() const;

		float GetFrameRate() const;
		float GetAverageFrameRate() const;
		float GetDeltaTime() const;
		float GetUnclampedDeltaTime() const;
		float GetTimeSinceStart() const;

	private:
		void Initialize();

	private:
		static constexpr double MAX_DELTA_TIME = 0.1;
		static constexpr float AVERAGE_SMOOTHING = 0.05f;

		bool m_isInitialized = false;

		std::chrono::steady_clock::time_point m_currentTime;
		std::chrono::steady_clock::time_point m_lastTime;
		std::chrono::duration<double> m_elapsedTime{};

		float m_timeScale = 1.0f;
		float m_deltaTime = 0.0f;
		float m_unclampedDeltaTime = 0.0f;
		float m_timeSinceStart = 0.0f;
		float m_averageDeltaTime = 0.0f;
	};
}
