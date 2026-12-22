#include "Amberpch.h"

#include "AmberDebug/Assertion.h"

#include "AmberDebug/Logger.h"

void AmberDebug::Assertion::Assert(const char* p_expression, std::string_view p_message, const char* p_file, const char* p_function, int p_line)
{
	// TODO: Use std::format when the project moves to C++20.
	std::string output = "Assertion failed: ";
	output += p_expression;
	output += "\n  Message:  ";
	output.append(p_message);
	output += "\n  File:     ";
	output += p_file;
	output += "\n  Function: ";
	output += p_function;
	output += "\n  Line:     ";
	output += std::to_string(p_line);

	AE_FLOG_ERROR(output);

	std::abort();
}
