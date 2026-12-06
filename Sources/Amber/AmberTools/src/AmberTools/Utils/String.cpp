#include "Amberpch.h"

#include "AmberTools/Utils/String.h"

#include <ctype.h>

std::string AmberTools::Utils::String::ExtractDirectoryFromPath(const std::string& p_path)
{
	size_t endPos = p_path.find_last_of('/') + 1;

	endPos = endPos > 0 ? endPos : p_path.find_last_of('\\') + 1;

	return p_path.substr(0, endPos);
}

std::string AmberTools::Utils::String::ExtractFileNameFromPath(const std::string& p_path)
{
	size_t characterCount = p_path.find_last_of('/') + 1;

	characterCount = characterCount > 0 ? characterCount : p_path.find_last_of('\\') + 1;

	return p_path.substr(characterCount);
}

std::string AmberTools::Utils::String::RemoveExtensionFromFileName(const std::string& p_file)
{
	const size_t endPos = p_file.find_last_of('.');

	if (endPos > 0 && endPos != std::string::npos)
	{
		return p_file.substr(0, endPos);
	}

	return p_file;
}

bool AmberTools::Utils::String::Replace(std::string& p_target, const std::string& p_from, const std::string& p_to)
{
	const size_t startPos = p_target.find(p_from);

	if (startPos != std::string::npos)
	{
		p_target.replace(startPos, p_from.length(), p_to);
		return true;
	}

	return false;
}

void AmberTools::Utils::String::ReplaceAll(std::string& p_target, const std::string& p_from, const std::string& p_to)
{
	if (p_from.empty())
	{
		return;
	}

	size_t startPos = 0;
	while ((startPos = p_target.find(p_from, startPos)) != std::string::npos)
	{
		p_target.replace(startPos, p_from.length(), p_to);
		startPos += p_to.length();
	}
}

std::string AmberTools::Utils::String::GenerateUnique(const std::string& p_source,
	std::function<bool(std::string)> p_isAvailable)
{
	std::string suffixlessSource = p_source;

	size_t suffixOpeningParenthesisPos = std::string::npos;
	size_t suffixClosingParenthesisPos = std::string::npos;

	// Position of the current character while iterating over `p_source` in reverse.
	size_t currentPos = p_source.length() - 1;

	// Search for the `(` and `)` positions, needed to extract the number between the parentheses.
	for (auto it = p_source.rbegin(); it < p_source.rend(); ++it, --currentPos)
	{
		const char c = *it;

		if (suffixClosingParenthesisPos == std::string::npos && c == ')')
		{
			suffixClosingParenthesisPos = currentPos;
		}

		if (suffixClosingParenthesisPos != std::string::npos && c == '(')
		{
			suffixOpeningParenthesisPos = currentPos;
		}
	}

	// Holds the number found between the parentheses, or 1 if no suffix has been found.
	uint32_t counter = 1;

	// The suffix is only valid if both parentheses have been found, the closing parenthesis is the last character
	// and a space precedes the opening parenthesis.
	if (suffixOpeningParenthesisPos != std::string::npos && suffixClosingParenthesisPos == p_source.length() - 1 && suffixOpeningParenthesisPos > 0 && p_source[suffixOpeningParenthesisPos - 1] == ' ')
	{
		const std::string between = p_source.substr(suffixOpeningParenthesisPos + 1, suffixClosingParenthesisPos - suffixOpeningParenthesisPos - 1);

		// Only use the suffix if `between` is a number (made of digits only).
		if (!between.empty() && std::find_if(between.begin(), between.end(), [](unsigned char c) { return !isdigit(c); }) == between.end())
		{
			counter = static_cast<uint32_t>(std::atoi(between.c_str()));
			suffixlessSource = p_source.substr(0, suffixOpeningParenthesisPos - 1);
		}
	}

	std::string result = suffixlessSource;

	// Keep generating new strings until `result` is available.
	while (!p_isAvailable(result))
	{
		// New strings are made of `suffixlessSource` followed by the counter (e.g. "Foo (1)" without its suffix is "Foo").
		result = suffixlessSource + " (" + std::to_string(counter++) + ")";
	}

	return result;
}
