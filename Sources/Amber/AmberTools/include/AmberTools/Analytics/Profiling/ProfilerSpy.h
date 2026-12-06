#pragma once

#include <chrono>
#include <string>

#include "AmberTools/Analytics/Profiling/Profiler.h"

#define PROFILER_SPY(name)\
		std::unique_ptr<AmberTools::Analytics::Profiling::ProfilerSpy> profilerSpy = \
		AmberTools::Analytics::Profiling::Profiler::IsEnabled() ? std::make_unique<AmberTools::Analytics::Profiling::ProfilerSpy>(name) : nullptr

namespace AmberTools::Analytics::Profiling
{
	struct ProfilerSpy final
	{
		ProfilerSpy(const std::string& p_name);

		~ProfilerSpy();

		const	std::string								Name;
		const	std::chrono::steady_clock::time_point	Start;
				std::chrono::steady_clock::time_point	End;
	};
}
