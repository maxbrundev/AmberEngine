#include "Amberpch.h"

#include "AmberDebug/Assertion.h"

#include <assert.h>

void AmberDebug::Assertion::Assert(bool p_condition, const std::string& p_message)
{
	assert(p_condition && p_message.c_str());
}
