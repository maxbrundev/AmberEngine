#pragma once

#include <queue>

namespace AmberTools::Utils
{
	class CallbackQueue : public std::queue<std::function<void()>>
	{
	public:
		void Process()
		{
			while (!empty())
			{
				std::function<void()>& callback = front();
				callback();
				pop();
			}
		}
	};
}
