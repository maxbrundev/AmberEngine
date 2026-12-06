#pragma once

#include <chrono>
#include <mutex>
#include <unordered_map>

#include "AmberTools/Analytics/Profiling/ProfilerReport.h"

namespace AmberTools::Analytics::Profiling
{
	struct ProfilerSpy;

	class Profiler final
	{
	public:
		Profiler();

		ProfilerReport GenerateReport();

		void ClearHistory();

		void Update(float p_deltaTime);

		static void Save(ProfilerSpy& p_spy);

		static bool IsEnabled();

		static void ToggleEnable();

		static void Enable();

		static void Disable();

	private:
		std::chrono::steady_clock::time_point m_lastTime;

		static bool ENABLED;

		static std::mutex									SAVE_MUTEX;
		static std::unordered_map<std::string, double>		ELAPSED_HISTORY;
		static std::unordered_map<std::string, uint64_t>	CALLS_COUNTER;
		static std::vector<std::thread::id>					WORKING_THREADS;
		static uint32_t										ELAPSED_FRAMES;
	};
}
