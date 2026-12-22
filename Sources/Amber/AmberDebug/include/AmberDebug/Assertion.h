#pragma once

#include <string_view>

// TODO: Use std::source_location when the project moves to C++20.
#ifdef NDEBUG
#define AE_ASSERT(condition, message) static_cast<void>(0)
#else
#define AE_ASSERT(condition, message) \
	(static_cast<bool>(condition) \
		? static_cast<void>(0) \
		: AmberDebug::Assertion::Assert(#condition, message, __FILE__, __FUNCTION__, __LINE__))
#endif

namespace AmberDebug
{
	class Assertion final
	{
	public:
		Assertion() = delete;

		static void Assert(const char* p_expression, std::string_view p_message, const char* p_file, const char* p_function, int p_line);
	};
}
