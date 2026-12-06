#pragma once

#include <iostream>
#include <windows.h>

#define COLOR_BLUE    AmberDebug::blue
#define COLOR_RED     AmberDebug::red
#define COLOR_GREEN   AmberDebug::green
#define COLOR_YELLOW  AmberDebug::yellow
#define COLOR_WHITE   AmberDebug::white
#define COLOR_DEFAULT AmberDebug::grey

namespace AmberDebug
{
	inline std::ostream& blue(std::ostream& p_stream)
	{
		HANDLE hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(hStdout,
			FOREGROUND_BLUE | FOREGROUND_GREEN |
			FOREGROUND_INTENSITY);
		return p_stream;
	}

	inline std::ostream& red(std::ostream& p_stream)
	{
		HANDLE hStdout = GetStdHandle(STD_ERROR_HANDLE);
		SetConsoleTextAttribute(hStdout,
			FOREGROUND_RED | FOREGROUND_INTENSITY);
		return p_stream;
	}

	inline std::ostream& green(std::ostream& p_stream)
	{
		HANDLE hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(hStdout,
			FOREGROUND_GREEN | FOREGROUND_INTENSITY);
		return p_stream;
	}

	inline std::ostream& yellow(std::ostream& p_stream)
	{
		HANDLE hStdout = GetStdHandle(STD_ERROR_HANDLE);
		SetConsoleTextAttribute(hStdout,
			FOREGROUND_GREEN | FOREGROUND_RED |
			FOREGROUND_INTENSITY);
		return p_stream;
	}

	inline std::ostream& white(std::ostream& p_stream)
	{
		HANDLE hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(hStdout,
			FOREGROUND_RED | FOREGROUND_GREEN |
			FOREGROUND_BLUE | FOREGROUND_INTENSITY);
		return p_stream;
	}

	inline std::ostream& grey(std::ostream& p_stream)
	{
		HANDLE hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(hStdout,
			FOREGROUND_RED | FOREGROUND_GREEN |
			FOREGROUND_BLUE);
		return p_stream;
	}

	struct color
	{
		color(WORD p_attribute) :
		m_color(p_attribute)
		{
		}

		WORD m_color;
	};

	template <class _Elem, class _Traits>
	std::basic_ostream<_Elem, _Traits>& operator<<(std::basic_ostream<_Elem, _Traits>& p_stream, color& p_color)
	{
		HANDLE hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(hStdout, p_color.m_color);
		return p_stream;
	}
}
