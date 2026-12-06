#pragma once

namespace AmberTools::Analytics::Hardware
{
	struct HardwareReport final
	{
		// CPU load of every process on the machine (%).
		float CPULoad;

		// GPU load of every process on the machine (%).
		float GPULoad;

		// RAM used by every process on the machine (MB).
		float RAMUsed;

		// Free RAM on the machine (MB).
		float RAMFree;

		// Total RAM available (MB).
		float RAMMax;
	};
}
