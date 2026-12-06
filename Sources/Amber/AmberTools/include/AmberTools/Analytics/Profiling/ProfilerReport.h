#pragma once

#include <vector>

namespace AmberTools::Analytics::Profiling
{
	struct ProfilerReport final
	{
		struct Action final
		{
			std::string Name;
			double Duration;
			double Percentage;
			uint64_t Calls;
		};

		double				ElapsedTime		= 0.0;
		uint16_t			WorkingThreads	= 0u;
		uint32_t			ElapsedFrames	= 0u;
		std::vector<Action> Actions;
	};
}
