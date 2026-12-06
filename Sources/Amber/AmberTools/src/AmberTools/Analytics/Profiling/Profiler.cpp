#include "Amberpch.h"

#include "AmberTools/Analytics/Profiling/Profiler.h"
#include "AmberTools/Analytics/Profiling/ProfilerSpy.h"

bool											AmberTools::Analytics::Profiling::Profiler::ENABLED;
std::mutex										AmberTools::Analytics::Profiling::Profiler::SAVE_MUTEX;
std::unordered_map<std::string, double>			AmberTools::Analytics::Profiling::Profiler::ELAPSED_HISTORY;
std::unordered_map<std::string, uint64_t>		AmberTools::Analytics::Profiling::Profiler::CALLS_COUNTER;
std::vector<std::thread::id>					AmberTools::Analytics::Profiling::Profiler::WORKING_THREADS;
uint32_t										AmberTools::Analytics::Profiling::Profiler::ELAPSED_FRAMES;

AmberTools::Analytics::Profiling::Profiler::Profiler()
{
	m_lastTime = std::chrono::high_resolution_clock::now();
	ENABLED = false;
}

AmberTools::Analytics::Profiling::ProfilerReport AmberTools::Analytics::Profiling::Profiler::GenerateReport()
{
	ProfilerReport report;

	if (ELAPSED_FRAMES == 0)
	{
		return report;
	}

	std::chrono::duration<double> elapsed = std::chrono::high_resolution_clock::now() - m_lastTime;

	report.WorkingThreads = static_cast<uint16_t>(WORKING_THREADS.empty() ? 0 : (WORKING_THREADS.size() - 1) / ELAPSED_FRAMES);
	report.ElapsedFrames = ELAPSED_FRAMES;
	report.ElapsedTime = elapsed.count();

	std::multimap<double, std::string, std::greater<double>> sortedHistory;

	// The multimap sorts the history by descending duration on insertion.
	for (auto& data : ELAPSED_HISTORY)
	{
		sortedHistory.insert(std::pair<double, std::string>(data.second, data.first));
	}

	for (auto& data : sortedHistory)
	{
		report.Actions.push_back({ data.second, data.first, (data.first / elapsed.count()) * 100.0, CALLS_COUNTER[data.second] });
	}

	return report;
}

void AmberTools::Analytics::Profiling::Profiler::ClearHistory()
{
	ELAPSED_HISTORY.clear();
	CALLS_COUNTER.clear();
	WORKING_THREADS.clear();
	ELAPSED_FRAMES = 0;

	m_lastTime = std::chrono::high_resolution_clock::now();
}

void AmberTools::Analytics::Profiling::Profiler::Update(float p_deltaTime)
{
	if (IsEnabled())
	{
		++ELAPSED_FRAMES;
	}
}

void AmberTools::Analytics::Profiling::Profiler::Save(ProfilerSpy& p_spy)
{
	SAVE_MUTEX.lock();

	// Register the calling thread if it isn't registered yet.
	if (std::find(WORKING_THREADS.begin(), WORKING_THREADS.end(), std::this_thread::get_id()) == WORKING_THREADS.end())
	{
		WORKING_THREADS.push_back(std::this_thread::get_id());
	}

	if (ELAPSED_HISTORY.find(p_spy.Name) != ELAPSED_HISTORY.end())
	{
		ELAPSED_HISTORY[p_spy.Name] += std::chrono::duration<double>(p_spy.End - p_spy.Start).count();
	}
	else
	{
		ELAPSED_HISTORY[p_spy.Name] = std::chrono::duration<double>(p_spy.End - p_spy.Start).count();
	}

	if (CALLS_COUNTER.find(p_spy.Name) != CALLS_COUNTER.end())
	{
		++CALLS_COUNTER[p_spy.Name];
	}
	else
	{
		CALLS_COUNTER[p_spy.Name] = 1;
	}

	SAVE_MUTEX.unlock();
}

bool AmberTools::Analytics::Profiling::Profiler::IsEnabled()
{
	return ENABLED;
}

void AmberTools::Analytics::Profiling::Profiler::ToggleEnable()
{
	ENABLED = !ENABLED;
}

void AmberTools::Analytics::Profiling::Profiler::Enable()
{
	ENABLED = true;
}

void AmberTools::Analytics::Profiling::Profiler::Disable()
{
	ENABLED = false;
}
