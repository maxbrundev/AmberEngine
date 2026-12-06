#include "Amberpch.h"

#include "AmberTools/Time/Clock.h"

void AmberTools::Time::Clock::Initialize()
{
	m_deltaTime = 0.0f;

	m_currentTime = std::chrono::steady_clock::now();
	m_lastTime = m_currentTime;

	m_isInitialized = true;
}

void AmberTools::Time::Clock::Update()
{
	m_currentTime = std::chrono::steady_clock::now();
	m_elapsedTime = m_currentTime - m_lastTime;

	m_lastTime = m_currentTime;

	if (m_isInitialized)
	{
		m_deltaTime = m_elapsedTime.count() > 0.1 ? 0.1f : static_cast<float>(m_elapsedTime.count());

		m_timeSinceStart += m_deltaTime * m_timeScale;
	}
	else
	{
		Initialize();
	}
}

float AmberTools::Time::Clock::GetFrameRate() const
{
	return 1.0f / m_deltaTime;
}

float AmberTools::Time::Clock::GetDeltaTime() const
{
	return m_deltaTime * m_timeScale;
}
