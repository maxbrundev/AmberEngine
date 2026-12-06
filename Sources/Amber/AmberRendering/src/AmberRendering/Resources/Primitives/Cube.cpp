#include "Amberpch.h"

#include "AmberRendering/Resources/Primitives/Cube.h"

std::vector<AmberRendering::Resources::Primitives::Vertex> AmberRendering::Resources::Primitives::Cube::VERTICES;
glm::vec3 AmberRendering::Resources::Primitives::Cube::POSITIONS[8];
glm::vec3 AmberRendering::Resources::Primitives::Cube::NORMALS[6];
glm::vec2 AmberRendering::Resources::Primitives::Cube::TEXTURE_COORDINATES[4];
bool AmberRendering::Resources::Primitives::Cube::INITIALIZED = false;

void AmberRendering::Resources::Primitives::Cube::Setup()
{
	if (!INITIALIZED)
	{
		INITIALIZED = true;
		InitCubePositions();
		InitCubeNormals();
		InitCubeTextureCoordinates();
		InitCubeVertices();
	}
}

void AmberRendering::Resources::Primitives::Cube::InitCubePositions()
{
	POSITIONS[0] = glm::vec3(-0.5, +0.5, -0.5);
	POSITIONS[1] = glm::vec3(-0.5, +0.5, +0.5);
	POSITIONS[2] = glm::vec3(+0.5, +0.5, +0.5);
	POSITIONS[3] = glm::vec3(+0.5, +0.5, -0.5);
	POSITIONS[4] = glm::vec3(-0.5, -0.5, -0.5);
	POSITIONS[5] = glm::vec3(-0.5, -0.5, +0.5);
	POSITIONS[6] = glm::vec3(+0.5, -0.5, +0.5);
	POSITIONS[7] = glm::vec3(+0.5, -0.5, -0.5);
}

void AmberRendering::Resources::Primitives::Cube::InitCubeTextureCoordinates()
{
	TEXTURE_COORDINATES[0] = glm::vec2(0, 0);
	TEXTURE_COORDINATES[1] = glm::vec2(0, 1);
	TEXTURE_COORDINATES[2] = glm::vec2(1, 0);
	TEXTURE_COORDINATES[3] = glm::vec2(1, 1);
}

void AmberRendering::Resources::Primitives::Cube::InitCubeNormals()
{
	NORMALS[0] = glm::vec3(-1, 0, 0);
	NORMALS[1] = glm::vec3(1, 0, 0);
	NORMALS[2] = glm::vec3(0, -1, 0);
	NORMALS[3] = glm::vec3(0, 1, 0);
	NORMALS[4] = glm::vec3(0, 0, -1);
	NORMALS[5] = glm::vec3(0, 0, 1);
}

void AmberRendering::Resources::Primitives::Cube::InitCubeVertices()
{
	CreateTriangle(3, 1, 2, 3, 0, 2, 3);
	CreateTriangle(3, 0, 1, 3, 1, 0, 3);

	CreateTriangle(2, 5, 6, 3, 0, 2, 5);
	CreateTriangle(2, 1, 5, 3, 1, 0, 5);

	CreateTriangle(4, 6, 5, 3, 0, 2, 2);
	CreateTriangle(4, 7, 6, 3, 1, 0, 2);

	CreateTriangle(0, 7, 4, 3, 0, 2, 4);
	CreateTriangle(0, 3, 7, 3, 1, 0, 4);

	CreateTriangle(1, 4, 5, 3, 0, 2, 0);
	CreateTriangle(1, 0, 4, 3, 1, 0, 0);

	CreateTriangle(3, 6, 7, 3, 0, 2, 1);
	CreateTriangle(3, 2, 6, 3, 1, 0, 1);
}

void AmberRendering::Resources::Primitives::Cube::CreateTriangle(uint8_t p_pos1, uint8_t p_pos2, uint8_t p_pos3, uint8_t p_text1, uint8_t p_text2, uint8_t p_text3, uint8_t p_normals)
{
	VERTICES.emplace_back(POSITIONS[p_pos1], TEXTURE_COORDINATES[p_text1], NORMALS[p_normals]);
	VERTICES.emplace_back(POSITIONS[p_pos2], TEXTURE_COORDINATES[p_text2], NORMALS[p_normals]);
	VERTICES.emplace_back(POSITIONS[p_pos3], TEXTURE_COORDINATES[p_text3], NORMALS[p_normals]);
}

std::vector<AmberRendering::Resources::Primitives::Vertex>& AmberRendering::Resources::Primitives::Cube::GetVertices()
{
	return VERTICES;
}
