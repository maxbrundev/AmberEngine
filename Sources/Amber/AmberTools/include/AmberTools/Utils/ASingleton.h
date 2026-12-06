#pragma once

template <typename T>
class ASingleton
{
public:
	// Scott Meyers' singleton with lazy initialization, thread-safe since C++11.
	// A function-local static is initialized the first time control flow reaches its declaration and destroyed at program termination.
	// If control enters the declaration concurrently while the variable is being initialized, the concurrent execution waits for the initialization to complete.
	static T& Instance()
	{
		static T instance;

		return instance;
	}

	ASingleton(const ASingleton&) = delete;
	ASingleton& operator=(const ASingleton&) = delete;

	ASingleton(ASingleton&&) = delete;
	ASingleton& operator=(ASingleton&&) = delete;

protected:
	ASingleton() = default;
	virtual ~ASingleton() = default;
};
