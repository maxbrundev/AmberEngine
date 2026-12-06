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
		m_nvAPIQueryInterface = (NvAPI_QueryInterface_t)GetProcAddress(hmod, "nvapi_QueryInterface");
	}

	if (m_nvAPIQueryInterface)
	{
		m_nvAPIInitialize = (NvAPI_Initialize_t)(*m_nvAPIQueryInterface)(0x0150E828);
		m_nvAPIEnumPhysicalGPUs = (NvAPI_EnumPhysicalGPUs_t)(*m_nvAPIQueryInterface)(0xE5AC921F);
		m_nvAPIGPUGetUsages = (NvAPI_GPU_GetUsages_t)(*m_nvAPIQueryInterface)(0x189A1FDF);

		if (m_nvAPIInitialize && m_nvAPIEnumPhysicalGPUs && m_nvAPIGPUGetUsages)
		{
			(*m_nvAPIInitialize)();

			m_gpuUsages[0] = (136) | 0x10000;

			(*m_nvAPIEnumPhysicalGPUs)(m_gpuHandles, &m_gpuCount);

			m_nvAPIReady = true;
		}
	}
}

float AmberTools::Analytics::Hardware::GPUInfo::CalculateGPULoad()
{
	if (!m_nvAPIReady)
	{
		return -100.0f;
	}

	(*m_nvAPIGPUGetUsages)(m_gpuHandles[0], m_gpuUsages);
	return static_cast<float>(m_gpuUsages[3]);
}
