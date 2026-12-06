#include "Amberpch.h"

#include "AmberTools/Analytics/Hardware/GPUInfo.h"

#include <Windows.h>

AmberTools::Analytics::Hardware::GPUInfo::GPUInfo()
{
	#if defined(_WIN32) || defined(_WIN64)
		#if defined(_WIN64)
			#define ENVIRONMENT64
		#else
			#define ENVIRONMENT32
		#endif
	#endif

	#ifdef ENVIRONMENT64
		HMODULE hmod = LoadLibraryA("nvapi64.dll");
	#elif defined(ENVIRONMENT32)
		HMODULE hmod = LoadLibraryA("nvapi.dll");
	#else
		HMODULE hmod = nullptr;
	#endif

	// NvAPI is only shipped with NVIDIA drivers, so the library may not be found.
	if (hmod)
	{
		m_NvAPI_QueryInterface = (NvAPI_QueryInterface_t)GetProcAddress(hmod, "nvapi_QueryInterface");
	}

	if (m_NvAPI_QueryInterface)
	{
		m_NvAPI_Initialize = (NvAPI_Initialize_t)(*m_NvAPI_QueryInterface)(0x0150E828);
		m_NvAPI_EnumPhysicalGPUs = (NvAPI_EnumPhysicalGPUs_t)(*m_NvAPI_QueryInterface)(0xE5AC921F);
		m_NvAPI_GPU_GetUsages = (NvAPI_GPU_GetUsages_t)(*m_NvAPI_QueryInterface)(0x189A1FDF);

		if (m_NvAPI_Initialize && m_NvAPI_EnumPhysicalGPUs && m_NvAPI_GPU_GetUsages)
		{
			(*m_NvAPI_Initialize)();

			m_gpuUsages[0] = (136) | 0x10000;

			(*m_NvAPI_EnumPhysicalGPUs)(m_gpuHandles, &m_gpuCount);

			m_NvAPIReady = true;
		}
	}
}

float AmberTools::Analytics::Hardware::GPUInfo::CalculateGPULoad()
{
	if (!m_NvAPIReady)
	{
		return -100.0f;
	}

	(*m_NvAPI_GPU_GetUsages)(m_gpuHandles[0], m_gpuUsages);
	return static_cast<float>(m_gpuUsages[3]);
}
