#include "Amberpch.h"

#include "AmberTools/Analytics/Profiling/ProfilerSpy.h"

#include "AmberTools/Analytics/Profiling/Profiler.h"

AmberTools::Analytics::Profiling::ProfilerSpy::ProfilerSpy(const std::string& p_name) :
Name(p_name),
Start(std::chrono::steady_clock::now())
{
}

AmberTools::Analytics::Profiling::ProfilerSpy::~ProfilerSpy()
{
	End = std::chrono::steady_clock::now();
	Profiler::Save(*this);
}
