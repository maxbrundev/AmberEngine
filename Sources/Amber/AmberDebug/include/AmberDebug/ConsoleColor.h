#pragma once

#include <iostream>
#include <windows.h>

#define COLOR_BLUE    AmberDebug::Blue
#define COLOR_RED     AmberDebug::Red
#define COLOR_GREEN   AmberDebug::Green
#define COLOR_YELLOW  AmberDebug::Yellow
#define COLOR_WHITE   AmberDebug::White
#define COLOR_DEFAULT AmberDebug::Gray

namespace AmberDebug
{
	inline std::ostream& Blue(std::ostream& p_stream)
	{
		HANDLE hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(hStdout,
			FOREGROUND_BLUE | FOREGROUND_GREEN |
			FOREGROUND_INTENSITY);
		return p_stream;
	}

	inline std::ostream& Red(std::ostream& p_stream)
	{
		HANDLE hStdout = GetStdHandle(STD_ERROR_HANDLE);
		SetConsoleTextAttribute(hStdout,
			FOREGROUND_RED | FOREGROUND_INTENSITY);
		return p_stream;
	}

	inline std::ostream& Green(std::ostream& p_stream)
	{
		HANDLE hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(hStdout,
			FOREGROUND_GREEN | FOREGROUND_INTENSITY);
		return p_stream;
	}

	inline std::ostream& Yellow(std::ostream& p_stream)
	{
		HANDLE hStdout = GetStdHandle(STD_ERROR_HANDLE);
		SetConsoleTextAttribute(hStdout,
			FOREGROUND_GREEN | FOREGROUND_RED |
			FOREGROUND_INTENSITY);
		return p_stream;
	}

	inline std::ostream& White(std::ostream& p_stream)
	{
		HANDLE hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(hStdout,
			FOREGROUND_RED | FOREGROUND_GREEN |
			FOREGROUND_BLUE | FOREGROUND_INTENSITY);
		return p_stream;
	}

	inline std::ostream& Gray(std::ostream& p_stream)
	{
		HANDLE hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(hStdout,
			FOREGROUND_RED | FOREGROUND_GREEN |
			FOREGROUND_BLUE);
		return p_stream;
	}

	struct Color
	{
		Color(WORD p_attribute) :
		Attribute(p_attribute)
		{
		}

		WORD Attribute;
	};

	template <class Elem, class Traits>
	std::basic_ostream<Elem, Traits>& operator<<(std::basic_ostream<Elem, Traits>& p_stream, Color& p_color)
	{
		HANDLE hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(hStdout, p_color.Attribute);
		return p_stream;
	}
}
