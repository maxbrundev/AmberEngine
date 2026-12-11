#pragma once

#include <glm/glm.hpp>

namespace AmberRendering::Geometry
{
	struct BoundingBox
	{
		glm::vec3 Min;
		glm::vec3 Max;
	};
}
