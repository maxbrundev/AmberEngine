#pragma once

namespace AmberTools::Analytics::Hardware
{
	class GPUInfo final
	{
	public:
		GPUInfo();

		float CalculateGPULoad();

	private:
		// Signatures of the NvAPI functions resolved at runtime.
		typedef int*(*NvAPI_QueryInterface_t)(unsigned int p_offset);
		typedef int(*NvAPI_Initialize_t)();
		typedef int(*NvAPI_EnumPhysicalGPUs_t)(int** p_handles, int* p_count);
		typedef int(*NvAPI_GPU_GetUsages_t)(int* p_handle, unsigned int* p_usages);

		bool m_NvAPIReady = false;

		// Function pointers resolved from nvapi.dll.
		NvAPI_QueryInterface_t m_NvAPI_QueryInterface = nullptr;
		NvAPI_Initialize_t m_NvAPI_Initialize = nullptr;
		NvAPI_EnumPhysicalGPUs_t m_NvAPI_EnumPhysicalGPUs = nullptr;
		NvAPI_GPU_GetUsages_t m_NvAPI_GPU_GetUsages = nullptr;

		int				m_gpuCount = 0;
		int*			m_gpuHandles[64] = { nullptr };
		unsigned int	m_gpuUsages[34] = { 0 };
	};
}
